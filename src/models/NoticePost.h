#ifndef NOTICEPOST_H
#define NOTICEPOST_H

#include "models/Post.h"

// X2: an official notice. Only accounts whose canPostNotice() is true may
// publish one (PostManager asks), and feeds pin it above every other post.
// One more kind of post: it inherits everything posts already do.
class NoticePost : public Post {
    friend class PostFactory;

private:
    NoticePost() : Post() {}

protected:
    float bodyHeight(float width) const override {
        return 12.0f + 30.0f + captionLayout(0, 0, width - 4 * PADDING, Theme::FONT_NORMAL, false) + 24.0f;
    }

    void drawBody(const DrawContext& context, Rectangle body) const override {
        (void)context;
        const Theme& theme = Theme::get();
        Rectangle card = { body.x + PADDING, body.y + 6.0f, body.width - 2 * PADDING, body.height - 12.0f };
        DrawRectangleRounded(card, 0.08f, 8, Fade(theme.getAccent(), 0.10f));
        DrawRectangleRoundedLinesEx(card, 0.08f, 8, 2.0f, theme.getAccent());
        DrawText("NOTICE", (int)fromEdge(card, (float)PADDING, (float)MeasureText("NOTICE", Theme::FONT_SMALL)), (int)card.y + 10,
                 Theme::FONT_SMALL, theme.getAccent());
        drawCaption(body);
    }

    // Inside the notice card, under the word NOTICE.
    Rectangle captionArea(Rectangle body) const override {
        return Rectangle{ body.x + 2 * PADDING, body.y + 6.0f + 34.0f, body.width - 4 * PADDING, 0.0f };
    }
    int captionFont() const override { return Theme::FONT_NORMAL; }

public:
    static const unsigned char TAG = 5;

    NoticePost(int author, const std::string& text) : Post(author, text) {
        require(!text.empty(), "A notice needs some text");
    }

    unsigned char typeTag() const override { return TAG; }
    std::string kindLabel() const override { return "Notice"; }
    bool captionRequired() const override { return true; }
    bool showsCaptionBelow() const override { return false; }
    bool needsNoticePermission() const override { return true; }
    bool isPinnedToFeed() const override { return true; }
    CampusSection campusSection() const override { return CAMPUS_NOTICES; }
};

#endif
