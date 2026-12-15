#ifndef MESSAGE_H
#define MESSAGE_H

#include <istream>
#include <ostream>
#include <string>
#include "raylib.h"
#include "core/BinaryIO.h"
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/Icons.h"
#include "core/Record.h"
#include "core/TextToken.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/DeliveredState.h"
#include "models/DeliveryState.h"
#include "models/SeenState.h"
#include "models/SentState.h"

// Base of the message family (M2). A chat holds Message* and never asks which kind
// it holds: draw() is written once here (the bubble, on the right for the viewer's
// own messages and on the left for the other person's, then the delivery ticks) and
// asks each kind for its content through the virtual calls below (template method).
// Composition: a message owns its DeliveryState (M3) and swaps it as it moves on.
// M4: people in the chat may react with a heart (one per person, the Ids are kept);
// the reactions are saved since file version 3.
// In messages.dat every message is one record after its chat; chatId joins them.
class Message : public Record {
private:
    static inline int nextId = 1;   // next free message Id (saved in config.txt)

    int id;
    int chatId;
    int senderId;
    Time sent;
    DeliveryState* state;   // owned: deleted in the destructor and when it is replaced
    IdList reactions;       // M4: who reacted with a heart

    static const int PAD = 10;      // space inside the bubble
    static const int MARGIN = 12;   // space between a bubble and the side of the screen
    static const int GAP = 8;       // space under each bubble
    static const int REACTION_ROW = 20;   // under a bubble that has reactions

    // A state from its saved step (a value chooses the class, like a factory).
    static DeliveryState* stateFor(int step) {
        switch (step) {
            case SentState::STEP:      return new SentState();
            case DeliveredState::STEP: return new DeliveredState();
            case SeenState::STEP:      return new SeenState();
            default:                   throw ValidationException("message has a bad delivery state");
        }
    }

    // Moves the state on until it has reached `wanted`; true if it moved.
    bool advanceTo(int wanted) {
        bool moved = false;
        while (state->step() < wanted) {
            DeliveryState* after = state->next();
            if (after == nullptr) break;
            delete state;
            state = after;
            moved = true;
        }
        return moved;
    }

    float innerWidth(float rowWidth) const {
        float widest = rowWidth * 0.72f - 2 * PAD;
        return contentWidth(widest);
    }

protected:
    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

    // An empty message for the factory; read() fills it.
    Message() : id(0), chatId(0), senderId(0), state(new SentState()) {}

    // A new message: checked here; each kind checks its content, then calls takeId(),
    // so a refused message uses no Id.
    Message(int chat, int sender) : id(0), chatId(chat), senderId(sender), sent(Time::now()), state(new SentState()) {
        if (chat < 1 || sender < 1) {
            delete state;   // the destructor does not run when a constructor throws
            throw ValidationException("a message needs a chat and a sender");
        }
    }

    void takeId() {
        id = nextId;
        nextId++;
    }

    // ----- what each kind answers -----
    // The width its content needs, at most `widest`, and its height at that width.
    virtual float contentWidth(float widest) const = 0;
    virtual float contentHeight(float width) const = 0;
    // Draws the content inside the bubble; mine = the viewer sent it (white text on the accent colour).
    virtual void drawContent(const DrawContext& context, Rectangle inner, bool mine) const = 0;

public:
    static const int MAX_TEXT = 500;

    Message(const Message&) = delete;
    Message& operator=(const Message&) = delete;
    virtual ~Message() { delete state; }

    // ----- Id counter (D1) -----
    static int peekNextId() { return nextId; }
    static void setNextId(int value) { nextId = value < 1 ? 1 : value; }
    static void raiseNextIdAbove(int usedId) { if (usedId >= nextId) nextId = usedId + 1; }

    int getId() const override { return id; }
    int getChatId() const { return chatId; }
    int getSenderId() const { return senderId; }
    const Time& getSent() const { return sent; }

    // ----- delivery (M3): only ever forward -----
    const DeliveryState& getState() const { return *state; }
    bool markDelivered() { return advanceTo(DeliveredState::STEP); }
    bool markSeen() { return advanceTo(SeenState::STEP); }
    bool isSeen() const { return state->step() >= SeenState::STEP; }

    // ----- what the chat list and the store ask -----
    // One short line for the chat list (M1): the text, or "Photo".
    virtual std::string summary() const = 0;
    // The picture file this message shows ("" for none); ImageStore loads it.
    virtual std::string imageName() const { return ""; }
    // I4: the post a shared-post message points to (0 for every other kind).
    virtual int sharedPostId() const { return 0; }

    // ----- reactions (M4): one heart per person -----
    // Adds this person's heart, or takes it away; true if it is there now.
    bool toggleReaction(int accountId) {
        require(accountId >= 1, "Nobody to react");
        if (reactions.remove(accountId)) return false;
        reactions.add(accountId);
        return true;
    }
    bool hasReactionFrom(int accountId) const { return reactions.contains(accountId); }
    int reactionCount() const { return reactions.size(); }
    // A6: a deleted account's heart goes.
    void forgetReaction(int accountId) { reactions.remove(accountId); }
    // The #tag or @name under a point when drawn in `row` (P6); plain text when none.
    virtual TextToken linkAt(Rectangle row, int viewerId, Vector2 point) const {
        (void)row;
        (void)viewerId;
        (void)point;
        return TextToken();
    }

    // ----- drawing -----
    // Where the bubble sits in a row of this width, for this viewer.
    Rectangle bubbleArea(Rectangle row, int viewerId) const {
        float inner = innerWidth(row.width);
        float width = inner + 2 * PAD;
        float height = contentHeight(inner) + 2 * PAD;
        float x = senderId == viewerId ? row.x + row.width - MARGIN - width : row.x + MARGIN;
        return Rectangle{ x, row.y, width, height };
    }

    Rectangle innerArea(Rectangle row, int viewerId) const {
        Rectangle bubble = bubbleArea(row, viewerId);
        return Rectangle{ bubble.x + PAD, bubble.y + PAD, bubble.width - 2 * PAD, bubble.height - 2 * PAD };
    }

    float height(float width) const {
        return contentHeight(innerWidth(width)) + 2 * PAD + GAP + (reactions.isEmpty() ? 0.0f : (float)REACTION_ROW);
    }

    // The one draw call of the family: bubble, content, and (for the viewer's own) the ticks.
    void draw(const DrawContext& context) const {
        const Theme& theme = Theme::get();
        Rectangle row = context.getArea();
        bool mine = senderId == context.getViewerId();
        Rectangle bubble = bubbleArea(row, context.getViewerId());
        if (mine) {
            DrawRectangleRounded(bubble, 0.3f, 8, theme.getAccent());
        } else {
            DrawRectangleRounded(bubble, 0.3f, 8, theme.getSurface());
            DrawRectangleRoundedLinesEx(bubble, 0.3f, 8, 1.0f, theme.getBorder());
        }
        drawContent(context, innerArea(row, context.getViewerId()), mine);
        if (mine) state->drawTicks(Vector2{ bubble.x - 9.0f, bubble.y + bubble.height - 9.0f });
        if (!reactions.isEmpty()) {   // M4: a small heart and the count, under the bubble
            std::string number = std::to_string(reactions.size());
            float width = 30.0f + (float)MeasureText(number.c_str(), Theme::FONT_SMALL - 2);
            float x = mine ? bubble.x + bubble.width - width : bubble.x;
            Rectangle pill = { x, bubble.y + bubble.height + 2.0f, width, 18.0f };
            DrawRectangleRounded(pill, 1.0f, 8, theme.getSurface());
            DrawRectangleRoundedLinesEx(pill, 1.0f, 8, 1.0f, theme.getBorder());
            Icons::draw(ICON_HEART, Vector2{ pill.x + 12.0f, pill.y + 9.0f }, 12.0f, theme.getDanger(), true);
            DrawText(number.c_str(), (int)pill.x + 22, (int)pill.y + 3, Theme::FONT_SMALL - 2, theme.getText());
        }
    }

    // ----- binary record (D1): derived write()/read() call these first -----
    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, id);
        BinaryIO::writeInt(out, chatId);
        BinaryIO::writeInt(out, senderId);
        BinaryIO::writeLong(out, sent.getSeconds());
        BinaryIO::writeByte(out, (unsigned char)state->step());
        reactions.write(out);   // since file version 3
    }

    void read(std::istream& in) override {
        id = BinaryIO::readInt(in);
        require(id >= 1, "message Id must be 1 or more");
        chatId = BinaryIO::readInt(in);
        require(chatId >= 1, "message has no chat");
        senderId = BinaryIO::readInt(in);
        require(senderId >= 1, "message has no sender");
        sent = Time(BinaryIO::readLong(in));
        DeliveryState* loaded = stateFor(BinaryIO::readByte(in));
        delete state;
        state = loaded;
        reactions.clear();
        if (BinaryIO::fileVersion() >= 3) reactions.read(in);   // older files have no reactions
    }
};

#endif
