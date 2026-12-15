#ifndef CHAT_H
#define CHAT_H

#include <istream>
#include <ostream>
#include <string>
#include "raylib.h"
#include "core/BinaryIO.h"
#include "core/DrawContext.h"
#include "core/Record.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/Message.h"

// A conversation between two accounts (M1). Composition: the chat OWNS its
// messages (oldest first) and deletes them with itself. It works out its own
// summary line and unread count, and draws its own row of the chat list, so the
// screen does not put the row together. In messages.dat a chat is written
// before its messages.
class Chat : public Record {
    friend class MessageFactory;

private:
    static inline int nextId = 1;   // next free chat Id (saved in config.txt)

    int id;
    int firstId;    // the two people in the chat
    int secondId;
    Message** messages;   // owned, oldest first
    int count;
    int capacity;

    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

    void grow() {
        int newCapacity = capacity * 2;
        Message** bigger = new Message*[newCapacity];
        for (int i = 0; i < count; i++) bigger[i] = messages[i];
        delete[] messages;
        messages = bigger;
        capacity = newCapacity;
    }

    // A long line is cut to fit `width`, with "..." at the end.
    static std::string fitted(const std::string& text, int width, int fontSize) {
        if (MeasureText(text.c_str(), fontSize) <= width) return text;
        std::string cut = text;
        while (!cut.empty() && MeasureText((cut + "...").c_str(), fontSize) > width) cut.erase(cut.length() - 1);
        return cut + "...";
    }

    Chat() : id(0), firstId(0), secondId(0), messages(new Message*[4]), count(0), capacity(4) {}

public:
    static const unsigned char TAG = 9;
    static const int ROW = 72;   // height of the chat-list row

    Chat(int personA, int personB) : id(0), firstId(personA), secondId(personB), messages(nullptr), count(0), capacity(4) {
        require(personA >= 1 && personB >= 1, "a chat needs two people");
        require(personA != personB, "You cannot chat with yourself");
        messages = new Message*[4];
        id = nextId;
        nextId++;
    }

    Chat(const Chat&) = delete;
    Chat& operator=(const Chat&) = delete;

    ~Chat() {
        for (int i = 0; i < count; i++) delete messages[i];
        delete[] messages;
    }

    // ----- Id counter (D1) -----
    static int peekNextId() { return nextId; }
    static void setNextId(int value) { nextId = value < 1 ? 1 : value; }
    static void raiseNextIdAbove(int usedId) { if (usedId >= nextId) nextId = usedId + 1; }

    int getId() const override { return id; }
    int getFirstId() const { return firstId; }
    int getSecondId() const { return secondId; }
    bool hasMember(int accountId) const { return accountId == firstId || accountId == secondId; }
    bool isBetween(int a, int b) const { return hasMember(a) && hasMember(b) && a != b; }
    // The person this one is talking to (0 if they are not in the chat).
    int otherOf(int accountId) const {
        if (accountId == firstId) return secondId;
        return accountId == secondId ? firstId : 0;
    }

    // ----- messages (composition: this chat owns them) -----

    // Takes ownership. A message for another chat, or from someone not in it, is deleted and refused.
    void addMessage(Message* message) {
        if (message == nullptr || message->getChatId() != id || !hasMember(message->getSenderId())) {
            delete message;
            throw ValidationException("That message belongs to another chat");
        }
        if (count == capacity) grow();
        messages[count] = message;
        count++;
    }

    int messageCount() const { return count; }

    const Message& messageAt(int index) const {
        require(index >= 0 && index < count, "message index out of range");
        return *messages[index];
    }

    const Message* findMessage(int messageId) const {
        for (int i = 0; i < count; i++)
            if (messages[i]->getId() == messageId) return messages[i];
        return nullptr;
    }

    Message* findMessage(int messageId) {
        for (int i = 0; i < count; i++)
            if (messages[i]->getId() == messageId) return messages[i];
        return nullptr;
    }

    // M4: takes a message out WITHOUT deleting it; the caller owns it now (nullptr if not here).
    Message* takeMessage(int messageId) {
        for (int i = 0; i < count; i++) {
            if (messages[i]->getId() != messageId) continue;
            Message* taken = messages[i];
            for (int j = i; j < count - 1; j++) messages[j] = messages[j + 1];
            count--;
            return taken;
        }
        return nullptr;
    }

    // M4 undo: puts a taken message back in its place (messages stay in Id order, oldest first).
    void putBack(Message* message) {
        if (message == nullptr || message->getChatId() != id || findMessage(message->getId()) != nullptr) {
            delete message;
            throw ValidationException("That message cannot come back");
        }
        if (count == capacity) grow();
        int at = count;
        while (at > 0 && messages[at - 1]->getId() > message->getId()) {
            messages[at] = messages[at - 1];
            at--;
        }
        messages[at] = message;
        count++;
    }

    // M5: has this person written anything here?
    bool hasMessageFrom(int accountId) const {
        for (int i = 0; i < count; i++)
            if (messages[i]->getSenderId() == accountId) return true;
        return false;
    }

    bool usesPicture(const std::string& fileName) const {
        for (int i = 0; i < count; i++)
            if (messages[i]->imageName() == fileName) return true;
        return false;
    }

    // ----- what the chat works out itself (M1, M3) -----

    // Messages from the other person this viewer has not seen yet.
    int unreadFor(int viewerId) const {
        int total = 0;
        for (int i = 0; i < count; i++)
            if (messages[i]->getSenderId() != viewerId && !messages[i]->isSeen()) total++;
        return total;
    }

    // The newest message as one line: "You: hi" for your own, "hi" for theirs ("" when empty).
    std::string summaryLine(int viewerId) const {
        if (count == 0) return "";
        const Message& last = *messages[count - 1];
        return (last.getSenderId() == viewerId ? "You: " : "") + last.summary();
    }

    // When the newest message was sent (the creation of an empty chat counts as nothing).
    Time lastActivity() const { return count == 0 ? Time(0) : messages[count - 1]->getSent(); }

    // The viewer opened the chat: the other person's messages become Seen. True if any changed.
    bool markSeenBy(int viewerId) {
        bool changed = false;
        for (int i = 0; i < count; i++)
            if (messages[i]->getSenderId() != viewerId && messages[i]->markSeen()) changed = true;
        return changed;
    }

    // The messages reached the viewer (they logged in or looked at their chats). True if any changed.
    bool markDeliveredTo(int viewerId) {
        bool changed = false;
        for (int i = 0; i < count; i++)
            if (messages[i]->getSenderId() != viewerId && messages[i]->markDelivered()) changed = true;
        return changed;
    }

    // ----- drawing: the chat-list row, from this chat's own data -----
    // The other person's avatar and name, the summary line, the time, and the unread count.
    void draw(const DrawContext& context) const {
        const Theme& theme = Theme::get();
        Rectangle row = context.getArea();
        int viewer = context.getViewerId();
        int other = otherOf(viewer);
        int unread = unreadFor(viewer);
        context.drawAvatar(other, Vector2{ row.x + 38.0f, row.y + ROW / 2.0f }, 24.0f);

        std::string when = count > 0 ? lastActivity().label(context.getNow()) : std::string("");
        int whenWidth = MeasureText(when.c_str(), Theme::FONT_SMALL - 2);
        DrawText(when.c_str(), (int)(row.x + row.width - 16 - whenWidth), (int)row.y + 16, Theme::FONT_SMALL - 2,
                 theme.getMutedText());

        int textX = (int)row.x + 74;
        int textWidth = (int)(row.x + row.width) - textX - 56;
        DrawText(fitted(context.nameOf(other), textWidth, Theme::FONT_NORMAL).c_str(), textX, (int)row.y + 14,
                 Theme::FONT_NORMAL, theme.getText());
        DrawText(fitted(summaryLine(viewer), textWidth, Theme::FONT_SMALL).c_str(), textX, (int)row.y + 42,
                 Theme::FONT_SMALL, unread > 0 ? theme.getText() : theme.getMutedText());
        if (unread > 0) {
            std::string number = std::to_string(unread);
            Vector2 middle = { row.x + row.width - 28.0f, row.y + 48.0f };
            DrawCircleV(middle, 11.0f, theme.getAccent());
            DrawText(number.c_str(), (int)(middle.x - MeasureText(number.c_str(), 12) / 2.0f), (int)middle.y - 6, 12, WHITE);
        }
        DrawLineEx(Vector2{ row.x + 74.0f, row.y + ROW - 1.0f }, Vector2{ row.x + row.width, row.y + ROW - 1.0f }, 1.0f,
                   theme.getBorder());
    }

    // ----- binary record (D1): only the chat; each message is its own record after it -----
    unsigned char typeTag() const override { return TAG; }

    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, id);
        BinaryIO::writeInt(out, firstId);
        BinaryIO::writeInt(out, secondId);
    }

    void read(std::istream& in) override {
        id = BinaryIO::readInt(in);
        require(id >= 1, "chat Id must be 1 or more");
        firstId = BinaryIO::readInt(in);
        secondId = BinaryIO::readInt(in);
        require(firstId >= 1 && secondId >= 1 && firstId != secondId, "chat has bad people");
    }
};

#endif
