#ifndef POSTACTIONS_H
#define POSTACTIONS_H

#include "raylib.h"
#include "core/Theme.h"
#include "models/Post.h"
#include "core/Icons.h"

// Draws the heart and comment icons in the row a post card leaves for them
// (Post::likeArea / commentArea), the bookmark on the post screen (P8: saveArea),
// and the big heart after a double-click (I1).
// Models may not include ui headers, so the card cannot draw these icons itself;
// the feed and the post screen both call this instead.
class PostActions {
public:
    static constexpr double POP_SECONDS = 0.25;     // the small heart grows, then settles
    static constexpr double BURST_SECONDS = 0.7;    // the big heart over the picture fades

    // secondsSinceLike: how long ago this viewer liked it here (a large number = no animation);
    // burst: that like was a double-click on the picture, so the big heart shows too.
    // saved: -1 = no bookmark here (the feed), 0 = not saved, 1 = saved (filled).
    static void draw(const Post& post, Rectangle card, int viewerId, double secondsSinceLike, bool burst, int saved = -1) {
        const Theme& theme = Theme::get();
        Rectangle heart = post.likeArea(card);
        Rectangle talk = post.commentArea(card);
        bool liked = post.isLikedBy(viewerId);
        float size = 22.0f;
        if (liked && secondsSinceLike < POP_SECONDS) size *= 1.0f + 0.35f * (float)(1.0 - secondsSinceLike / POP_SECONDS);
        Icons::draw(ICON_HEART, Vector2{ heart.x + heart.width / 2.0f, heart.y + heart.height / 2.0f }, size,
                    liked ? theme.getDanger() : theme.getText(), liked);
        Icons::draw(ICON_COMMENT, Vector2{ talk.x + talk.width / 2.0f, talk.y + talk.height / 2.0f }, 22.0f, theme.getText());
        if (saved >= 0) {
            Rectangle mark = post.saveArea(card);
            Icons::draw(ICON_BOOKMARK, Vector2{ mark.x + mark.width / 2.0f, mark.y + mark.height / 2.0f }, 22.0f,
                        theme.getText(), saved == 1);
        }
        if (burst && secondsSinceLike < BURST_SECONDS) drawBurst(post.bodyArea(card), secondsSinceLike);
    }

    // A big white heart in the middle of the body: it pops up, stays, then shrinks away.
    // Drawn without transparency (the heart is made of overlapping shapes, which would show seams).
    static void drawBurst(Rectangle body, double seconds) {
        float t = (float)(seconds / BURST_SECONDS);
        if (t < 0.0f || t > 1.0f) return;
        float scale = 1.0f;
        if (t < 0.2f) scale = 0.6f + 0.6f * (t / 0.2f);                // grows a little past full size
        else if (t < 0.3f) scale = 1.2f - 0.2f * ((t - 0.2f) / 0.1f);  // settles
        else if (t > 0.7f) scale = 1.0f - (t - 0.7f) / 0.3f;           // shrinks away
        float size = 80.0f * scale;
        if (size < 1.0f) return;
        Vector2 middle = { body.x + body.width / 2.0f, body.y + body.height / 2.0f };
        Icons::draw(ICON_HEART, middle, size + 6.0f, Color{ 60, 60, 60, 255 }, true);   // dark edge, visible on light pictures
        Icons::draw(ICON_HEART, middle, size, WHITE, true);
    }
};

#endif
