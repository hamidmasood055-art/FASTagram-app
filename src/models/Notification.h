#ifndef NOTIFICATION_H
#define NOTIFICATION_H

#include <istream>
#include <ostream>
#include <string>
#include "raylib.h"
#include "core/BinaryIO.h"
#include "core/ContentOpener.h"
#include "core/DrawContext.h"
#include "core/Icons.h"
#include "core/Record.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "core/ValidationException.h"

// Base of the notification family (N1): something that happened to the recipient,
// done by the actor, maybe about a post or a comment. The list holds Notification*
// and never asks which kind it is: each kind answers with its own icon, its own
// words and its own click action (open the post, the profile, the requests).
// The read flag changes only through markRead() (N2); NotificationManager does that.
class Notification : public Record {
private:
    static inline int nextId = 1;   // next free notification Id (saved in config.txt)

    int id;
    int recipientId;   // whose list it is in
    int actorId;       // who did it
    int postId;        // 0 when it is not about a post
    int commentId;     // 0 when it is not about a comment
    Time created;
    bool seen;         // read by the recipient (N2)

protected:
    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

    // An empty notification for the factory; read() fills it and re-checks it.
    Notification() : id(0), recipientId(0), actorId(0), postId(0), commentId(0), seen(false) {}

    // A new, unread notification: checked, then given the next Id.
    Notification(int recipient, int actor, int post, int comment)
        : id(0), recipientId(recipient), actorId(actor), postId(post), commentId(comment), created(Time::now()), seen(false) {
        require(recipient >= 1 && actor >= 1 && recipient != actor, "a notification needs two different accounts");
        require(post >= 0 && comment >= 0, "a notification has a bad post or comment");
        id = nextId;
        nextId++;
    }

public:
    static const int HEIGHT = 64;   // one row of the list

    Notification(const Notification&) = delete;
    Notification& operator=(const Notification&) = delete;
    virtual ~Notification() {}

    // ----- Id counter (D1) -----
    static int peekNextId() { return nextId; }
    static void setNextId(int value) { nextId = value < 1 ? 1 : value; }
    static void raiseNextIdAbove(int usedId) { if (usedId >= nextId) nextId = usedId + 1; }

    // ----- getters -----
    int getId() const override { return id; }
    int getRecipientId() const { return recipientId; }
    int getActorId() const { return actorId; }
    int getPostId() const { return postId; }
    int getCommentId() const { return commentId; }
    const Time& getCreated() const { return created; }
    bool isRead() const { return seen; }

    // Only NotificationManager calls this, so its unread count and the list agree (N2).
    void markRead() { seen = true; }

    // Is it the same thing again (liked, unliked, liked)? Then the list keeps one.
    bool sameAs(const Notification& other) const {
        return typeTag() == other.typeTag() && recipientId == other.recipientId && actorId == other.actorId
            && postId == other.postId && commentId == other.commentId;
    }

    // ----- what each kind answers -----
    virtual Icon icon() const = 0;
    virtual std::string message() const = 0;                  // the words after the actor's name
    virtual void open(ContentOpener& opener) const = 0;       // what a click opens

    // One row: the actor's avatar, "name message", the time, the kind's icon.
    // Unread rows are tinted and marked with a dot.
    void draw(const DrawContext& context) const {
        const Theme& theme = Theme::get();
        Rectangle area = context.getArea();
        if (!seen) DrawRectangleRec(area, Fade(theme.getAccent(), 0.08f));
        context.drawAvatar(actorId, Vector2{ area.x + 36.0f, area.y + HEIGHT / 2.0f }, 20.0f);
        std::string text = context.nameOf(actorId) + " " + message();
        int maxWidth = (int)area.width - 70 - 56;
        int size = Theme::FONT_SMALL;
        while (text.length() > 4 && MeasureText(text.c_str(), size) > maxWidth) text = text.substr(0, text.length() - 4) + "...";
        DrawText(text.c_str(), (int)area.x + 68, (int)area.y + 14, size, theme.getText());
        DrawText(created.label(context.getNow()).c_str(), (int)area.x + 68, (int)area.y + 38, Theme::FONT_SMALL - 2,
                 theme.getMutedText());
        Icons::draw(icon(), Vector2{ area.x + area.width - 34.0f, area.y + HEIGHT / 2.0f }, 20.0f,
                    seen ? theme.getMutedText() : theme.getAccent());
        if (!seen) DrawCircleV(Vector2{ area.x + 8.0f, area.y + HEIGHT / 2.0f }, 4.0f, theme.getAccent());
        DrawLineEx(Vector2{ area.x + 68.0f, area.y + HEIGHT - 1.0f }, Vector2{ area.x + area.width, area.y + HEIGHT - 1.0f },
                   1.0f, theme.getBorder());
    }

    // ----- binary record (D1): the derived write()/read() call these first -----
    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, id);
        BinaryIO::writeInt(out, recipientId);
        BinaryIO::writeInt(out, actorId);
        BinaryIO::writeInt(out, postId);
        BinaryIO::writeInt(out, commentId);
        BinaryIO::writeLong(out, created.getSeconds());
        BinaryIO::writeBool(out, seen);
    }

    void read(std::istream& in) override {
        id = BinaryIO::readInt(in);
        require(id >= 1, "notification Id must be 1 or more");
        recipientId = BinaryIO::readInt(in);
        actorId = BinaryIO::readInt(in);
        require(recipientId >= 1 && actorId >= 1 && recipientId != actorId, "a notification needs two different accounts");
        postId = BinaryIO::readInt(in);
        commentId = BinaryIO::readInt(in);
        require(postId >= 0 && commentId >= 0, "a notification has a bad post or comment");
        created = Time(BinaryIO::readLong(in));
        seen = BinaryIO::readBool(in);
    }
};

#endif
