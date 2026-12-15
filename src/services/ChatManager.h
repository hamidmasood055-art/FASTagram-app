#ifndef CHATMANAGER_H
#define CHATMANAGER_H

#include <string>
#include "core/Event.h"
#include "core/EventBus.h"
#include "core/EventListener.h"
#include "core/FileException.h"
#include "core/IdList.h"
#include "core/RecordSink.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/Account.h"
#include "models/Chat.h"
#include "models/Message.h"
#include "models/PhotoMessage.h"
#include "models/Post.h"
#include "models/SharedPostMessage.h"
#include "models/Story.h"
#include "models/StoryReplyMessage.h"
#include "models/TextMessage.h"
#include "services/Feed.h"
#include "services/FileManager.h"
#include "services/MessageFactory.h"
#include "services/PendingReply.h"
#include "services/UserManager.h"

// Owns every chat (and, through them, every message) and saves messages.dat (M1-M3).
// Chats are kept with the most recent activity first: a chat moves to the front when
// a message is sent, so the chat list needs no sorting.
// Rules: two different accounts that exist and have not blocked each other (R4);
// blocked pairs neither send nor see their chat. Every message sent is announced on
// the EventBus (activity.log). An account with an autoReply (the practice partner,
// M6) answers by itself after BOT_DELAY seconds: update(now) sends the waiting replies.
// It listens for EVENT_LOGGED_IN: messages waiting for that person become Delivered.
// Step 18: a post can be shared into a chat (I4: a SharedPostMessage, announced so the
// receiver gets a notification); a message can be taken out and put back (M4 unsend
// with undo) and gets reactions; a chat is a message request for someone (M5) by ONE
// rule, isRequest(), which both lists use.
// Step 21: a reply to a story (S4) is one more kind of message (StoryReplyMessage), sent
// into the chat with the story's owner and announced so the owner gets a notification.
class ChatManager : public RecordSink, public EventListener {
private:
    FileManager& files;
    EventBus& events;
    const UserManager& users;   // not owned: who exists, who blocked whom, who answers by itself
    MessageFactory factory;
    Chat** chats;               // owned: most recent activity first
    int count;
    int capacity;
    PendingReply* pending;      // owned array: bot replies still to be sent
    int pendingCount;
    int pendingCapacity;
    bool changed;
    int version;                // goes up on every change, so screens and ImageStore know
    std::string loadProblem;    // while loading: the first record that fits nowhere

    void touch() {
        changed = true;
        version++;
    }

    void grow() {
        int newCapacity = capacity * 2;
        Chat** bigger = new Chat*[newCapacity];
        for (int i = 0; i < count; i++) bigger[i] = chats[i];
        delete[] chats;
        chats = bigger;
        capacity = newCapacity;
    }

    void addAtEnd(Chat* chat) {
        if (count == capacity) grow();
        chats[count] = chat;
        count++;
    }

    void moveToFront(int index) {
        Chat* chat = chats[index];
        for (int i = index; i > 0; i--) chats[i] = chats[i - 1];
        chats[0] = chat;
    }

    void deleteAll() {
        for (int i = 0; i < count; i++) delete chats[i];
        count = 0;
        pendingCount = 0;
        version++;
    }

    int indexOf(int chatId) const {
        for (int i = 0; i < count; i++)
            if (chats[i]->getId() == chatId) return i;
        return -1;
    }

    int indexOfPair(int a, int b) const {
        for (int i = 0; i < count; i++)
            if (chats[i]->isBetween(a, b)) return i;
        return -1;
    }

    bool messageIdUsed(int messageId) const {
        for (int i = 0; i < count; i++)
            if (chats[i]->findMessage(messageId) != nullptr) return true;
        return false;
    }

    // Both accounts exist, are different, and have not blocked each other.
    void checkPair(int a, int b) const {
        const Account* first = users.findById(a);
        const Account* second = users.findById(b);
        if (first == nullptr || second == nullptr) throw ValidationException("That account no longer exists");
        if (a == b) throw ValidationException("You cannot chat with yourself");
        if (first->isBlockedWith(*second)) throw ValidationException("You cannot message this account");
    }

    void addPending(const PendingReply& reply) {
        if (pendingCount == pendingCapacity) {
            int newCapacity = pendingCapacity * 2;
            PendingReply* bigger = new PendingReply[newCapacity];
            for (int i = 0; i < pendingCount; i++) bigger[i] = pending[i];
            delete[] pending;
            pending = bigger;
            pendingCapacity = newCapacity;
        }
        pending[pendingCount] = reply;
        pendingCount++;
    }

    void removePending(int index) {
        for (int i = index; i < pendingCount - 1; i++) pending[i] = pending[i + 1];
        pendingCount--;
    }

    // May this account send in this chat now? Returns the other person; checked before a
    // message is made, so a refused message uses no Id.
    int requireReceiver(int chatId, int senderId) const {
        int index = indexOf(chatId);
        if (index < 0) throw ValidationException("That chat no longer exists");
        int other = chats[index]->otherOf(senderId);
        if (other == 0) throw ValidationException("You are not in this chat");
        checkPair(senderId, other);
        return other;
    }

    // Puts a new message (already checked with requireReceiver) into its chat, which owns it
    // from here; announces it, and lets a receiver that answers by itself (M6) receive it at
    // once and plan its reply. forBot: the words its autoReply() is given ("" for a photo).
    void send(int chatId, int other, Message* message, const std::string& forBot, double now) {
        int index = indexOf(chatId);
        chats[index]->addMessage(message);
        int senderId = message->getSenderId();
        moveToFront(index);
        touch();
        events.publish(Event(EVENT_MESSAGE_SENT, senderId, other));
        std::string reply = users.findById(other)->autoReply(forBot);
        if (!reply.empty()) {
            message->markDelivered();   // the practice partner is always there
            addPending(PendingReply(chatId, other, reply, now + BOT_DELAY));
        }
    }

    // The chat list or the request list of one account: chats with at least one message, with
    // someone who still exists and with whom there is no block (R4), split by isRequest (M5).
    IdList listFor(int viewerId, bool requests) const {
        IdList result;
        const Account* viewer = users.findById(viewerId);
        if (viewer == nullptr) return result;
        for (int i = 0; i < count; i++) {
            const Chat& chat = *chats[i];
            if (!chat.hasMember(viewerId) || chat.messageCount() == 0) continue;
            const Account* other = users.findById(chat.otherOf(viewerId));
            if (other == nullptr || other->isBlockedWith(*viewer)) continue;
            if (isRequest(chat, viewerId) == requests) result.add(chat.getId());
        }
        return result;
    }

    Chat& requireChat(int chatId) {
        int index = indexOf(chatId);
        if (index < 0) throw ValidationException("That chat no longer exists");
        return *chats[index];
    }

    // After messages.dat: every chat's people exist, no two chats share an Id or a pair.
    void checkLoaded() {
        for (int i = 0; i < count && loadProblem.empty(); i++) {
            const Chat& chat = *chats[i];
            if (users.findById(chat.getFirstId()) == nullptr || users.findById(chat.getSecondId()) == nullptr)
                loadProblem = "chat " + std::to_string(chat.getId()) + " is with an account that does not exist";
            for (int j = i + 1; j < count && loadProblem.empty(); j++) {
                if (chats[j]->getId() == chat.getId())
                    loadProblem = "two chats have Id " + std::to_string(chat.getId());
                else if (chats[j]->isBetween(chat.getFirstId(), chat.getSecondId()))
                    loadProblem = "two chats are between the same people";
            }
        }
    }

public:
    static constexpr double BOT_DELAY = 1.5;   // seconds before the practice partner answers

    ChatManager(FileManager& fileManager, EventBus& eventBus, const UserManager& userManager)
        : files(fileManager), events(eventBus), users(userManager), chats(new Chat*[8]), count(0), capacity(8),
          pending(new PendingReply[4]), pendingCount(0), pendingCapacity(4), changed(false), version(0) {}

    ChatManager(const ChatManager&) = delete;
    ChatManager& operator=(const ChatManager&) = delete;

    ~ChatManager() {
        deleteAll();
        delete[] chats;
        delete[] pending;
    }

    // ----- loading and saving -----

    // Receives the records of messages.dat: each chat, then its messages.
    void accept(Record* record) override {
        Chat* chat = dynamic_cast<Chat*>(record);   // safe check: is this record a Chat?
        if (chat != nullptr) {
            addAtEnd(chat);
            return;
        }
        Message* message = dynamic_cast<Message*>(record);
        if (message == nullptr) {
            delete record;
            throw FileException("messages.dat holds a record that is neither a chat nor a message");
        }
        int index = indexOf(message->getChatId());
        std::string problem = "";
        if (index < 0) problem = "message " + std::to_string(message->getId()) + " is in a chat that does not exist";
        else if (messageIdUsed(message->getId())) problem = "two messages have Id " + std::to_string(message->getId());
        else if (!chats[index]->hasMember(message->getSenderId()))
            problem = "message " + std::to_string(message->getId()) + " is from someone outside its chat";
        if (!problem.empty()) {
            if (loadProblem.empty()) loadProblem = problem;
            delete message;
            return;
        }
        chats[index]->addMessage(message);
    }

    // messages.dat; a chat or message that fits nowhere makes it damaged: it is kept aside
    // and the program starts without the chats.
    void load() {
        deleteAll();
        loadProblem = "";
        files.loadRecords("messages.dat", factory, *this);
        checkLoaded();
        if (!loadProblem.empty()) {
            std::string problem = loadProblem;
            loadProblem = "";
            deleteAll();
            std::string kept = files.keepDamagedCopy("messages.dat");
            throw FileException("messages.dat is damaged (" + problem + "). It was kept as " + kept
                                + " and the program starts without the chats.");
        }
        for (int i = 0; i < count; i++) {
            Chat::raiseNextIdAbove(chats[i]->getId());
            for (int m = 0; m < chats[i]->messageCount(); m++) Message::raiseNextIdAbove(chats[i]->messageAt(m).getId());
        }
        changed = false;
    }

    // Each chat that has messages, followed by its messages (an empty chat is not kept).
    void save() {
        int total = 0;
        for (int i = 0; i < count; i++)
            if (chats[i]->messageCount() > 0) total += 1 + chats[i]->messageCount();
        Record** records = new Record*[total > 0 ? total : 1];
        int next = 0;
        for (int i = 0; i < count; i++) {
            if (chats[i]->messageCount() == 0) continue;
            records[next++] = chats[i];
            for (int m = 0; m < chats[i]->messageCount(); m++)
                records[next++] = chats[i]->findMessage(chats[i]->messageAt(m).getId());
        }
        try {
            files.saveRecords("messages.dat", records, total);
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

    // ----- chats -----

    // The chat between two people, made if there is none yet (M1); returns its Id.
    int openChat(int me, int other) {
        checkPair(me, other);
        int index = indexOfPair(me, other);
        if (index >= 0) return chats[index]->getId();
        Chat* chat = new Chat(me, other);
        addAtEnd(chat);
        moveToFront(count - 1);
        version++;   // nothing to save until the first message
        return chat->getId();
    }

    const Chat* findChat(int chatId) const {
        int index = indexOf(chatId);
        return index < 0 ? nullptr : chats[index];
    }

    int size() const { return count; }

    const Chat& at(int index) const {
        if (index < 0 || index >= count) throw ValidationException("chat index out of range");
        return *chats[index];
    }

    // M5: THE rule for message requests, written once: a chat is a request for this viewer
    // when the viewer does not follow the other person and has not written in it yet.
    // Replying (or following them) moves it to the chat list.
    bool isRequest(const Chat& chat, int viewerId) const {
        const Account* viewer = users.findById(viewerId);
        if (viewer == nullptr || !chat.hasMember(viewerId)) return false;
        return !viewer->isFollowing(chat.otherOf(viewerId)) && !chat.hasMessageFrom(viewerId);
    }

    // The chat list of one account (M1), most recent first, without its message requests.
    IdList chatsFor(int viewerId) const { return listFor(viewerId, false); }

    // M5: the separate list of message requests, most recent first.
    IdList requestsFor(int viewerId) const { return listFor(viewerId, true); }

    // May this viewer see this chat now (a member, the other one exists, no block)?
    bool canOpen(int chatId, int viewerId) const {
        const Chat* chat = findChat(chatId);
        if (chat == nullptr || !chat->hasMember(viewerId)) return false;
        const Account* viewer = users.findById(viewerId);
        const Account* other = users.findById(chat->otherOf(viewerId));
        return viewer != nullptr && other != nullptr && !other->isBlockedWith(*viewer);
    }

    // ----- sending (M2) -----

    void sendText(int chatId, int senderId, const std::string& text, double now) {
        int other = requireReceiver(chatId, senderId);
        send(chatId, other, new TextMessage(chatId, senderId, text), text, now);
    }

    // imageName: a picture already saved in resources/images/posts.
    void sendPhoto(int chatId, int senderId, const std::string& imageName, double now) {
        int other = requireReceiver(chatId, senderId);
        send(chatId, other, new PhotoMessage(chatId, senderId, imageName), "", now);
    }

    // ----- sharing a post (I4) -----

    // May this account share this post? Only a post it may see itself (the feeds' rule).
    bool canShare(int senderId, const Post& post) const {
        return Feed::canSee(post, users.findById(post.getAuthorId()), users.findById(senderId), Time::now());
    }

    // Sends the post into the chat as a SharedPostMessage (its Id only). Both people must be
    // allowed to see the post. Announced as a message and as a share (the receiver's notification).
    void sharePost(int chatId, int senderId, const Post& post, double now) {
        int other = requireReceiver(chatId, senderId);
        if (!canShare(senderId, post)) throw ValidationException("This post cannot be shared");
        if (!canShare(other, post)) throw ValidationException("They cannot see this post");
        send(chatId, other, new SharedPostMessage(chatId, senderId, post.getId()), "", now);
        events.publish(Event(EVENT_POST_SHARED, senderId, other, post.getId()));
    }

    // ----- story replies (S4) -----

    // A reply to someone's story, sent into the chat with its owner (made if new). Only to a
    // story whose owner lets the sender see it (canViewContent: private accounts A5, blocks R4),
    // never to your own. Announced as a message and as a story reply (the owner's notification).
    void replyToStory(int senderId, const Story& story, const std::string& text, double now) {
        const Account* owner = users.findById(story.getOwnerId());
        const Account* sender = users.findById(senderId);
        if (owner == nullptr || sender == nullptr) throw ValidationException("That account no longer exists");
        if (owner == sender) throw ValidationException("You cannot reply to your own story");
        if (!owner->canViewContent(sender)) throw ValidationException("This story is not available");
        int chatId = openChat(senderId, owner->getId());   // refuses blocked pairs
        send(chatId, owner->getId(), new StoryReplyMessage(chatId, senderId, story.getId(), text), text, now);
        events.publish(Event(EVENT_STORY_REPLIED, senderId, owner->getId()));
    }

    // ----- unsend and react (M4) -----

    // Takes the sender's own message out WITHOUT deleting it (the caller owns it now), so it
    // can be put back with restoreMessage (undo) or deleted with discardMessage.
    Message* detachMessage(int chatId, int messageId, int byId) {
        Chat& chat = requireChat(chatId);
        const Message* message = chat.findMessage(messageId);
        if (message == nullptr) throw ValidationException("That message no longer exists");
        if (message->getSenderId() != byId) throw ValidationException("You can only unsend your own messages");
        Message* taken = chat.takeMessage(messageId);
        touch();
        return taken;
    }

    // Undo of an unsend: the message goes back into its chat; false (and deleted) if the chat is gone.
    bool restoreMessage(Message* message) {
        if (message == nullptr) return false;
        int index = indexOf(message->getChatId());
        if (index < 0) {
            delete message;
            return false;
        }
        chats[index]->putBack(message);
        touch();
        return true;
    }

    // The unsend is final: the message is deleted and announced (activity.log).
    void discardMessage(Message* message, int byId) {
        if (message == nullptr) return;
        const Chat* chat = findChat(message->getChatId());
        events.publish(Event(EVENT_MESSAGE_UNSENT, byId, chat == nullptr ? 0 : chat->otherOf(byId)));
        delete message;
    }

    // A heart on a message from someone in the chat; a second one takes it away. True if it is there now.
    bool toggleReaction(int chatId, int messageId, int byId) {
        Chat& chat = requireChat(chatId);
        if (!chat.hasMember(byId)) throw ValidationException("You are not in this chat");
        checkPair(byId, chat.otherOf(byId));
        Message* message = chat.findMessage(messageId);
        if (message == nullptr) throw ValidationException("That message no longer exists");
        bool now = message->toggleReaction(byId);
        touch();
        if (now) events.publish(Event(EVENT_MESSAGE_REACTED, byId, message->getSenderId()));
        return now;
    }

    // The practice partner's replies whose time has come (M6). Called every frame with the clock.
    void update(double now) {
        int i = 0;
        while (i < pendingCount) {
            if (!pending[i].isDue(now)) {
                i++;
                continue;
            }
            PendingReply reply = pending[i];
            removePending(i);
            int index = indexOf(reply.getChatId());
            if (index < 0) continue;   // the chat went (an account was deleted)
            try {
                int other = requireReceiver(reply.getChatId(), reply.getBotId());
                if (chats[index]->markSeenBy(reply.getBotId())) touch();   // it read the messages, then answers
                send(reply.getChatId(), other, new TextMessage(reply.getChatId(), reply.getBotId(), reply.getText()),
                     reply.getText(), now);
            } catch (const ValidationException&) {
                // blocked meanwhile (or someone left): the reply is not sent
            }
        }
    }

    bool hasPendingReplies() const { return pendingCount > 0; }

    // ----- delivery (M3) -----

    // The viewer has the chat open: the other person's messages become Seen.
    void markSeen(int chatId, int viewerId) {
        int index = indexOf(chatId);
        if (index >= 0 && chats[index]->hasMember(viewerId) && chats[index]->markSeenBy(viewerId)) touch();
    }

    // The account is here (it logged in or looked at its chats): messages to it become Delivered.
    void deliverTo(int accountId) {
        bool any = false;
        for (int i = 0; i < count; i++)
            if (chats[i]->hasMember(accountId) && chats[i]->markDeliveredTo(accountId)) any = true;
        if (any) touch();
    }

    void onEvent(const Event& event) override {
        if (event.getKind() == EVENT_LOGGED_IN) deliverTo(event.getActorId());
    }

    // ----- pictures and deleted accounts -----

    bool usesPicture(const std::string& fileName) const {
        for (int i = 0; i < count; i++)
            if (chats[i]->usesPicture(fileName)) return true;
        return false;
    }

    // A6: every chat the account was in goes, with its messages (and waiting replies).
    void removeAllOf(int accountId) {
        bool any = false;
        int i = 0;
        while (i < count) {
            if (!chats[i]->hasMember(accountId)) {
                i++;
                continue;
            }
            int chatId = chats[i]->getId();
            delete chats[i];
            for (int j = i; j < count - 1; j++) chats[j] = chats[j + 1];
            count--;
            for (int p = pendingCount - 1; p >= 0; p--)
                if (pending[p].getChatId() == chatId) removePending(p);
            any = true;
        }
        if (any) touch();
    }
};

#endif
