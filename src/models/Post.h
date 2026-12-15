#ifndef POST_H
#define POST_H

#include <istream>
#include <ostream>
#include <string>
#include "raylib.h"
#include "core/BinaryIO.h"
#include "core/DrawContext.h"
#include "core/Record.h"
#include "core/TextLayout.h"
#include "core/TextParser.h"
#include "core/TextToken.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/Comment.h"
#include "models/Likeable.h"

enum PostState { POST_PUBLISHED, POST_DRAFT };

// Which column of the campus board (screen 10) a post belongs to; most posts none.
enum CampusSection { CAMPUS_NONE, CAMPUS_NOTICES, CAMPUS_EVENTS, CAMPUS_LOST_FOUND };

// Base of the post family (P1). Feeds, files and notifications hold Post*
// and never ask which kind it is: each kind answers the virtual calls below
// in its own way, and draw() is the one drawing call every kind answers.
// Card layout: header (author, time, kind) + the kind's body + a row for the
// heart and comment icons (drawn by the ui) + likes and caption.
// Composition: a post owns its top-level comments (each owns its replies),
// so deleting a post deletes its comments.
class Post : public Record, public Likeable {
    friend class PostManager;   // only it turns a just-built post into a draft (C5)

private:
    static inline int nextId = 1;   // next free post Id (saved in config.txt)

    int id;
    int authorId;
    int groupId;          // 0 = public; a study group's Id for group posts (X6)
    Time created;
    Time visibleFrom;     // Time(0) = at once; later for scheduled and time-capsule posts (P10, X7)
    std::string caption;
    TextLayout captionText;   // the caption split into runs (B8): links, styles, Urdu, emoji
    PostState state;      // drafts never appear in a feed (C5)
    bool archived;        // hidden from the profile, kept in the file (P9)
    bool pinned;          // pinned on the profile (P9)
    bool capsule;         // a time capsule (X7): hidden until visibleFrom, then opens with an animation
    Comment** comments;   // owned: top-level comments, oldest first
    int commentTotal;
    int commentCapacity;

    void startAsDraft() { state = POST_DRAFT; }

    void growComments() {
        int newCapacity = commentCapacity * 2;
        Comment** bigger = new Comment*[newCapacity];
        for (int i = 0; i < commentTotal; i++) bigger[i] = comments[i];
        delete[] comments;
        comments = bigger;
        commentCapacity = newCapacity;
    }

    float footerHeight(float width) const {
        float height = ACTION_ROW + 24.0f;
        if (showsCaptionBelow() && !caption.empty())
            height += captionText.layout(0, 0, width - 2 * PADDING, Theme::FONT_SMALL, BLANK, BLANK, false) + 4.0f;
        return height + 10.0f;
    }

protected:
    static const int HEADER = 56;
    static const int PADDING = 14;
    static const int ACTION_ROW = 44;   // the heart and comment icons sit here

    // An empty post for the factory; read() fills it and re-checks every rule.
    Post()
        : id(0), authorId(0), groupId(0), state(POST_PUBLISHED), archived(false), pinned(false), capsule(false),
          comments(new Comment*[4]), commentTotal(0), commentCapacity(4) {}

    // A new post: checked, then given the next Id.
    Post(int author, const std::string& text)
        : id(0), authorId(author), groupId(0), created(Time::now()), state(POST_PUBLISHED), archived(false), pinned(false),
          capsule(false), comments(new Comment*[4]), commentTotal(0), commentCapacity(4) {
        try {
            require(author >= 1, "a post needs an author");
            setCaption(text);
        } catch (...) {
            delete[] comments;   // the destructor does not run when a constructor throws
            throw;
        }
        id = nextId;
        nextId++;
    }

    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

    // Each kind measures and draws its own body.
    virtual float bodyHeight(float width) const = 0;
    virtual void drawBody(const DrawContext& context, Rectangle body) const = 0;

    // Helpers for the kinds: the caption text, measured or drawn with links coloured.
    float captionLayout(float x, float y, float width, int fontSize, bool draw) const {
        const Theme& theme = Theme::get();
        return captionText.layout(x, y, width, fontSize, theme.getText(), theme.getAccent(), draw);
    }

    // Where the caption is written for a body drawn at `body`: x and y of its first line
    // and the width it wraps in (height unused), and its font size. By default it sits
    // under the icon row and the likes line; kinds that write it inside their body say
    // where. drawCaption() and linkAt() both use these, so a click finds the drawn word.
    virtual Rectangle captionArea(Rectangle body) const {
        return Rectangle{ body.x + PADDING, body.y + body.height + ACTION_ROW + 24.0f, body.width - 2 * PADDING, 0.0f };
    }
    virtual int captionFont() const { return Theme::FONT_SMALL; }

    // X7: two doors over the body slide apart while a time capsule opens (progress 0..1).
    static void drawOpening(Rectangle body, float progress) {
        const Theme& theme = Theme::get();
        float half = body.width / 2.0f * (1.0f - progress);
        DrawRectangleRec(Rectangle{ body.x, body.y, half, body.height }, theme.getAccent());
        DrawRectangleRec(Rectangle{ body.x + body.width - half, body.y, half, body.height }, theme.getAccent());
        const char* text = "Time capsule";
        int width = MeasureText(text, Theme::FONT_NORMAL);
        Rectangle pill = { body.x + (body.width - width) / 2.0f - 14.0f, body.y + body.height / 2.0f - 17.0f, width + 28.0f, 34.0f };
        DrawRectangleRounded(pill, 1.0f, 8, Fade(theme.getAccent(), 1.0f - progress));
        DrawText(text, (int)pill.x + 14, (int)pill.y + 8, Theme::FONT_NORMAL, Fade(WHITE, 1.0f - progress));
    }

    // Draws the caption where captionArea() says; returns its height.
    float drawCaption(Rectangle body) const {
        Rectangle spot = captionArea(body);
        return captionLayout(spot.x, spot.y, spot.width, captionFont(), true);
    }

    // B3: an Urdu caption turns its whole card round: the author, the icons and the likes
    // line start at the right edge, like the words.
    bool isMirrored() const { return captionText.isRightToLeft(); }

    // Where something `wide` pixels wide and `inset` from the card's leading edge is drawn
    // (the left edge, or the right edge of a mirrored card).
    float fromEdge(Rectangle card, float inset, float wide) const {
        return isMirrored() ? card.x + card.width - inset - wide : card.x + inset;
    }

public:
    static const int MAX_CAPTION = 200;

    Post(const Post&) = delete;
    Post& operator=(const Post&) = delete;
    virtual ~Post() {
        deleteAllComments();
        delete[] comments;
    }

    // ----- Id counter (D1) -----
    static int peekNextId() { return nextId; }
    static void setNextId(int value) { nextId = value < 1 ? 1 : value; }
    static void raiseNextIdAbove(int usedId) { if (usedId >= nextId) nextId = usedId + 1; }

    // ----- getters -----
    int getId() const override { return id; }
    int getAuthorId() const { return authorId; }
    int getGroupId() const { return groupId; }
    // X6: the post belongs to a study group (set once, when it is published through GroupManager).
    void placeInGroup(int group) {
        require(group >= 0, "post has a bad group Id");
        groupId = group;
    }
    const Time& getCreated() const { return created; }
    const Time& getVisibleFrom() const { return visibleFrom; }
    // When people first see the post: the scheduled time if it is later (P10, X7), else
    // when it was written. Time labels and the newest-first order use this.
    const Time& getShownAt() const { return created < visibleFrom ? visibleFrom : created; }
    bool isTimeCapsule() const { return capsule; }
    const std::string& getCaption() const { return caption; }
    const TextParser& getParsedCaption() const { return captionText.getParser(); }
    const TextLayout& getCaptionText() const { return captionText; }
    PostState getState() const { return state; }
    bool isArchived() const { return archived; }
    bool isPinned() const { return pinned; }

    // ----- validated changes -----
    void setCaption(const std::string& text) {
        require(GetCodepointCount(text.c_str()) <= MAX_CAPTION, "Caption must be at most 200 characters");
        require(!(captionRequired() && text.empty()), "This post needs some text");
        caption = text;
        captionText.parse(text);
    }
    // P10 / X7: the post stays hidden until `when`, which must be later than now
    // (a time capsule opens at the start of the chosen date). Set once, when publishing.
    void scheduleFor(const Time& when, bool asCapsule) {
        require(created < when, asCapsule ? "Choose a date after today" : "Choose a time in the future");
        visibleFrom = when;
        capsule = asCapsule;
    }
    // C5: the state moves only through these two steps. A post becomes a draft only right
    // after it is built (startAsDraft is private: only PostManager::saveDraft, a friend, calls
    // it); publishing a draft makes it new: its time becomes now.
    void publishDraft() {
        require(state == POST_DRAFT, "This post is already published");
        state = POST_PUBLISHED;
        created = Time::now();
    }
    bool isDraft() const { return state == POST_DRAFT; }

    // P9: PostManager checks who may and the limit of three pins; archiving unpins.
    void setArchived(bool on) {
        archived = on;
        if (on) pinned = false;
    }
    void setPinned(bool on) { pinned = on; }

    // ----- comments (I2): the post owns the top-level ones -----

    // Takes ownership. A refused comment is deleted, then the reason is thrown.
    void addComment(Comment* comment) {
        if (comment == nullptr || comment->getPostId() != id || comment->isReply()) {
            delete comment;
            throw ValidationException("That comment belongs somewhere else");
        }
        if (commentTotal == commentCapacity) growComments();
        comments[commentTotal] = comment;
        commentTotal++;
    }

    int topCommentCount() const { return commentTotal; }

    const Comment& commentAt(int index) const {
        require(index >= 0 && index < commentTotal, "comment index out of range");
        return *comments[index];
    }

    // Comments and replies together (shown next to the likes).
    int totalComments() const {
        int total = commentTotal;
        for (int i = 0; i < commentTotal; i++) total += comments[i]->replyCount();
        return total;
    }

    // A comment or a reply by Id; nullptr if none.
    Comment* findComment(int commentId) {
        for (int i = 0; i < commentTotal; i++) {
            if (comments[i]->getId() == commentId) return comments[i];
            Comment* reply = comments[i]->findReply(commentId);
            if (reply != nullptr) return reply;
        }
        return nullptr;
    }

    const Comment* findComment(int commentId) const {
        for (int i = 0; i < commentTotal; i++) {
            if (comments[i]->getId() == commentId) return comments[i];
            const Comment* reply = comments[i]->findReply(commentId);
            if (reply != nullptr) return reply;
        }
        return nullptr;
    }

    // Deletes a comment (with its replies) or one reply; false if it is not here.
    bool deleteComment(int commentId) {
        for (int i = 0; i < commentTotal; i++) {
            if (comments[i]->getId() == commentId) {
                delete comments[i];
                for (int j = i; j < commentTotal - 1; j++) comments[j] = comments[j + 1];
                commentTotal--;
                return true;
            }
            if (comments[i]->deleteReply(commentId)) return true;
        }
        return false;
    }

    void deleteAllComments() {
        for (int i = 0; i < commentTotal; i++) delete comments[i];
        commentTotal = 0;
    }

    // A6: an account was deleted. Its like, its comments (with their replies), its
    // replies and its comment likes go. Kinds that keep more about users (poll votes)
    // add to this by overriding it.
    virtual void forgetUser(int userId) {
        removeLikesBy(userId);
        for (int i = commentTotal - 1; i >= 0; i--)
            if (comments[i]->getAuthorId() == userId) deleteComment(comments[i]->getId());
        for (int i = 0; i < commentTotal; i++) {
            for (int r = comments[i]->replyCount() - 1; r >= 0; r--) {
                int replyId = comments[i]->replyAt(r).getId();
                if (comments[i]->replyAt(r).getAuthorId() == userId) comments[i]->deleteReply(replyId);
            }
            comments[i]->removeAllLikesBy(userId);
        }
    }

    // ----- what each kind answers -----
    virtual std::string kindLabel() const = 0;                    // "Photo", "Poll", ...
    virtual bool captionRequired() const { return false; }         // text, poll and notice posts need text
    virtual bool showsCaptionBelow() const { return true; }        // false when the body already shows it
    virtual bool needsNoticePermission() const { return false; }   // X2: only some accounts may publish it
    virtual bool isPinnedToFeed() const { return false; }          // X2: notices sit above every feed
    virtual CampusSection campusSection() const { return CAMPUS_NONE; }   // the campus board column, if any
    virtual Time eventDate() const { return Time(); }                     // X3: when an event happens; Time(0) = not an event

    // The picture files a post uses (ImageStore loads them; C2). Most kinds have none.
    virtual int imageCount() const { return 0; }
    virtual std::string imageAt(int index) const {
        (void)index;
        throw ValidationException("This post has no pictures");
    }

    // B1: the video file of a video post; every other post has none.
    virtual std::string videoName() const { return ""; }

    // Pages (P3): a carousel has several, every other post has one.
    virtual int pageCount() const { return 1; }
    virtual int currentPage() const { return 0; }
    virtual void showPage(int page) { (void)page; }

    // Choices (P4 poll votes, X3 RSVP answers): a post without options refuses.
    virtual int optionCount() const { return 0; }
    virtual std::string choiceSavedText() const { return "Saved"; }   // the toast after a choice
    virtual void choose(int userId, int option) {
        (void)userId;
        (void)option;
        throw ValidationException("This post has nothing to choose");
    }

    // Which option (if any) is under a point of the body; -1 for none (poll voting, P4).
    virtual int optionAt(Rectangle body, Vector2 point) const {
        (void)body;
        (void)point;
        return -1;
    }

    // Lost and Found (X4): only those posts can be claimed.
    virtual bool canBeClaimedBy(int userId) const {
        (void)userId;
        return false;
    }
    virtual void claim(int userId) {
        (void)userId;
        throw ValidationException("Only lost-and-found posts can be claimed");
    }

    // ----- drawing -----
    float height(float width) const { return HEADER + bodyHeight(width) + footerHeight(width); }

    // Where the body sits inside a full card drawn at `card` (for clicks on it).
    Rectangle bodyArea(Rectangle card) const {
        return Rectangle{ card.x, card.y + HEADER, card.width, bodyHeight(card.width) };
    }

    // The author's avatar and name at the top of a card (a click opens their profile).
    Rectangle headerArea(Rectangle card) const { return Rectangle{ card.x, card.y, card.width, (float)HEADER }; }

    // The heart (I1) and comment buttons under the body; the ui draws the icons there.
    Rectangle likeArea(Rectangle card) const {
        return Rectangle{ fromEdge(card, PADDING - 8.0f, 40.0f), card.y + HEADER + bodyHeight(card.width) + 2.0f, 40.0f, 40.0f };
    }
    Rectangle commentArea(Rectangle card) const {
        Rectangle heart = likeArea(card);
        return Rectangle{ fromEdge(card, PADDING - 8.0f + 44.0f, 40.0f), heart.y, 40.0f, 40.0f };
    }
    // P8: the bookmark at the other end of the same row (drawn on the post screen).
    Rectangle saveArea(Rectangle card) const {
        Rectangle heart = likeArea(card);
        return Rectangle{ fromEdge(card, card.width - PADDING - 32.0f, 40.0f), heart.y, 40.0f, 40.0f };
    }

    // The #tag, @name or web address of the caption drawn under this point of a full card (P6, B8);
    // a plain-text token (isLink() false) when the point is not on a link.
    TextToken linkAt(Rectangle card, Vector2 point) const {
        if (caption.empty()) return TextToken();
        Rectangle spot = captionArea(bodyArea(card));
        int index = captionText.tokenAt(spot.x, spot.y, spot.width, captionFont(), point);
        return index >= 0 && captionText[index].isLink() ? captionText[index] : TextToken();
    }

    // The one virtual draw call (P1, F1, F2): header, the kind's body, likes and caption.
    // In a compact context (a grid tile) only the body is drawn, filling the square.
    virtual void draw(const DrawContext& context) const {
        const Theme& theme = Theme::get();
        Rectangle area = context.getArea();
        if (context.isCompact()) {
            DrawRectangleRec(area, theme.getSurface());
            drawBody(context, area);
            return;
        }
        float width = area.width;
        float total = height(width);
        DrawRectangleRec(Rectangle{ area.x, area.y, width, total }, theme.getSurface());
        DrawLineEx(Vector2{ area.x, area.y + total }, Vector2{ area.x + width, area.y + total }, 1.0f, theme.getBorder());

        // header: avatar, name, "time - kind"
        std::string name = context.nameOf(authorId);
        context.drawAvatar(authorId, Vector2{ fromEdge(area, PADDING, 36.0f) + 18.0f, area.y + HEADER / 2.0f }, 18.0f);
        DrawText(name.c_str(), (int)fromEdge(area, PADDING + 46.0f, (float)MeasureText(name.c_str(), Theme::FONT_NORMAL)),
                 (int)area.y + 11, Theme::FONT_NORMAL, theme.getText());
        std::string sub = getShownAt().label(context.getNow()) + (capsule ? "  -  Time capsule" : "") + "  -  " + kindLabel();
        DrawText(sub.c_str(), (int)fromEdge(area, PADDING + 46.0f, (float)MeasureText(sub.c_str(), Theme::FONT_SMALL - 2)),
                 (int)area.y + 33, Theme::FONT_SMALL - 2, theme.getMutedText());

        // body
        Rectangle body = { area.x, area.y + HEADER, width, bodyHeight(width) };
        drawBody(context, body);

        // footer: the icon row (left empty here), likes and comments, then the caption
        float y = body.y + body.height + ACTION_ROW;
        std::string likes = context.hidesLikeCounts() ? std::string("Likes hidden")
                          : std::to_string(likeCount()) + (likeCount() == 1 ? " like" : " likes");
        int talk = totalComments();
        if (talk > 0) likes += "  -  " + std::to_string(talk) + (talk == 1 ? " comment" : " comments");
        DrawText(likes.c_str(), (int)fromEdge(area, (float)PADDING, (float)MeasureText(likes.c_str(), Theme::FONT_SMALL)), (int)y,
                 Theme::FONT_SMALL, theme.getText());
        if (showsCaptionBelow() && !caption.empty()) drawCaption(body);
        if (context.getOpening() < 1.0f) drawOpening(body, context.getOpening());   // last: some kinds write inside the body
    }

    // ----- binary record (D1): derived write()/read() call these first -----
    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, id);
        BinaryIO::writeInt(out, authorId);
        BinaryIO::writeInt(out, groupId);
        BinaryIO::writeLong(out, created.getSeconds());
        BinaryIO::writeLong(out, visibleFrom.getSeconds());
        BinaryIO::writeString(out, caption);
        BinaryIO::writeByte(out, (unsigned char)state);
        BinaryIO::writeBool(out, archived);
        BinaryIO::writeBool(out, pinned);
        BinaryIO::writeBool(out, capsule);   // since file version 2
        writeLikes(out);
    }

    void read(std::istream& in) override {
        id = BinaryIO::readInt(in);
        require(id >= 1, "post Id must be 1 or more");
        authorId = BinaryIO::readInt(in);
        require(authorId >= 1, "post has no author");
        groupId = BinaryIO::readInt(in);
        require(groupId >= 0, "post has a bad group Id");
        created = Time(BinaryIO::readLong(in));
        visibleFrom = Time(BinaryIO::readLong(in));
        require(visibleFrom.getSeconds() >= 0, "post has a bad visible-from time");
        caption = "";
        std::string text = BinaryIO::readString(in);
        unsigned char stateByte = BinaryIO::readByte(in);
        require(stateByte <= POST_DRAFT, "post has a bad state");
        state = (PostState)stateByte;
        archived = BinaryIO::readBool(in);
        pinned = BinaryIO::readBool(in);
        capsule = BinaryIO::fileVersion() >= 2 ? BinaryIO::readBool(in) : false;   // version-1 files have no capsules
        readLikes(in);
        setCaption(text);   // checks the caption rules of this kind
    }
};

// Feeds order posts with this (F1): older < newer, by when people first see them
// (a scheduled post counts from its time, P10); the Id breaks ties.
inline bool operator<(const Post& a, const Post& b) {
    if (a.getShownAt() == b.getShownAt()) return a.getId() < b.getId();
    return a.getShownAt() < b.getShownAt();
}

#endif
