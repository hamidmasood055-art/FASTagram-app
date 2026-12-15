#ifndef USERMANAGER_H
#define USERMANAGER_H

#include <sstream>
#include <string>
#include "core/Event.h"
#include "core/EventBus.h"
#include "core/FileException.h"
#include "core/IdList.h"
#include "core/NameSource.h"
#include "core/RecordSink.h"
#include "core/Session.h"
#include "core/ValidationException.h"
#include "models/Account.h"
#include "models/FollowLink.h"
#include "models/FollowRequest.h"
#include "services/AccountFactory.h"
#include "services/FileManager.h"
#include "services/FollowFactory.h"
#include "services/PostManager.h"
#include "services/Profile.h"

// Owns every account and every follow request. Sign up (A1, X1), log in (A2),
// lookups, profile edits (A4, A5), the social graph (R2 follow, R4 block / mute /
// restrict, R6 requests), deleting an account (A6), and saving users.dat,
// users_index.txt and follows.dat through FileManager.
// Rules about a single account live in the Account classes; rules that need
// all accounts (a username already taken, both sides of a follow) live here.
// Sign-ups, log-ins, follows, requests, blocks and deleted accounts are announced on
// the EventBus; the notification list (N1) and the activity log (N3) listen.
class UserManager : public RecordSink, public NameSource {
public:
    enum FollowResult { FOLLOW_DONE, FOLLOW_REQUESTED };

private:
    FileManager& files;
    EventBus& events;
    AccountFactory factory;
    FollowFactory followFactory;
    Account** accounts;   // owned: every account is deleted by this manager
    int count;
    int capacity;
    FollowRequest** requests;   // owned: at most one per (from, to) pair
    int requestCount;
    int requestCapacity;
    bool changed;         // true when the files must be written again
    int version;          // goes up on every change, so feeds and pictures know when to look again
    bool loadingFollows;         // which file accept() is receiving: users.dat (false) or follows.dat (true)
    std::string followProblem;   // while loading follows.dat: the first record that fits nowhere

    void touch() {
        changed = true;
        version++;
    }

    void grow() {
        int newCapacity = capacity * 2;
        Account** bigger = new Account*[newCapacity];
        for (int i = 0; i < count; i++) bigger[i] = accounts[i];
        delete[] accounts;
        accounts = bigger;
        capacity = newCapacity;
    }

    void add(Account* account) {
        if (count == capacity) grow();
        accounts[count] = account;
        count++;
        touch();
    }

    void deleteAll() {
        for (int i = 0; i < count; i++) delete accounts[i];
        count = 0;
    }

    // ----- follow requests (owned array) -----

    void addRequest(FollowRequest* request) {
        if (requestCount == requestCapacity) {
            int newCapacity = requestCapacity * 2;
            FollowRequest** bigger = new FollowRequest*[newCapacity];
            for (int i = 0; i < requestCount; i++) bigger[i] = requests[i];
            delete[] requests;
            requests = bigger;
            requestCapacity = newCapacity;
        }
        requests[requestCount] = request;
        requestCount++;
    }

    void deleteRequestAt(int index) {
        delete requests[index];
        for (int i = index; i < requestCount - 1; i++) requests[i] = requests[i + 1];
        requestCount--;
    }

    void deleteAllRequests() {
        for (int i = 0; i < requestCount; i++) delete requests[i];
        requestCount = 0;
    }

    // The request from -> to in any state; -1 if none.
    int requestIndex(int fromId, int toId) const {
        for (int i = 0; i < requestCount; i++)
            if (requests[i]->getFromId() == fromId && requests[i]->getToId() == toId) return i;
        return -1;
    }

    void deleteRequestBetween(int fromId, int toId) {
        int index = requestIndex(fromId, toId);
        if (index >= 0) deleteRequestAt(index);
    }

    FollowRequest& requirePendingRequest(int fromId, int toId) {
        int index = requestIndex(fromId, toId);
        if (index < 0 || !requests[index]->isPending()) throw ValidationException("That request no longer exists");
        return *requests[index];
    }

    // ----- the graph: both sides always change together (R2) -----

    Account* find(int id) {
        for (int i = 0; i < count; i++)
            if (accounts[i]->getId() == id) return accounts[i];
        return nullptr;
    }

    Account& requireAccount(int id) {
        Account* account = find(id);
        if (account == nullptr) throw ValidationException("That account no longer exists");
        return *account;
    }

    // Two different, existing accounts.
    void requirePair(int byId, int targetId, Account*& me, Account*& them) {
        me = &requireAccount(byId);
        them = &requireAccount(targetId);
        if (byId == targetId) throw ValidationException("That is your own account");
    }

    static void connect(Account& follower, Account& followed) {
        follower.following.add(followed.getId());
        followed.followers.add(follower.getId());
    }

    static void disconnect(Account& follower, Account& followed) {
        follower.following.remove(followed.getId());
        followed.followers.remove(follower.getId());
    }

    // Empties every list and request (a damaged follows.dat is not half used).
    void clearGraph() {
        for (int i = 0; i < count; i++) {
            accounts[i]->following.clear();
            accounts[i]->followers.clear();
            accounts[i]->blocked.clear();
            accounts[i]->muted.clear();
            accounts[i]->restricted.clear();
        }
        deleteAllRequests();
    }

    // ----- loading -----

    void requireFreeUsername(const std::string& username) const {
        if (findByUsername(username) != nullptr) throw ValidationException("That username is already taken");
    }

    void requireFreeRollNumber(const RollNumber& roll) const {
        for (int i = 0; i < count; i++)
            if (accounts[i]->getRollNumber() == roll)
                throw ValidationException("That roll number already has an account");
    }

    // Checks the whole loaded file for clashes a single record cannot see.
    std::string findClash() const {
        for (int i = 0; i < count; i++) {
            for (int j = i + 1; j < count; j++) {
                if (accounts[i]->getId() == accounts[j]->getId())
                    return "two accounts have Id " + std::to_string(accounts[i]->getId());
                if (accounts[i]->getUsername() == accounts[j]->getUsername())
                    return "two accounts are called " + accounts[i]->getUsername();
                if (!accounts[i]->getRollNumber().isEmpty() && accounts[i]->getRollNumber() == accounts[j]->getRollNumber())
                    return "two accounts have roll number " + accounts[i]->getRollNumber().text();
            }
        }
        return "";
    }

    // users.dat; a clash makes the file damaged.
    void loadAccounts() {
        files.loadRecords("users.dat", factory, *this);
        std::string clash = findClash();
        if (!clash.empty()) {
            deleteAll();
            std::string kept = files.keepDamagedCopy("users.dat");
            throw FileException("users.dat is damaged (" + clash + "). It was kept as " + kept
                                + " and the program starts without it.");
        }
        for (int i = 0; i < count; i++) Account::raiseNextIdAbove(accounts[i]->getId());
    }

    // A link from follows.dat goes into the two accounts' lists.
    void applyLoadedLink(const FollowLink& link) {
        Account* from = find(link.getFromId());
        Account* to = find(link.getToId());
        if (from == nullptr || to == nullptr) {
            if (followProblem.empty()) followProblem = "a link names account " + std::to_string(link.getFromId())
                                                     + " or " + std::to_string(link.getToId()) + ", which does not exist";
            return;
        }
        switch (link.getKind()) {
            case LINK_FOLLOW:   connect(*from, *to); break;
            case LINK_BLOCK:    from->blocked.add(to->getId()); break;
            case LINK_MUTE:     from->muted.add(to->getId()); break;
            default:            from->restricted.add(to->getId()); break;
        }
    }

    void attachLoadedRequest(FollowRequest* request) {
        std::string problem = "";
        if (find(request->getFromId()) == nullptr || find(request->getToId()) == nullptr)
            problem = "request " + std::to_string(request->getId()) + " names an account that does not exist";
        else if (requestIndex(request->getFromId(), request->getToId()) >= 0)
            problem = "two requests between the same two accounts";
        for (int i = 0; i < requestCount && problem.empty(); i++)
            if (requests[i]->getId() == request->getId()) problem = "two requests have Id " + std::to_string(request->getId());
        if (!problem.empty()) {
            if (followProblem.empty()) followProblem = problem;
            delete request;
            return;
        }
        addRequest(request);
    }

    // After users.dat: a damaged follows.dat is kept aside and the accounts stay.
    void loadFollows() {
        followProblem = "";
        loadingFollows = true;
        try {
            files.loadRecords("follows.dat", followFactory, *this);
        } catch (...) {
            loadingFollows = false;
            clearGraph();
            throw;
        }
        loadingFollows = false;
        if (!followProblem.empty()) {
            std::string problem = followProblem;
            followProblem = "";
            clearGraph();
            std::string kept = files.keepDamagedCopy("follows.dat");
            throw FileException("follows.dat is damaged (" + problem + "). It was kept as " + kept
                                + " and the program starts without follows.");
        }
        for (int i = 0; i < requestCount; i++) FollowRequest::raiseNextIdAbove(requests[i]->getId());
    }

    int linkTotal() const {
        int total = 0;
        for (int i = 0; i < count; i++)
            total += accounts[i]->following.size() + accounts[i]->blocked.size() + accounts[i]->muted.size()
                   + accounts[i]->restricted.size();
        return total;
    }

    // Adds one link record per entry of a list (the records are new; save() deletes them).
    static void addLinks(Record** records, int& next, LinkKind kind, int fromId, const IdList& list) {
        for (int k = 0; k < list.size(); k++) {
            records[next] = new FollowLink(kind, fromId, list[k]);
            next++;
        }
    }

    void saveFollows() {
        int links = linkTotal();
        int total = links + requestCount;
        Record** records = new Record*[total > 0 ? total : 1];
        int next = 0;
        for (int i = 0; i < count; i++) {
            const Account& account = *accounts[i];
            addLinks(records, next, LINK_FOLLOW, account.getId(), account.following);
            addLinks(records, next, LINK_BLOCK, account.getId(), account.blocked);
            addLinks(records, next, LINK_MUTE, account.getId(), account.muted);
            addLinks(records, next, LINK_RESTRICT, account.getId(), account.restricted);
        }
        for (int i = 0; i < requestCount; i++) records[links + i] = requests[i];
        try {
            files.saveRecords("follows.dat", records, total);
        } catch (...) {
            for (int i = 0; i < links; i++) delete records[i];
            delete[] records;
            throw;
        }
        for (int i = 0; i < links; i++) delete records[i];   // the links were made only for saving
        delete[] records;
    }

public:
    UserManager(FileManager& fileManager, EventBus& eventBus)
        : files(fileManager), events(eventBus), accounts(new Account*[8]), count(0), capacity(8),
          requests(new FollowRequest*[4]), requestCount(0), requestCapacity(4), changed(false), version(0),
          loadingFollows(false) {}

    UserManager(const UserManager&) = delete;
    UserManager& operator=(const UserManager&) = delete;

    ~UserManager() {
        deleteAll();
        delete[] accounts;
        deleteAllRequests();
        delete[] requests;
    }

    // ----- loading and saving -----

    // RecordSink: FileManager hands over each loaded record (we now own it):
    // accounts from users.dat, then links and requests from follows.dat.
    void accept(Record* record) override {
        if (loadingFollows) {
            FollowLink* link = dynamic_cast<FollowLink*>(record);   // safe check: which kind of record?
            if (link != nullptr) {
                applyLoadedLink(*link);
                delete link;   // a link is only a way of storing two list entries
                return;
            }
            FollowRequest* request = dynamic_cast<FollowRequest*>(record);
            if (request == nullptr) {
                delete record;
                throw FileException("follows.dat holds a record that is not a link or a request");
            }
            attachLoadedRequest(request);
            return;
        }
        Account* account = dynamic_cast<Account*>(record);   // safe check: is this record an Account?
        if (account == nullptr) {
            delete record;
            throw FileException("users.dat holds a record that is not an account");
        }
        add(account);
    }

    // Loads users.dat, then follows.dat. Throws FileException (file kept as .damaged) if one is damaged.
    void load() {
        deleteAll();
        deleteAllRequests();
        try {
            loadAccounts();
        } catch (const FileException& e) {
            // The follows belong to the lost accounts: keep them aside too, or the next save would empty follows.dat.
            if (!files.fileExists("follows.dat")) throw;
            std::string kept = files.keepDamagedCopy("follows.dat");
            throw FileException(std::string(e.what()) + " Its follows were kept as " + kept + ".");
        }
        changed = !files.fileExists("users_index.txt");   // rebuild a missing index
        version++;
        loadFollows();
    }

    void save() {
        Record** records = new Record*[count > 0 ? count : 1];
        for (int i = 0; i < count; i++) records[i] = accounts[i];
        try {
            files.saveRecords("users.dat", records, count);
        } catch (...) {
            delete[] records;
            throw;
        }
        delete[] records;
        files.saveUsersIndex(accounts, count);
        saveFollows();
        changed = false;
    }

    void saveIfChanged() { if (changed) save(); }
    bool hasChanges() const { return changed; }
    void markChanged() { changed = true; }
    int getVersion() const { return version; }

    // The admin and the practice-partner bot always exist (M6).
    void ensureBuiltInAccounts() {
        if (findByUsername("admin") == nullptr)
            add(new AdminAccount("admin", "FASTagram Admin", "admin123"));
        if (findByUsername("fastbot") == nullptr)
            add(new BotAccount("fastbot", "Practice Partner"));
    }

    // ----- sign up (A1, A3, X1): throws ValidationException with a message for the form -----

    Account& signUpStudent(const std::string& typedUsername, const std::string& displayName,
                           const std::string& password, const std::string& rollText) {
        std::string username = Account::normaliseUsername(typedUsername);
        std::string problem = Account::usernameProblem(username);
        if (!problem.empty()) throw ValidationException(problem);
        requireFreeUsername(username);
        RollNumber roll(rollText);            // throws if the format is wrong
        requireFreeRollNumber(roll);
        Account* account = new StudentAccount(username, displayName, password, roll);
        add(account);
        events.publish(Event(EVENT_ACCOUNT_CREATED, account->getId()));
        return *account;
    }

    Account& signUpFaculty(const std::string& typedUsername, const std::string& displayName,
                           const std::string& password, const std::string& department) {
        std::string username = Account::normaliseUsername(typedUsername);
        std::string problem = Account::usernameProblem(username);
        if (!problem.empty()) throw ValidationException(problem);
        requireFreeUsername(username);
        Account* account = new FacultyAccount(username, displayName, password, department);
        add(account);
        events.publish(Event(EVENT_ACCOUNT_CREATED, account->getId()));
        return *account;
    }

    Account& signUpSociety(const std::string& typedUsername, const std::string& displayName,
                           const std::string& password) {
        std::string username = Account::normaliseUsername(typedUsername);
        std::string problem = Account::usernameProblem(username);
        if (!problem.empty()) throw ValidationException(problem);
        requireFreeUsername(username);
        Account* account = new SocietyAccount(username, displayName, password);
        add(account);
        events.publish(Event(EVENT_ACCOUNT_CREATED, account->getId()));
        return *account;
    }

    // The kinds a person may choose on the sign-up form (Admin and Bot are built in).
    enum SignUpKind { SIGN_UP_STUDENT, SIGN_UP_FACULTY, SIGN_UP_SOCIETY, SIGN_UP_KIND_COUNT };

    // One entry point for the form. extra = roll number (Student) or department (Faculty).
    Account& signUp(SignUpKind kind, const std::string& typedUsername, const std::string& displayName,
                    const std::string& password, const std::string& extra) {
        switch (kind) {
            case SIGN_UP_STUDENT: return signUpStudent(typedUsername, displayName, password, extra);
            case SIGN_UP_FACULTY: return signUpFaculty(typedUsername, displayName, password, extra);
            default:              return signUpSociety(typedUsername, displayName, password);
        }
    }

    // A2/A4: the current password must be right; the new one passes the Account rules.
    void changePassword(int accountId, const std::string& currentPassword, const std::string& newPassword) {
        Account* account = find(accountId);
        if (account == nullptr) throw ValidationException("Account not found");
        if (!account->checkPassword(currentPassword)) throw ValidationException("Current password is wrong");
        account->setPassword(newPassword);
        changed = true;
    }

    // ----- edit profile (A4, A5) -----

    // Display name and bio go through the account's own setters; if one is refused nothing changes.
    void updateProfile(int accountId, const std::string& displayName, const std::string& bio) {
        Account& account = requireAccount(accountId);
        std::string oldName = account.getDisplayName();
        account.setDisplayName(displayName);
        try {
            account.setBio(bio);
        } catch (...) {
            account.setDisplayName(oldName);
            throw;
        }
        touch();
    }

    // The picture file name ("" = none). Returns the old one so the caller can delete its file.
    std::string setAvatar(int accountId, const std::string& fileName) {
        Account& account = requireAccount(accountId);
        std::string old = account.getAvatar();
        account.setAvatar(fileName);
        touch();
        return old;
    }

    // A5. Becoming public lets everyone waiting in (their requests are accepted).
    void setPrivate(int accountId, bool on) {
        Account& account = requireAccount(accountId);
        account.setPrivate(on);
        if (!on) {
            for (int i = requestCount - 1; i >= 0; i--) {
                if (requests[i]->getToId() != accountId || !requests[i]->isPending()) continue;
                Account* requester = find(requests[i]->getFromId());
                if (requester == nullptr) continue;
                requests[i]->accept();
                connect(*requester, account);
                events.publish(Event(EVENT_REQUEST_ACCEPTED, accountId, requester->getId()));
            }
        }
        touch();
    }

    // ----- follow and unfollow (R2), requests (R6) -----

    // One call changes both accounts. A private account gets a request instead.
    FollowResult follow(int byId, int targetId) {
        Account* me = nullptr;
        Account* them = nullptr;
        requirePair(byId, targetId, me, them);
        if (me->isBlockedWith(*them)) throw ValidationException("You cannot follow this account");
        if (me->isFollowing(targetId)) return FOLLOW_DONE;
        if (them->isPrivate()) {
            if (hasPendingRequest(byId, targetId)) return FOLLOW_REQUESTED;
            deleteRequestBetween(byId, targetId);   // an old, answered request is replaced
            addRequest(new FollowRequest(byId, targetId));
            touch();
            events.publish(Event(EVENT_FOLLOW_REQUESTED, byId, targetId));
            return FOLLOW_REQUESTED;
        }
        connect(*me, *them);
        touch();
        events.publish(Event(EVENT_FOLLOWED, byId, targetId));
        return FOLLOW_DONE;
    }

    // Also takes back a request that is still waiting.
    void unfollow(int byId, int targetId) {
        Account* me = nullptr;
        Account* them = nullptr;
        requirePair(byId, targetId, me, them);
        bool wasFollowing = me->isFollowing(targetId);
        disconnect(*me, *them);
        int index = requestIndex(byId, targetId);
        if (index >= 0 && requests[index]->isPending()) deleteRequestAt(index);
        touch();
        if (wasFollowing) events.publish(Event(EVENT_UNFOLLOWED, byId, targetId));
    }

    bool hasPendingRequest(int fromId, int toId) const {
        int index = requestIndex(fromId, toId);
        return index >= 0 && requests[index]->isPending();
    }

    // Who is waiting for this account to answer, oldest first.
    IdList pendingRequestsTo(int accountId) const {
        IdList waiting;
        for (int i = 0; i < requestCount; i++)
            if (requests[i]->getToId() == accountId && requests[i]->isPending()) waiting.add(requests[i]->getFromId());
        return waiting;
    }

    // Only the private account the request was sent to answers it.
    void acceptRequest(int requesterId, int byId) {
        FollowRequest& request = requirePendingRequest(requesterId, byId);
        Account& requester = requireAccount(requesterId);
        Account& me = requireAccount(byId);
        request.accept();
        connect(requester, me);
        touch();
        events.publish(Event(EVENT_REQUEST_ACCEPTED, byId, requesterId));
    }

    void declineRequest(int requesterId, int byId) {
        requirePendingRequest(requesterId, byId).decline();
        touch();
        events.publish(Event(EVENT_REQUEST_DECLINED, byId, requesterId));
    }

    // ----- block, mute, restrict (R4) -----

    // Blocking ends any follow between the two, both ways, and any waiting request.
    void block(int byId, int targetId) {
        Account* me = nullptr;
        Account* them = nullptr;
        requirePair(byId, targetId, me, them);
        me->blocked.add(targetId);
        disconnect(*me, *them);
        disconnect(*them, *me);
        deleteRequestBetween(byId, targetId);
        deleteRequestBetween(targetId, byId);
        touch();
        events.publish(Event(EVENT_BLOCKED, byId, targetId));   // their notifications to each other go
    }

    void unblock(int byId, int targetId) {
        requireAccount(byId).blocked.remove(targetId);
        touch();
    }

    void setMuted(int byId, int targetId, bool on) {
        Account* me = nullptr;
        Account* them = nullptr;
        requirePair(byId, targetId, me, them);
        if (on) me->muted.add(targetId);
        else me->muted.remove(targetId);
        touch();
    }

    void setRestricted(int byId, int targetId, bool on) {
        Account* me = nullptr;
        Account* them = nullptr;
        requirePair(byId, targetId, me, them);
        if (on) me->restricted.add(targetId);
        else me->restricted.remove(targetId);
        touch();
    }

    // Who sees a comment (R4): nobody blocked either way with its writer, and a restricted
    // writer's comments on the post author's posts only by the two of them.
    bool canSeeComment(int postAuthorId, int commenterId, int viewerId) const {
        const Account* commenter = findById(commenterId);
        const Account* viewer = findById(viewerId);
        const Account* postAuthor = findById(postAuthorId);
        if (commenter != nullptr && viewer != nullptr && commenter->isBlockedWith(*viewer)) return false;
        return postAuthor == nullptr || postAuthor->showsCommentFrom(commenterId, viewerId);
    }

    // ----- delete account (A6) -----

    // Removes the account from everyone's lists and requests, then deletes it.
    // Posts, comments and likes are removed by PostManager::removeAllOf first.
    void deleteAccount(int accountId) {
        int index = -1;
        for (int i = 0; i < count; i++)
            if (accounts[i]->getId() == accountId) index = i;
        if (index < 0) throw ValidationException("That account no longer exists");
        if (!accounts[index]->canBeDeleted())
            throw ValidationException("The built-in @" + accounts[index]->getUsername() + " account cannot be deleted");
        events.publish(Event(EVENT_ACCOUNT_DELETED, accountId));   // announced while its name can still be read
        for (int i = 0; i < count; i++) {
            accounts[i]->following.remove(accountId);
            accounts[i]->followers.remove(accountId);
            accounts[i]->blocked.remove(accountId);
            accounts[i]->muted.remove(accountId);
            accounts[i]->restricted.remove(accountId);
        }
        for (int i = requestCount - 1; i >= 0; i--)
            if (requests[i]->getFromId() == accountId || requests[i]->getToId() == accountId) deleteRequestAt(i);
        delete accounts[index];
        for (int i = index; i < count - 1; i++) accounts[i] = accounts[i + 1];
        count--;
        touch();
    }

    // ----- export summary (D5) -----

    // Writes data/export_<username>.txt with the account's profile summary; returns the path.
    std::string exportProfile(int accountId, const PostManager& posts) const {
        const Account* account = findById(accountId);
        if (account == nullptr) throw ValidationException("That account no longer exists");
        Profile profile(*account, posts);
        std::ostringstream text;
        text << profile;
        return files.saveExport(account->getUsername(), text.str());
    }

    // ----- log in (A2): throws ValidationException with a message for the form -----

    void logIn(const std::string& typedUsername, const std::string& password, Session& session) {
        const Account* known = findByUsername(Account::normaliseUsername(typedUsername));
        Account* account = known == nullptr ? nullptr : find(known->getId());
        if (account == nullptr || !account->checkPassword(password))
            throw ValidationException("Wrong username or password");
        if (!account->canLogIn()) throw ValidationException("This account cannot log in");
        if (!session.logIn(account->getId()))
            throw ValidationException("Too many accounts are open; log one out first");
        if (account->hasOldPasswordHash() && Account::passwordProblem(password).empty()) {
            account->setPassword(password);   // B6: the one moment the password is known: store it as a strong hash
            changed = true;
        }
        events.publish(Event(EVENT_LOGGED_IN, account->getId()));
    }

    // ----- lookups (nullptr when not found) -----

    int size() const { return count; }
    int requestTotal() const { return requestCount; }

    const Account& at(int index) const {
        if (index < 0 || index >= count) throw ValidationException("account index out of range");
        return *accounts[index];
    }

    const Account* findById(int id) const {
        for (int i = 0; i < count; i++)
            if (accounts[i]->getId() == id) return accounts[i];
        return nullptr;
    }

    // NameSource: the username shown on posts, comments and messages.
    std::string nameOf(int accountId) const override {
        const Account* account = findById(accountId);
        return account != nullptr ? account->getUsername() : std::string("deleted user");
    }

    // NameSource: the avatar picture's file name ("" = none).
    std::string avatarOf(int accountId) const override {
        const Account* account = findById(accountId);
        return account != nullptr ? account->getAvatar() : std::string("");
    }

    const Account* findByUsername(const std::string& username) const {
        for (int i = 0; i < count; i++)
            if (accounts[i]->getUsername() == username) return accounts[i];
        return nullptr;
    }
};

#endif
