#ifndef GROUPMANAGER_H
#define GROUPMANAGER_H

#include <string>
#include "core/Event.h"
#include "core/EventBus.h"
#include "core/EventListener.h"
#include "core/Time.h"
#include "core/FileException.h"
#include "core/IdList.h"
#include "core/RecordSink.h"
#include "core/ValidationException.h"
#include "models/Account.h"
#include "models/Collection.h"
#include "models/GroupRole.h"
#include "models/OutsiderRole.h"
#include "models/PostDraft.h"
#include "models/SocietyMembers.h"
#include "models/StudyGroup.h"
#include "services/Feed.h"
#include "services/FileManager.h"
#include "services/GroupFactory.h"
#include "services/PostManager.h"
#include "services/UserManager.h"

// Owns every group and saves groups.dat: the members of each society (X5) and the
// study groups (X6). Groups hold account Ids only (aggregation). Rules that need the
// accounts live here: a society must be an account that hasMembers(), people who
// blocked each other cannot be put together (R4). What a person may do in a study
// group is asked of their GroupRole. Every change is announced on the EventBus.
// It also keeps everyone's saved posts (P8): collections of post Ids, private to their
// owner (saving is not announced). It is an EventListener: a post deleted for good
// leaves every collection (handbook section 7: "its saved entries are removed").
class GroupManager : public RecordSink, public EventListener {
public:
    static const int MAX_COLLECTIONS = 10;   // named collections per person (the screens list them in one place)

private:
    FileManager& files;
    EventBus& events;
    const UserManager& users;     // not owned
    GroupFactory factory;
    SocietyMembers** societies;   // owned: one per society that has had members
    int societyCount;
    int societyCapacity;
    StudyGroup** studyGroups;     // owned
    int groupCount;
    int groupCapacity;
    Collection** collections;     // owned: saved posts (P8)
    int collectionCount;
    int collectionCapacity;
    bool changed;
    int version;                  // goes up on every change, so screens know
    std::string loadProblem;

    void touch() {
        changed = true;
        version++;
    }

    void addSociety(SocietyMembers* group) {
        if (societyCount == societyCapacity) {
            societyCapacity *= 2;
            SocietyMembers** bigger = new SocietyMembers*[societyCapacity];
            for (int i = 0; i < societyCount; i++) bigger[i] = societies[i];
            delete[] societies;
            societies = bigger;
        }
        societies[societyCount] = group;
        societyCount++;
    }

    void addStudyGroup(StudyGroup* group) {
        if (groupCount == groupCapacity) {
            groupCapacity *= 2;
            StudyGroup** bigger = new StudyGroup*[groupCapacity];
            for (int i = 0; i < groupCount; i++) bigger[i] = studyGroups[i];
            delete[] studyGroups;
            studyGroups = bigger;
        }
        studyGroups[groupCount] = group;
        groupCount++;
    }

    void addCollection(Collection* collection) {
        if (collectionCount == collectionCapacity) {
            collectionCapacity *= 2;
            Collection** bigger = new Collection*[collectionCapacity];
            for (int i = 0; i < collectionCount; i++) bigger[i] = collections[i];
            delete[] collections;
            collections = bigger;
        }
        collections[collectionCount] = collection;
        collectionCount++;
    }

    void deleteAll() {
        for (int i = 0; i < societyCount; i++) delete societies[i];
        for (int i = 0; i < groupCount; i++) delete studyGroups[i];
        for (int i = 0; i < collectionCount; i++) delete collections[i];
        societyCount = 0;
        groupCount = 0;
        collectionCount = 0;
        version++;
    }

    int collectionIndex(int collectionId) const {
        for (int i = 0; i < collectionCount; i++)
            if (collections[i]->getId() == collectionId) return i;
        return -1;
    }

    // The person's default collection ("All saved"), made the first time they save; nullptr if none yet.
    Collection* defaultOf(int ownerId) const {
        for (int i = 0; i < collectionCount; i++)
            if (collections[i]->getOwnerId() == ownerId && collections[i]->isDefault()) return collections[i];
        return nullptr;
    }

    Collection& requireOwnCollection(int collectionId, int ownerId) {
        int index = collectionIndex(collectionId);
        if (index < 0) throw ValidationException("That collection no longer exists");
        if (collections[index]->getOwnerId() != ownerId) throw ValidationException("That is not your collection");
        return *collections[index];
    }

    static std::string lowered(std::string text) {
        for (int i = 0; i < (int)text.length(); i++)
            if (text[i] >= 'A' && text[i] <= 'Z') text[i] = (char)(text[i] - 'A' + 'a');
        return text;
    }

    static std::string trimmed(const std::string& text) {
        size_t first = text.find_first_not_of(' ');
        if (first == std::string::npos) return "";
        size_t last = text.find_last_not_of(' ');
        return text.substr(first, last - first + 1);
    }

    int societyIndex(int societyId) const {
        for (int i = 0; i < societyCount; i++)
            if (societies[i]->getOwnerId() == societyId) return i;
        return -1;
    }

    int groupIndex(int groupId) const {
        for (int i = 0; i < groupCount; i++)
            if (studyGroups[i]->getId() == groupId) return i;
        return -1;
    }

    StudyGroup& requireGroup(int groupId) {
        int index = groupIndex(groupId);
        if (index < 0) throw ValidationException("That group no longer exists");
        return *studyGroups[index];
    }

    const Account& requireAccount(int accountId) const {
        const Account* account = users.findById(accountId);
        if (account == nullptr) throw ValidationException("That account no longer exists");
        return *account;
    }

    bool idUsed(int groupId) const {
        for (int i = 0; i < societyCount; i++)
            if (societies[i]->getId() == groupId) return true;
        return groupIndex(groupId) >= 0;
    }

    bool allExist(const IdList& ids) const {
        for (int i = 0; i < ids.size(); i++)
            if (users.findById(ids[i]) == nullptr) return false;
        return true;
    }

    // After groups.dat: every account named exists, societies are society accounts, Ids are unique.
    void checkLoaded() {
        for (int i = 0; i < societyCount && loadProblem.empty(); i++) {
            const Account* society = users.findById(societies[i]->getOwnerId());
            if (society == nullptr || !society->hasMembers() || !allExist(societies[i]->getMembers()))
                loadProblem = "group " + std::to_string(societies[i]->getId()) + " names an account that does not exist";
            for (int j = i + 1; j < societyCount; j++)
                if (societies[j]->getOwnerId() == societies[i]->getOwnerId()) loadProblem = "a society is listed twice";
        }
        for (int i = 0; i < groupCount && loadProblem.empty(); i++)
            if (!allExist(studyGroups[i]->getMembers()))
                loadProblem = "group " + std::to_string(studyGroups[i]->getId()) + " names an account that does not exist";
        for (int i = 0; i < collectionCount && loadProblem.empty(); i++) {
            if (users.findById(collections[i]->getOwnerId()) == nullptr)
                loadProblem = "collection " + std::to_string(collections[i]->getId()) + " belongs to an account that does not exist";
            for (int j = i + 1; j < collectionCount; j++)
                if (collections[j]->getOwnerId() == collections[i]->getOwnerId() && collections[j]->getName() == collections[i]->getName())
                    loadProblem = "two collections of one person have the same name";
        }
        IdList ids;   // every group Id is used once (add() refuses an Id that is already there)
        for (int i = 0; i < societyCount && loadProblem.empty(); i++)
            if (!ids.add(societies[i]->getId())) loadProblem = "two groups have Id " + std::to_string(societies[i]->getId());
        for (int i = 0; i < groupCount && loadProblem.empty(); i++)
            if (!ids.add(studyGroups[i]->getId())) loadProblem = "two groups have Id " + std::to_string(studyGroups[i]->getId());
        for (int i = 0; i < collectionCount && loadProblem.empty(); i++)
            if (!ids.add(collections[i]->getId())) loadProblem = "two groups have Id " + std::to_string(collections[i]->getId());
    }

public:
    GroupManager(FileManager& fileManager, EventBus& eventBus, const UserManager& userManager)
        : files(fileManager), events(eventBus), users(userManager), societies(new SocietyMembers*[4]), societyCount(0),
          societyCapacity(4), studyGroups(new StudyGroup*[4]), groupCount(0), groupCapacity(4),
          collections(new Collection*[4]), collectionCount(0), collectionCapacity(4), changed(false), version(0) {}

    GroupManager(const GroupManager&) = delete;
    GroupManager& operator=(const GroupManager&) = delete;

    ~GroupManager() {
        deleteAll();
        delete[] societies;
        delete[] studyGroups;
        delete[] collections;
    }

    // ----- loading and saving -----

    void accept(Record* record) override {
        SocietyMembers* society = dynamic_cast<SocietyMembers*>(record);   // safe check: which kind of group?
        if (society != nullptr) {
            addSociety(society);
            return;
        }
        StudyGroup* group = dynamic_cast<StudyGroup*>(record);
        if (group != nullptr) {
            addStudyGroup(group);
            return;
        }
        Collection* collection = dynamic_cast<Collection*>(record);
        if (collection == nullptr) {
            delete record;
            throw FileException("groups.dat holds a record that is not a group");
        }
        addCollection(collection);
    }

    // groups.dat (after users.dat); a group naming a missing account, or two with one Id,
    // make it damaged: it is kept aside and the program starts without the groups.
    void load() {
        deleteAll();
        loadProblem = "";
        files.loadRecords("groups.dat", factory, *this);
        checkLoaded();
        if (!loadProblem.empty()) {
            std::string problem = loadProblem;
            loadProblem = "";
            deleteAll();
            std::string kept = files.keepDamagedCopy("groups.dat");
            throw FileException("groups.dat is damaged (" + problem + "). It was kept as " + kept
                                + " and the program starts without the groups.");
        }
        for (int i = 0; i < societyCount; i++) Group::raiseNextIdAbove(societies[i]->getId());
        for (int i = 0; i < groupCount; i++) Group::raiseNextIdAbove(studyGroups[i]->getId());
        for (int i = 0; i < collectionCount; i++) Group::raiseNextIdAbove(collections[i]->getId());
        changed = false;
    }

    void save() {
        int total = societyCount + groupCount + collectionCount;
        Record** records = new Record*[total > 0 ? total : 1];
        for (int i = 0; i < societyCount; i++) records[i] = societies[i];
        for (int i = 0; i < groupCount; i++) records[societyCount + i] = studyGroups[i];
        for (int i = 0; i < collectionCount; i++) records[societyCount + groupCount + i] = collections[i];
        try {
            files.saveRecords("groups.dat", records, total);
        } catch (...) {
            delete[] records;
            throw;
        }
        delete[] records;
        changed = false;
    }

    void saveIfChanged() { if (changed) save(); }
    bool hasChanges() const { return changed; }
    void markChanged() { changed = true; }
    int getVersion() const { return version; }

    // ----- societies (X5) -----

    bool isMember(int societyId, int accountId) const {
        int index = societyIndex(societyId);
        return index >= 0 && societies[index]->isMember(accountId);
    }

    int memberCount(int societyId) const {
        int index = societyIndex(societyId);
        return index < 0 ? 0 : societies[index]->memberCount();
    }

    IdList membersOf(int societyId) const {
        int index = societyIndex(societyId);
        return index < 0 ? IdList() : societies[index]->getMembers();
    }

    void join(int societyId, int accountId) {
        const Account& society = requireAccount(societyId);
        const Account& person = requireAccount(accountId);
        if (!society.hasMembers()) throw ValidationException("Only societies have members");
        if (person.isBlockedWith(society)) throw ValidationException("You cannot join this society");
        int index = societyIndex(societyId);
        if (index < 0) {
            addSociety(new SocietyMembers(societyId));
            index = societyCount - 1;
        }
        societies[index]->join(accountId);
        touch();
        events.publish(Event(EVENT_SOCIETY_JOINED, accountId, societyId));
    }

    void leave(int societyId, int accountId) {
        int index = societyIndex(societyId);
        if (index < 0) throw ValidationException("You are not a member");
        societies[index]->leave(accountId);
        touch();
        events.publish(Event(EVENT_SOCIETY_LEFT, accountId, societyId));
    }

    // ----- study groups (X6) -----

    int createStudyGroup(int ownerId, const std::string& name) {
        requireAccount(ownerId);
        StudyGroup* group = new StudyGroup(ownerId, name);
        addStudyGroup(group);
        touch();
        events.publish(Event(EVENT_GROUP_CREATED, ownerId, 0, 0, 0, group->getId()));
        return group->getId();
    }

    const StudyGroup* findStudyGroup(int groupId) const {
        int index = groupIndex(groupId);
        return index < 0 ? nullptr : studyGroups[index];
    }

    // The study groups this account is in, oldest first.
    IdList studyGroupsOf(int accountId) const {
        IdList result;
        for (int i = 0; i < groupCount; i++)
            if (studyGroups[i]->isMember(accountId)) result.add(studyGroups[i]->getId());
        return result;
    }

    // The person's role in the group; an outsider's role when the group is gone.
    const GroupRole& roleOf(int groupId, int accountId) const {
        static const OutsiderRole outsider;
        int index = groupIndex(groupId);
        if (index < 0) return outsider;
        return studyGroups[index]->roleOf(accountId);
    }

    void addMember(int groupId, int byId, int accountId) {
        StudyGroup& group = requireGroup(groupId);
        const Account& by = requireAccount(byId);
        const Account& person = requireAccount(accountId);
        if (by.isBlockedWith(person)) throw ValidationException("You cannot add this person");
        group.addMember(byId, accountId);
        touch();
        events.publish(Event(EVENT_GROUP_MEMBER_ADDED, byId, accountId, 0, 0, groupId));
    }

    // The username as typed in the screen's box.
    void addMemberByName(int groupId, int byId, const std::string& typedUsername) {
        const Account* person = users.findByUsername(Account::normaliseUsername(typedUsername));
        if (person == nullptr) throw ValidationException("No account called @" + Account::normaliseUsername(typedUsername));
        addMember(groupId, byId, person->getId());
    }

    // Someone removes a person, or a person leaves (byId == accountId).
    void removeMember(int groupId, int byId, int accountId) {
        requireGroup(groupId).removeMember(byId, accountId);
        touch();
        events.publish(Event(EVENT_GROUP_MEMBER_REMOVED, byId, accountId, 0, 0, groupId));
    }

    void promote(int groupId, int byId, int accountId) {
        requireGroup(groupId).promote(byId, accountId);
        touch();
        events.publish(Event(EVENT_GROUP_MODERATOR_ADDED, byId, accountId, 0, 0, groupId));
    }

    // A text post into the group's own feed, if the author's role may post.
    const Post& postText(int groupId, const Account& author, const std::string& text, PostManager& posts) {
        if (!roleOf(groupId, author.getId()).canPost()) throw ValidationException("Only members can post in this group");
        return posts.publish(PostDraft(POST_TEXT).setCaption(text).setGroup(groupId), author);
    }

    // ----- saved posts and collections (P8) -----

    // May this person save this post now? Only a post they can see (Feed::canSee: published,
    // not archived, not scheduled for later, not in a study group, its author lets them).
    bool canSave(int personId, int postId, const PostManager& posts) const {
        const Post* post = posts.findById(postId);
        if (post == nullptr) return false;
        return Feed::canSee(*post, users.findById(post->getAuthorId()), users.findById(personId), Time::now());
    }

    // Saved at all (in the default collection, which holds everything the person saved)?
    bool isSaved(int personId, int postId) const {
        const Collection* saved = defaultOf(personId);
        return saved != nullptr && saved->contains(postId);
    }

    // The bookmark: saves the post, or, if it is saved, takes it out of every collection
    // of this person. Returns true if it is saved now.
    bool toggleSaved(int personId, int postId, const PostManager& posts) {
        if (isSaved(personId, postId)) {
            for (int i = 0; i < collectionCount; i++)
                if (collections[i]->getOwnerId() == personId) collections[i]->remove(postId);
            touch();
            return false;
        }
        if (!canSave(personId, postId, posts)) throw ValidationException("This post cannot be saved");
        Collection* saved = defaultOf(personId);
        if (saved == nullptr) {
            saved = new Collection(personId, "");
            addCollection(saved);
        }
        saved->add(postId);
        touch();
        return true;
    }

    // A new named collection; names are unique per person (ignoring capitals and outer spaces).
    int createCollection(int personId, const std::string& typedName) {
        requireAccount(personId);
        std::string name = trimmed(typedName);
        if (name.empty()) throw ValidationException("Give the collection a name");
        IdList mine = collectionsOf(personId);
        if (mine.size() >= MAX_COLLECTIONS) throw ValidationException("You can have up to 10 collections");
        for (int i = 0; i < mine.size(); i++)
            if (lowered(findCollection(mine[i])->getName()) == lowered(name))
                throw ValidationException("You already have a collection called " + name);
        Collection* collection = new Collection(personId, name);   // checks the length first; a refused one uses no Id
        addCollection(collection);
        touch();
        return collection->getId();
    }

    // Puts a post into (or takes it out of) one of the person's named collections. A post put
    // into a collection is saved (in "All saved") too; taking it out leaves it saved.
    void setInCollection(int collectionId, int personId, int postId, bool in, const PostManager& posts) {
        Collection& collection = requireOwnCollection(collectionId, personId);
        if (collection.isDefault()) throw ValidationException("Use the bookmark for All saved");
        if (!in) {
            if (collection.remove(postId)) touch();
            return;
        }
        if (!isSaved(personId, postId)) toggleSaved(personId, postId, posts);   // checks the post may be saved
        if (collection.add(postId)) touch();
    }

    // The person's named collections, oldest first (the default one is not listed).
    IdList collectionsOf(int personId) const {
        IdList result;
        for (int i = 0; i < collectionCount; i++)
            if (collections[i]->getOwnerId() == personId && !collections[i]->isDefault()) result.add(collections[i]->getId());
        return result;
    }

    const Collection* findCollection(int collectionId) const {
        int index = collectionIndex(collectionId);
        return index < 0 ? nullptr : collections[index];
    }

    // The post Ids of one of the person's collections (0 = the default one, "All saved").
    IdList savedPosts(int personId, int collectionId) const {
        const Collection* collection = collectionId == 0 ? defaultOf(personId) : findCollection(collectionId);
        if (collection == nullptr || collection->getOwnerId() != personId) return IdList();
        return collection->getPosts();
    }

    // A post deleted for good leaves every collection.
    void forgetPost(int postId) {
        bool any = false;
        for (int i = 0; i < collectionCount; i++)
            if (collections[i]->remove(postId)) any = true;
        if (any) touch();
    }

    // ----- EventListener -----
    void onEvent(const Event& event) override {
        if (event.getKind() == EVENT_POST_DELETED) forgetPost(event.getPostId());
    }

    // ----- deleted accounts (A6) -----

    // The account leaves every society and study group; its own society's member list goes;
    // a study group it owned passes to a moderator or member, or goes if nobody is left;
    // its collections (P8) go.
    void removeAllOf(int accountId) {
        bool any = false;
        int i = 0;
        while (i < collectionCount) {
            if (collections[i]->getOwnerId() != accountId) {
                i++;
                continue;
            }
            delete collections[i];
            for (int j = i; j < collectionCount - 1; j++) collections[j] = collections[j + 1];
            collectionCount--;
            any = true;
        }
        i = 0;
        while (i < societyCount) {
            if (societies[i]->getOwnerId() == accountId) {
                delete societies[i];
                for (int j = i; j < societyCount - 1; j++) societies[j] = societies[j + 1];
                societyCount--;
                any = true;
                continue;
            }
            if (societies[i]->isMember(accountId)) {
                societies[i]->forget(accountId);
                any = true;
            }
            i++;
        }
        i = 0;
        while (i < groupCount) {
            if (!studyGroups[i]->isMember(accountId)) {
                i++;
                continue;
            }
            any = true;
            if (studyGroups[i]->forget(accountId)) {
                i++;
                continue;
            }
            delete studyGroups[i];
            for (int j = i; j < groupCount - 1; j++) studyGroups[j] = studyGroups[j + 1];
            groupCount--;
        }
        if (any) touch();
    }
};

#endif
