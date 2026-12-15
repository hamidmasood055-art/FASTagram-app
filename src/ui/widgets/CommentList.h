#ifndef COMMENTLIST_H
#define COMMENTLIST_H

#include <string>
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/TextToken.h"
#include "core/Time.h"
#include "models/Account.h"
#include "models/Comment.h"
#include "models/Post.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "core/Icons.h"
#include "ui/widgets/Widget.h"

// The comments under a post (I2, I3). Each comment draws its own text; this
// widget adds the controls: a heart with the like count, Reply, Delete (only
// when allowed) and "View N replies" / "Hide replies" for each thread. A click on a
// #tag or @name in a comment's text is reported too (P6).
// Comments the viewer may not see are left out (R4: blocked either way, or a
// restricted writer: UserManager::canSeeComment asks the accounts).
// Like other widgets it only reports clicks; the screen does the work.
class CommentList : public Widget {
private:
    enum Hit { HIT_NONE, HIT_LIKE, HIT_REPLY, HIT_DELETE, HIT_THREAD, HIT_AUTHOR, HIT_LINK };

    const Post* post;              // not owned; set again every frame by show()
    const UserManager* users;      // not owned: names, avatars and who may see a comment
    const TextureSource* textures; // not owned (avatar pictures); may be nullptr
    const PostManager* manager;    // not owned: asked who may delete
    const Account* viewer;         // not owned; nullptr = nobody signed in
    IdList openThreads;            // top-level comments whose replies are shown
    int likeClicked;
    int replyClicked;
    int deleteClicked;
    int authorClicked;
    TextToken linkClicked;         // a #tag or @name in a comment's text (P6)
    bool hideLikes;                // X9 calm mode: no numbers under the hearts

    static const int INDENT = 44;         // replies sit this far to the right
    static const int HEART_COLUMN = 44;   // the heart and count at the right edge
    static const int LINK_LINE = 22;      // "Reply   Delete" under each comment
    static const int GAP = 6;
    static const int LINK_FONT = Theme::FONT_SMALL - 2;

    int viewerId() const { return viewer == nullptr ? 0 : viewer->getId(); }

    bool mayDelete(const Comment& comment) const {
        return viewer != nullptr && manager != nullptr && manager->canDeleteComment(*viewer, *post, comment);
    }

    bool shows(const Comment& comment) const {
        return users == nullptr || users->canSeeComment(post->getAuthorId(), comment.getAuthorId(), viewerId());
    }

    int visibleReplies(const Comment& comment) const {
        int total = 0;
        for (int r = 0; r < comment.replyCount(); r++)
            if (shows(comment.replyAt(r))) total++;
        return total;
    }

    // A small text link: drawn and/or hit-tested. Returns its width.
    static float link(const char* text, float x, float y, bool drawing, Vector2 point, bool& hit) {
        float width = (float)MeasureText(text, LINK_FONT);
        Rectangle area = { x - 4.0f, y - 4.0f, width + 8.0f, (float)LINK_FONT + 8.0f };
        if (CheckCollisionPointRec(point, area)) hit = true;
        if (drawing) DrawText(text, (int)x, (int)y, LINK_FONT, Theme::get().getMutedText());
        return width;
    }

    // One comment row: its own text, the heart on the right, the links below.
    float row(const Comment& comment, float y, float indent, const DrawContext* context, Vector2 point,
              Hit& hit, int& hitId, TextToken& hitLink) const {
        const Theme& theme = Theme::get();
        bool drawing = context != nullptr;
        float x = bounds.x + indent;
        float width = bounds.width - indent - HEART_COLUMN;
        float height = comment.height(width);
        if (drawing) comment.draw(context->movedTo(Rectangle{ x, y, width, height }));

        // the avatar and the name open the writer's profile
        std::string name = users != nullptr ? users->nameOf(comment.getAuthorId()) : std::string("");
        Rectangle author = { x, y, 44.0f + (float)MeasureText(name.c_str(), Theme::FONT_SMALL), 24.0f };
        if (CheckCollisionPointRec(point, author)) { hit = HIT_AUTHOR; hitId = comment.getAuthorId(); }
        TextToken word = comment.linkAt(Rectangle{ x, y, width, height }, point);
        if (word.isLink()) { hit = HIT_LINK; hitLink = word; }

        Rectangle heart = { bounds.x + bounds.width - HEART_COLUMN + 4.0f, y + 2.0f, 36.0f, 36.0f };
        if (CheckCollisionPointRec(point, heart)) { hit = HIT_LIKE; hitId = comment.getId(); }
        if (drawing) {
            bool liked = comment.isLikedBy(viewerId());
            Vector2 middle = { heart.x + heart.width / 2.0f, heart.y + 14.0f };
            Icons::draw(ICON_HEART, middle, 15.0f, liked ? theme.getDanger() : theme.getMutedText(), liked);
            if (comment.likeCount() > 0 && !hideLikes) {   // X9 calm mode hides the number
                std::string number = std::to_string(comment.likeCount());
                DrawText(number.c_str(), (int)(middle.x - MeasureText(number.c_str(), 12) / 2.0f), (int)heart.y + 26, 12,
                         theme.getMutedText());
            }
        }

        float linkX = x + 44.0f;
        float linkY = y + height + 2.0f;
        bool replyHit = false;
        linkX += link("Reply", linkX, linkY, drawing, point, replyHit) + 18.0f;
        if (replyHit) { hit = HIT_REPLY; hitId = comment.getId(); }
        if (mayDelete(comment)) {
            bool deleteHit = false;
            link("Delete", linkX, linkY, drawing, point, deleteHit);
            if (deleteHit) { hit = HIT_DELETE; hitId = comment.getId(); }
        }
        return height + LINK_LINE + GAP;
    }

    // One walk over every row, used to measure, to draw (context given) and to find
    // what is under a point, so the three can never disagree. Returns the height.
    float walk(const DrawContext* context, Vector2 point, Hit& hit, int& hitId, TextToken& hitLink) const {
        hit = HIT_NONE;
        hitId = 0;
        if (post == nullptr) return 0.0f;
        float y = bounds.y + 4.0f;
        for (int i = 0; i < post->topCommentCount(); i++) {
            const Comment& comment = post->commentAt(i);
            if (!shows(comment)) continue;
            y += row(comment, y, 0.0f, context, point, hit, hitId, hitLink);
            int replies = visibleReplies(comment);
            if (replies == 0) continue;

            bool open = openThreads.contains(comment.getId());
            std::string label = open ? std::string("Hide replies")
                              : "View " + std::to_string(replies) + (replies == 1 ? " reply" : " replies");
            float x = bounds.x + INDENT + 44.0f;
            if (context != nullptr)
                DrawLineEx(Vector2{ x, y + LINK_FONT / 2.0f }, Vector2{ x + 22.0f, y + LINK_FONT / 2.0f }, 1.0f,
                           Theme::get().getMutedText());
            bool threadHit = false;
            link(label.c_str(), x + 30.0f, y, context != nullptr, point, threadHit);
            if (threadHit) { hit = HIT_THREAD; hitId = comment.getId(); }
            y += LINK_LINE + GAP;
            if (!open) continue;
            for (int r = 0; r < comment.replyCount(); r++)
                if (shows(comment.replyAt(r))) y += row(comment.replyAt(r), y, (float)INDENT, context, point, hit, hitId, hitLink);
        }
        if (y == bounds.y + 4.0f) {   // nothing shown
            if (context != nullptr)
                DrawText("No comments yet. Be the first.", (int)bounds.x + 16, (int)bounds.y + 12, Theme::FONT_SMALL,
                         Theme::get().getMutedText());
            return 44.0f;
        }
        return y - bounds.y;
    }

    static Vector2 nowhere() { return Vector2{ -10000.0f, -10000.0f }; }

    Vector2 mouseIfInside() const {
        Vector2 mouse = GetMousePosition();
        return hitTest(mouse) ? mouse : nowhere();
    }

protected:
    int cursorShape() const override {
        Hit hit;
        int id;
        TextToken link;
        walk(nullptr, mouseIfInside(), hit, id, link);
        return hit == HIT_NONE ? MOUSE_CURSOR_DEFAULT : MOUSE_CURSOR_POINTING_HAND;
    }

    void drawWidget() const override {
        if (post == nullptr || users == nullptr) return;
        Hit hit;
        int id;
        TextToken link;
        DrawContext context(bounds, viewerId(), Time::now(), *users, textures);
        walk(&context, nowhere(), hit, id, link);
    }

public:
    CommentList()
        : post(nullptr), users(nullptr), textures(nullptr), manager(nullptr), viewer(nullptr), likeClicked(0), replyClicked(0),
          deleteClicked(0), authorClicked(0), hideLikes(false) {}

    CommentList& show(const Post& shown, const UserManager& people, const TextureSource* pictures, const PostManager& posts,
                      const Account* account) {
        post = &shown;
        users = &people;
        textures = pictures;
        manager = &posts;
        viewer = account;
        return *this;
    }

    // X9 calm mode: the hearts stay, the numbers under them go.
    CommentList& setHideLikeCounts(bool hidden) {
        hideLikes = hidden;
        return *this;
    }

    // The height for the current width (set the bounds' x, y and width first).
    float measure() const {
        Hit hit;
        int id;
        TextToken link;
        return walk(nullptr, nowhere(), hit, id, link);
    }

    // Shows the replies of this thread (after the viewer replied to it).
    void openThread(int commentId) { openThreads.add(commentId); }

    int likeClickedId() const { return likeClicked; }
    int replyClickedId() const { return replyClicked; }
    int deleteClickedId() const { return deleteClicked; }
    int authorClickedId() const { return authorClicked; }
    const TextToken& clickedLink() const { return linkClicked; }   // isLink() false = none

    void update() override {
        Widget::update();
        likeClicked = 0;
        replyClicked = 0;
        deleteClicked = 0;
        authorClicked = 0;
        linkClicked = TextToken();
        if (!enabled || !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
        Hit hit;
        int id;
        TextToken link;
        walk(nullptr, mouseIfInside(), hit, id, link);
        if (hit == HIT_LIKE) likeClicked = id;
        if (hit == HIT_REPLY) replyClicked = id;
        if (hit == HIT_DELETE) deleteClicked = id;
        if (hit == HIT_AUTHOR) authorClicked = id;
        if (hit == HIT_LINK) linkClicked = link;
        if (hit == HIT_THREAD && !openThreads.remove(id)) openThreads.add(id);
    }
};

#endif
