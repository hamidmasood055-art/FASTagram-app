#ifndef NOTIFICATIONMANAGER_H
#define NOTIFICATIONMANAGER_H

#include <string>
#include "core/Event.h"
#include "core/EventBus.h"
#include "core/EventListener.h"
#include "core/FileException.h"
#include "core/IdList.h"
#include "core/RecordSink.h"
#include "core/ValidationException.h"
#include "models/Account.h"
#include "models/Notification.h"
#include "services/FileManager.h"
#include "services/NotificationFactory.h"
#include "services/PostManager.h"
#include "services/UserManager.h"

// Owns every notification (N1, N2) and saves notifications.dat. It is an
// EventListener: likes, comments, follows, requests and notices raise
// notifications without the code that raised them knowing it exists; a deleted
// post, comment or account, or a block, takes the notifications about it away.
// The read state and the unread count change only through this class's own
// methods, and the count is worked out from the list itself, so the two can
// never disagree (N2). Every change is announced (EVENT_NOTIFICATIONS_CHANGED),
// so the bell's unread badge (F6) hears about it instead of asking every frame.
class NotificationManager : public RecordSink, public EventListener {
private:
    FileManager& files;
    EventBus& events;           // where "the list changed" is announced (F6)
    const UserManager& users;   // who exists, who blocked whom, who may see a notice
    const PostManager& posts;   // which posts and comments still exist (loading)
    NotificationFactory factory;
    Notification** items;   // owned, oldest first
    int count;
    int capacity;
    bool changed;
    int version;            // goes up on every change, so the screen knows when to look again

    void touch() {
        changed = true;
        version++;
        events.publish(Event(EVENT_NOTIFICATIONS_CHANGED, 0));
    }

    void add(Notification* notification) {
        if (count == capacity) {
            int newCapacity = capacity * 2;
            Notification** bigger = new Notification*[newCapacity];
            for (int i = 0; i < count; i++) bigger[i] = items[i];
            delete[] items;
            items = bigger;
            capacity = newCapacity;
        }
        items[count] = notification;
        count++;
    }

    void deleteAt(int index) {
        delete items[index];
        for (int i = index; i < count - 1; i++) items[i] = items[i + 1];
        count--;
    }

    void deleteAll() {
        for (int i = 0; i < count; i++) delete items[i];
        count = 0;
    }

    // Removes every notification that matches; true if any went.
    bool removeAboutPost(int postId) {
        bool any = false;
        for (int i = count - 1; i >= 0; i--)
            if (items[i]->getPostId() == postId) { deleteAt(i); any = true; }
        return any;
    }

    bool removeAboutComment(int commentId) {
        bool any = false;
        for (int i = count - 1; i >= 0; i--)
            if (items[i]->getCommentId() == commentId) { deleteAt(i); any = true; }
        return any;
    }

    bool removeAccount(int accountId) {
        bool any = false;
        for (int i = count - 1; i >= 0; i--)
            if (items[i]->getRecipientId() == accountId || items[i]->getActorId() == accountId) { deleteAt(i); any = true; }
        return any;
    }

    // R4: blocked people vanish from each other's notifications, both ways.
    bool removeBetween(int a, int b) {
        bool any = false;
        for (int i = count - 1; i >= 0; i--) {
            int from = items[i]->getActorId();
            int to = items[i]->getRecipientId();
            if ((from == a && to == b) || (from == b && to == a)) { deleteAt(i); any = true; }
        }
        return any;
    }

    // One notification for one recipient, if the rules allow it: never for yourself,
    // only for accounts that can log in, never between blocked people, and a notice only
    // for those allowed to see its author's posts. The same thing twice is kept once.
    void notify(const Event& event, int recipientId) {
        const Account* recipient = users.findById(recipientId);
        const Account* actor = users.findById(event.getActorId());
        if (recipient == nullptr || actor == nullptr || recipient == actor || !recipient->canLogIn()) return;
        if (recipient->isBlockedWith(*actor)) return;
        if (event.getKind() == EVENT_NOTICE_POSTED && !actor->canViewContent(recipient)) return;
        Notification* made = factory.fromEvent(event, recipientId);
        if (made == nullptr) return;
        for (int i = 0; i < count; i++) {
            if (items[i]->sameAs(*made)) {
                delete made;
                return;
            }
        }
        add(made);
        touch();
    }

    // A loaded notification is about a post or comment that still exists.
    bool targetExists(const Notification& notification) const {
        if (notification.getPostId() == 0) return true;
        const Post* post = posts.findById(notification.getPostId());
        if (post == nullptr) return false;
        return notification.getCommentId() == 0 || post->findComment(notification.getCommentId()) != nullptr;
    }

    // The first loaded notification that names an account that does not exist; "" if none.
    std::string findBadAccount() const {
        for (int i = 0; i < count; i++) {
            if (users.findById(items[i]->getRecipientId()) == nullptr || users.findById(items[i]->getActorId()) == nullptr)
                return "notification " + std::to_string(items[i]->getId()) + " names an account that does not exist";
            for (int j = i + 1; j < count; j++)
                if (items[i]->getId() == items[j]->getId())
                    return "two notifications have Id " + std::to_string(items[i]->getId());
        }
        return "";
    }

public:
    NotificationManager(FileManager& fileManager, EventBus& eventBus, const UserManager& userManager, const PostManager& postManager)
        : files(fileManager), events(eventBus), users(userManager), posts(postManager), items(new Notification*[16]), count(0), capacity(16),
          changed(false), version(0) {}

    NotificationManager(const NotificationManager&) = delete;
    NotificationManager& operator=(const NotificationManager&) = delete;

    ~NotificationManager() {
        deleteAll();
        delete[] items;
    }

    // ----- EventListener: what each event means for the list -----
    void onEvent(const Event& event) override {
        switch (event.getKind()) {
            case EVENT_POST_LIKED:
            case EVENT_COMMENT_LIKED:
            case EVENT_COMMENT_ADDED:
            case EVENT_REPLY_ADDED:
            case EVENT_FOLLOWED:
            case EVENT_FOLLOW_REQUESTED:
            case EVENT_REQUEST_ACCEPTED:   // the requester hears that the private account said yes
            case EVENT_POST_SHARED:        // I4: "sent you a post"
            case EVENT_STORY_REPLIED:      // S4: "replied to your story"
                notify(event, event.getReceiverId());
                break;
            case EVENT_NOTICE_POSTED:      // X2: one notification for each account
                for (int i = 0; i < users.size(); i++) notify(event, users.at(i).getId());
                break;
            case EVENT_POST_DELETED:
                if (removeAboutPost(event.getPostId())) touch();
                break;
            case EVENT_COMMENT_DELETED:
                if (removeAboutComment(event.getCommentId())) touch();
                break;
            case EVENT_ACCOUNT_DELETED:
                if (removeAccount(event.getActorId())) touch();
                break;
            case EVENT_BLOCKED:
                if (removeBetween(event.getActorId(), event.getReceiverId())) touch();
                break;
            default:
                break;   // sign-ups, log-ins and the rest only go to the activity log
        }
    }

    // ----- reading the list -----

    // The recipient's notifications, newest first, as Ids.
    IdList idsFor(int recipientId) const {
        IdList result;
        for (int i = count - 1; i >= 0; i--)
            if (items[i]->getRecipientId() == recipientId) result.add(items[i]->getId());
        return result;
    }

    const Notification* findById(int id) const {
        for (int i = 0; i < count; i++)
            if (items[i]->getId() == id) return items[i];
        return nullptr;
    }

    // N2: counted from the list itself, inside this class, so it is always right.
    // X9 daily digest: the recipient's unread notifications made in [from, to).
    int unreadBetween(int recipientId, const Time& from, const Time& to) const {
        int total = 0;
        for (int i = 0; i < count; i++) {
            const Notification& item = *items[i];
            if (item.getRecipientId() == recipientId && !item.isRead() && !(item.getCreated() < from) && item.getCreated() < to)
                total++;
        }
        return total;
    }

    int unreadCount(int recipientId) const {
        int total = 0;
        for (int i = 0; i < count; i++)
            if (items[i]->getRecipientId() == recipientId && !items[i]->isRead()) total++;
        return total;
    }

    int size() const { return count; }
    int getVersion() const { return version; }

    // ----- read state (N2): the only ways the list and the count change from a screen -----

    // Only the recipient may mark their own notification.
    void markRead(int notificationId, int recipientId) {
        for (int i = 0; i < count; i++) {
            if (items[i]->getId() != notificationId) continue;
            if (items[i]->getRecipientId() != recipientId) throw ValidationException("That is not your notification");
            if (!items[i]->isRead()) {
                items[i]->markRead();
                touch();
            }
            return;
        }
        throw ValidationException("That notification no longer exists");
    }

    void markAllRead(int recipientId) {
        bool any = false;
        for (int i = 0; i < count; i++) {
            if (items[i]->getRecipientId() == recipientId && !items[i]->isRead()) {
                items[i]->markRead();
                any = true;
            }
        }
        if (any) touch();
    }

    // Clears the recipient's list (other people's stay).
    void clearAll(int recipientId) {
        bool any = false;
        for (int i = count - 1; i >= 0; i--)
            if (items[i]->getRecipientId() == recipientId) { deleteAt(i); any = true; }
        if (any) touch();
    }

    // ----- loading and saving -----

    void accept(Record* record) override {
        Notification* notification = dynamic_cast<Notification*>(record);   // safe check: is this a Notification?
        if (notification == nullptr) {
            delete record;
            throw FileException("notifications.dat holds a record that is not a notification");
        }
        add(notification);
    }

    // After users.dat and posts.dat. A notification naming a missing account (users.dat was
    // lost?) or two with one Id make the file damaged: it is kept aside. Notifications about
    // posts or comments that are gone are simply dropped (that is what deleting them does too).
    void load() {
        deleteAll();
        files.loadRecords("notifications.dat", factory, *this);
        std::string problem = findBadAccount();
        if (!problem.empty()) {
            deleteAll();
            std::string kept = files.keepDamagedCopy("notifications.dat");
            throw FileException("notifications.dat is damaged (" + problem + "). It was kept as " + kept
                                + " and the program starts without it.");
        }
        changed = false;
        for (int i = count - 1; i >= 0; i--) {
            Notification::raiseNextIdAbove(items[i]->getId());
            if (!targetExists(*items[i])) {
                deleteAt(i);
                changed = true;   // written again without them
            }
        }
        version++;
    }

    void save() {
        Record** records = new Record*[count > 0 ? count : 1];
        for (int i = 0; i < count; i++) records[i] = items[i];
        try {
            files.saveRecords("notifications.dat", records, count);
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
};

#endif
