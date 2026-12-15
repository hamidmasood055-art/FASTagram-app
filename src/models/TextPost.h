#ifndef TEXTPOST_H
#define TEXTPOST_H

#include "models/Post.h"

// P2: a short message on a coloured card. The caption is the message, so it
// must not be empty, and the 200-character limit comes from Post.
class TextPost : public Post {
    friend class PostFactory;

private:
    static const int FONT = 22;
    static const int INSET = 26;

    TextPost() : Post() {}

protected:
    float bodyHeight(float width) const override {
        float text = captionLayout(0, 0, width - 2 * INSET, FONT, false);
        float height = text + 2 * INSET;
        return height < 150.0f ? 150.0f : height;
    }

    void drawBody(const DrawContext& context, Rectangle body) const override {
        (void)context;
        DrawRectangleRec(body, Fade(Theme::get().getAccent(), 0.12f));
        drawCaption(body);
    }

    // The text is large and centred in the body.
    Rectangle captionArea(Rectangle body) const override {
        float text = captionLayout(0, 0, body.width - 2 * INSET, FONT, false);
        return Rectangle{ body.x + INSET, body.y + (body.height - text) / 2.0f, body.width - 2 * INSET, 0.0f };
    }
    int captionFont() const override { return FONT; }

public:
    static const unsigned char TAG = 2;

    TextPost(int author, const std::string& text) : Post(author, text) {
        require(!text.empty(), "This post needs some text");   // virtual calls do not reach us inside Post's constructor
    }

    unsigned char typeTag() const override { return TAG; }
    std::string kindLabel() const override { return "Text"; }
    bool captionRequired() const override { return true; }
    bool showsCaptionBelow() const override { return false; }
};

#endif
