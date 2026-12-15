#ifndef COMMENT_H
#define COMMENT_H

#include <istream>
#include <ostream>
#include <string>
#include "raylib.h"
#include "core/BinaryIO.h"
#include "core/DrawContext.h"
#include "core/Record.h"
#include "core/TextLayout.h"
#include "core/TextToken.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/Likeable.h"

// A comment under a post, or a reply to a comment (I2), which people can like (I3).
// Composition: a top-level comment OWNS its replies and deletes them with itself,
// and a Post owns its top-level comments. Replies go one level deep, like Instagram:
// a reply cannot have replies of its own.
// In comments.dat every comment is one record; postId and parentId put them back together.
class Comment : public Record, public Likeable {
    friend class CommentFactory;

private:
    static inline int nextId = 1;   // next free comment Id (saved in config.txt)

    int id;
    int postId;
    int parentId;        // 0 = a top-level comment; otherwise the comment this replies to
    int authorId;
    std::string text;
    TextLayout parsedText;   // laid out like captions: links, styles (B8)
    Time created;
    Comment** replies;   // owned: deleted in the destructor
    int replyTotal;
    int replyCapacity;

    static const int AVATAR = 14;     // radius of the initial circle
    static const int TEXT_LEFT = 44;  // where the name and text start

    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

    void grow() {
        int newCapacity = replyCapacity * 2;
        Comment** bigger = new Comment*[newCapacity];
        for (int i = 0; i < replyTotal; i++) bigger[i] = replies[i];
        delete[] replies;
        replies = bigger;
        replyCapacity = newCapacity;
    }

    // An empty comment for the factory; read() fills it and re-checks every rule.
    Comment()
        : id(0), postId(0), parentId(0), authorId(0), replies(new Comment*[2]), replyTotal(0), replyCapacity(2) {}

public:
    static const unsigned char TAG = 1;
    static const int MAX_TEXT = 200;

    // A new comment: checked, then given the next Id.
    Comment(int post, int parent, int author, const std::string& words)
        : id(0), postId(post), parentId(parent), authorId(author), created(Time::now()),
          replies(new Comment*[2]), replyTotal(0), replyCapacity(2) {
        try {
            require(post >= 1, "a comment needs a post");
            require(parent >= 0, "a comment has a bad parent");
            require(author >= 1, "a comment needs an author");
            setText(words);
        } catch (...) {
            delete[] replies;   // the destructor does not run when a constructor throws
            throw;
        }
        id = nextId;
        nextId++;
    }

    Comment(const Comment&) = delete;
    Comment& operator=(const Comment&) = delete;

    ~Comment() {
        for (int i = 0; i < replyTotal; i++) delete replies[i];
        delete[] replies;
    }

    // ----- Id counter (D1) -----
    static int peekNextId() { return nextId; }
    static void setNextId(int value) { nextId = value < 1 ? 1 : value; }
    static void raiseNextIdAbove(int usedId) { if (usedId >= nextId) nextId = usedId + 1; }

    // ----- getters -----
    int getId() const override { return id; }
    int getPostId() const { return postId; }
    int getParentId() const { return parentId; }
    int getAuthorId() const { return authorId; }
    const std::string& getText() const { return text; }
    const TextParser& getParsedText() const { return parsedText.getParser(); }
    const Time& getCreated() const { return created; }
    bool isReply() const { return parentId != 0; }

    // 1 to 200 characters, not only spaces.
    void setText(const std::string& words) {
        require(words.find_first_not_of(" \n") != std::string::npos, "Write something first");
        require((int)words.length() <= MAX_TEXT, "A comment must be at most 200 characters");
        text = words;
        parsedText.parse(words);
    }

    // ----- replies (composition: this comment owns them) -----

    // Takes ownership. A refused reply is deleted, then the reason is thrown.
    void addReply(Comment* reply) {
        if (isReply() || reply == nullptr || reply->parentId != id || reply->postId != postId || reply->replyTotal > 0) {
            delete reply;
            throw ValidationException(isReply() ? "A reply cannot have replies" : "That reply belongs somewhere else");
        }
        if (replyTotal == replyCapacity) grow();
        replies[replyTotal] = reply;
        replyTotal++;
    }

    int replyCount() const { return replyTotal; }

    const Comment& replyAt(int index) const {
        require(index >= 0 && index < replyTotal, "reply index out of range");
        return *replies[index];
    }

    Comment* findReply(int replyId) {
        for (int i = 0; i < replyTotal; i++)
            if (replies[i]->id == replyId) return replies[i];
        return nullptr;
    }

    const Comment* findReply(int replyId) const {
        for (int i = 0; i < replyTotal; i++)
            if (replies[i]->id == replyId) return replies[i];
        return nullptr;
    }

    // Deletes one reply; false if it is not one of ours.
    bool deleteReply(int replyId) {
        for (int i = 0; i < replyTotal; i++) {
            if (replies[i]->id == replyId) {
                delete replies[i];
                for (int j = i; j < replyTotal - 1; j++) replies[j] = replies[j + 1];
                replyTotal--;
                return true;
            }
        }
        return false;
    }

    // Removes every like by this user here and in the replies (account deleted, A6).
    void removeAllLikesBy(int userId) {
        removeLikesBy(userId);
        for (int i = 0; i < replyTotal; i++) replies[i]->removeLikesBy(userId);
    }

    // ----- drawing: the avatar, "name  time", then the text -----

    float height(float width) const {
        float textHeight = parsedText.layout(0, 0, width - TEXT_LEFT - 4, Theme::FONT_SMALL, BLANK, BLANK, false);
        float total = 26.0f + textHeight + 2.0f;
        return total < 2.0f * AVATAR + 8.0f ? 2.0f * AVATAR + 8.0f : total;
    }

    void draw(const DrawContext& context) const {
        const Theme& theme = Theme::get();
        Rectangle area = context.getArea();
        std::string name = context.nameOf(authorId);
        context.drawAvatar(authorId, Vector2{ area.x + 4.0f + AVATAR, area.y + 6.0f + AVATAR }, (float)AVATAR);

        int x = (int)area.x + TEXT_LEFT;
        DrawText(name.c_str(), x, (int)area.y + 6, Theme::FONT_SMALL, theme.getText());
        std::string when = created.label(context.getNow());
        DrawText(when.c_str(), x + MeasureText(name.c_str(), Theme::FONT_SMALL) + 10, (int)area.y + 6,
                 Theme::FONT_SMALL - 2, theme.getMutedText());
        parsedText.layout(area.x + TEXT_LEFT, area.y + 26.0f, area.width - TEXT_LEFT - 4, Theme::FONT_SMALL,
                          theme.getText(), theme.getAccent(), true);
    }

    // The link drawn under this point when the comment is drawn in `area` (P6);
    // a plain-text token (isLink() false) when the point is not on a link. Same place as draw().
    TextToken linkAt(Rectangle area, Vector2 point) const {
        int index = parsedText.tokenAt(area.x + TEXT_LEFT, area.y + 26.0f, area.width - TEXT_LEFT - 4, Theme::FONT_SMALL, point);
        return index >= 0 && parsedText[index].isLink() ? parsedText[index] : TextToken();
    }

    // ----- binary record (D1): only this comment; each reply is its own record -----
    unsigned char typeTag() const override { return TAG; }

    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, id);
        BinaryIO::writeInt(out, postId);
        BinaryIO::writeInt(out, parentId);
        BinaryIO::writeInt(out, authorId);
        BinaryIO::writeLong(out, created.getSeconds());
        BinaryIO::writeString(out, text);
        writeLikes(out);
    }

    void read(std::istream& in) override {
        id = BinaryIO::readInt(in);
        require(id >= 1, "comment Id must be 1 or more");
        postId = BinaryIO::readInt(in);
        require(postId >= 1, "comment has no post");
        parentId = BinaryIO::readInt(in);
        require(parentId >= 0 && parentId != id, "comment has a bad parent");
        authorId = BinaryIO::readInt(in);
        require(authorId >= 1, "comment has no author");
        created = Time(BinaryIO::readLong(in));
        std::string words = BinaryIO::readString(in);
        readLikes(in);
        setText(words);
    }
};

#endif
