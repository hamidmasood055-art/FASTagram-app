#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <istream>
#include <ostream>
#include <string>
#include "core/BinaryIO.h"
#include "core/IdList.h"
#include "core/PasswordHasher.h"
#include "core/Record.h"
#include "core/RollNumber.h"
#include "core/Time.h"
#include "core/ValidationException.h"

// Base of the account family (A1, A3): Student, Faculty, Society, Admin, Bot.
// All rules live here: private data, a constructor that checks everything,
// and validated setters, so no screen can create or leave an invalid account.
// Each kind answers permission questions in its own way (virtual functions),
// so no code needs to check which kind of account it holds.
// The account also holds its side of the social graph (R2, R4) and the one
// visibility rule, canViewContent (A5, R4), that every screen asks.
class Account : public Record {
    friend class UserManager;   // the only class that changes the follow/block lists (both sides in one call)

private:
    static inline int nextId = 1;   // next free account Id (saved in config.txt)

    int id;
    std::string username;
    std::string displayName;
    std::string bio;
    std::string avatar;            // image file name, "" = default avatar
    std::string salt;
    std::string passwordHash;   // Argon2id as hex (B6); "djb2$..." for an account from before; "" = no password opens it
    bool privateAccount;
    Time created;

    // The social graph. Saved in follows.dat by UserManager, not in users.dat.
    IdList following;    // accounts this one follows
    IdList followers;    // accounts that follow this one (always the mirror of the others' following)
    IdList blocked;      // R4: they vanish both ways
    IdList muted;        // R4: their posts are hidden from this account's feeds
    IdList restricted;   // R4: their comments on this account's posts are seen only by the two of them

    static std::string lowerCase(const std::string& text) {
        std::string result = text;
        for (int i = 0; i < (int)result.length(); i++)
            if (result[i] >= 'A' && result[i] <= 'Z') result[i] = (char)(result[i] - 'A' + 'a');
        return result;
    }

    static bool isLowerLetter(char c) { return c >= 'a' && c <= 'z'; }
    static bool isDigit(char c) { return c >= '0' && c <= '9'; }

    static std::string trimmed(const std::string& text) {
        int start = 0;
        int end = (int)text.length();
        while (start < end && text[start] == ' ') start++;
        while (end > start && text[end - 1] == ' ') end--;
        return text.substr(start, end - start);
    }

protected:
    // Used only by AccountFactory through the derived classes: an empty
    // account that read() fills from the file (read() re-checks every rule).
    Account() : id(0), passwordHash(""), privateAccount(false) {}

    // A brand-new account: every field is validated, then it gets the next Id.
    Account(const std::string& user, const std::string& display, const std::string& password)
        : id(0), passwordHash(""), privateAccount(false), created(Time::now()) {
        setUsername(user);
        setDisplayName(display);
        setPassword(password);
        id = nextId;
        nextId++;
    }

    // Derived classes call this from their own read() after Account::read().
    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

public:
    static const int MIN_USERNAME = 3;
    static const int MAX_USERNAME = 20;
    static const int MAX_DISPLAY_NAME = 40;
    static const int MIN_PASSWORD = 6;
    static const int MAX_PASSWORD = 64;
    static const int MAX_BIO = 150;

    Account(const Account&) = delete;
    Account& operator=(const Account&) = delete;
    virtual ~Account() {}

    // ----- Id counter (D1) -----
    static int peekNextId() { return nextId; }
    static void setNextId(int value) { nextId = value < 1 ? 1 : value; }
    static void raiseNextIdAbove(int usedId) { if (usedId >= nextId) nextId = usedId + 1; }

    // What a person types -> stored form: spaces removed at the ends, lower-case.
    static std::string normaliseUsername(const std::string& typed) { return lowerCase(trimmed(typed)); }

    // ----- rules, usable before an account exists (sign-up form hints) -----

    // Lower-case letters, digits, '.' and '_'; starts with a letter; 3-20 characters.
    static std::string usernameProblem(const std::string& text) {
        if ((int)text.length() < MIN_USERNAME) return "Username must be at least 3 characters";
        if ((int)text.length() > MAX_USERNAME) return "Username must be at most 20 characters";
        if (!isLowerLetter(text[0])) return "Username must start with a lower-case letter";
        for (int i = 0; i < (int)text.length(); i++) {
            char c = text[i];
            if (!isLowerLetter(c) && !isDigit(c) && c != '.' && c != '_')
                return "Username may use only a-z, 0-9, '.' and '_'";
        }
        return "";
    }

    static std::string passwordProblem(const std::string& text) {
        if ((int)text.length() < MIN_PASSWORD) return "Password must be at least 6 characters";
        if ((int)text.length() > MAX_PASSWORD) return "Password must be at most 64 characters";
        return "";
    }

    // ----- getters (const: they only read) -----
    int getId() const override { return id; }
    const std::string& getUsername() const { return username; }
    const std::string& getDisplayName() const { return displayName; }
    const std::string& getBio() const { return bio; }
    const std::string& getAvatar() const { return avatar; }
    bool isPrivate() const { return privateAccount; }
    const Time& getCreated() const { return created; }

    // ----- the social graph (R2, R4): read here, changed only by UserManager -----
    int followerCount() const { return followers.size(); }
    int followingCount() const { return following.size(); }
    const IdList& getFollowers() const { return followers; }
    const IdList& getFollowing() const { return following; }
    bool isFollowing(int accountId) const { return following.contains(accountId); }
    bool isFollowedBy(int accountId) const { return followers.contains(accountId); }
    bool isBlocking(int accountId) const { return blocked.contains(accountId); }
    bool isMuting(int accountId) const { return muted.contains(accountId); }
    bool isRestricting(int accountId) const { return restricted.contains(accountId); }

    // R4: one of the two blocked the other.
    bool isBlockedWith(const Account& other) const { return isBlocking(other.id) || other.isBlocking(id); }

    // THE visibility rule (A5, R4), asked by the feed, explore, profile and people lists:
    // may this person see my posts and lists? viewer nullptr = nobody signed in.
    bool canViewContent(const Account* viewer) const {
        if (viewer != nullptr && viewer->id == id) return true;
        if (viewer != nullptr && isBlockedWith(*viewer)) return false;
        if (!privateAccount) return true;
        return viewer != nullptr && followers.contains(viewer->id);   // private: approved followers only
    }

    // R4 restrict: a comment on my post from someone I restrict is seen only by the two of us.
    bool showsCommentFrom(int commenterId, int viewerId) const {
        return !restricted.contains(commenterId) || viewerId == id || viewerId == commenterId;
    }

    bool checkPassword(const std::string& password) const {
        return PasswordHasher::matches(salt, password, passwordHash);
    }

    // B6: the password is still kept the weak old way (an account made before the hash library).
    bool hasOldPasswordHash() const { return PasswordHasher::isOld(passwordHash); }

    // ----- validated setters (A4) -----
    void setUsername(const std::string& text) {
        std::string problem = usernameProblem(text);
        if (!problem.empty()) throw ValidationException(problem);
        username = text;
    }

    void setDisplayName(const std::string& text) {
        std::string clean = trimmed(text);
        if (clean.empty()) throw ValidationException("Display name cannot be empty");
        if ((int)clean.length() > MAX_DISPLAY_NAME) throw ValidationException("Display name must be at most 40 characters");
        displayName = clean;
    }

    void setBio(const std::string& text) {
        if ((int)text.length() > MAX_BIO) throw ValidationException("Bio must be at most 150 characters");
        bio = text;
    }

    void setAvatar(const std::string& fileName) { avatar = fileName; }
    void setPrivate(bool on) { privateAccount = on; }

    // A new salt every time, so the same password never gives the same stored number.
    void setPassword(const std::string& password) {
        std::string problem = passwordProblem(password);
        if (!problem.empty()) throw ValidationException(problem);
        salt = PasswordHasher::makeSalt();
        passwordHash = PasswordHasher::hash(salt, password);
    }

    // ----- what each kind of account may do (A3) -----
    virtual std::string badgeLabel() const = 0;
    virtual bool canLogIn() const { return true; }
    virtual bool canPostNotice() const { return false; }      // X2
    virtual bool canDeleteAnyPost() const { return false; }   // P5: Admin only
    virtual bool canReadReports() const { return false; }     // I5: Admin only
    virtual bool canBeDeleted() const { return true; }        // A6: the built-in Admin and Bot say no
    virtual bool hasMembers() const { return false; }         // X5: Society only (people join and leave it)
    virtual RollNumber getRollNumber() const { return RollNumber(); }   // X1: Student only
    virtual std::string autoReply(const std::string& incoming) const {  // M6: Bot only
        (void)incoming;
        return "";
    }

    // ----- binary record (D1): the derived write()/read() call these first -----
    // (The follow/block lists are not part of this record: they are saved in follows.dat.)
    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, id);
        BinaryIO::writeString(out, username);
        BinaryIO::writeString(out, displayName);
        BinaryIO::writeString(out, bio);
        BinaryIO::writeString(out, avatar);
        BinaryIO::writeString(out, salt);
        BinaryIO::writeString(out, passwordHash);   // since file version 4; a number before
        BinaryIO::writeBool(out, privateAccount);
        BinaryIO::writeLong(out, created.getSeconds());
    }

    // Goes through the same setters as a new account, so a bad record is rejected.
    void read(std::istream& in) override {
        int readId = BinaryIO::readInt(in);
        require(readId >= 1, "account Id must be 1 or more");
        id = readId;
        setUsername(BinaryIO::readString(in));
        setDisplayName(BinaryIO::readString(in));
        setBio(BinaryIO::readString(in));
        setAvatar(BinaryIO::readString(in));
        salt = BinaryIO::readString(in);
        require(!salt.empty(), "account has no password salt");
        passwordHash = BinaryIO::fileVersion() >= 4 ? BinaryIO::readString(in)
                     : PasswordHasher::fromOldNumber((unsigned long long)BinaryIO::readLong(in));
        require(passwordHash.empty() || hasOldPasswordHash() || (int)passwordHash.length() == PasswordHasher::HASH_LENGTH,
                "account has a bad password hash");
        privateAccount = BinaryIO::readBool(in);
        created = Time(BinaryIO::readLong(in));
    }
};

// One line of users_index.txt: username, roll number ("-" if none), Id.
inline std::ostream& operator<<(std::ostream& out, const Account& account) {
    return out << account.getUsername() << " " << account.getRollNumber() << " " << account.getId();
}

#endif
