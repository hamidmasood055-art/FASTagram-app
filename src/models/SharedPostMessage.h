#ifndef SHAREDPOSTMESSAGE_H
#define SHAREDPOSTMESSAGE_H

#include <string>
#include "core/BinaryIO.h"
#include "core/TextLayout.h"
#include "core/Theme.h"
#include "models/Message.h"

// A post sent to someone inside a chat (I4): one more kind of message. It keeps only
// the post's Id (never a copy of the post) and draws itself as a small card: the post's
// first picture (or a plain panel with the caption), the author and the start of the
// caption. It asks about the post through the DrawContext's PostLookup, so a deleted
// post, or one the viewer may not see, shows "Post unavailable". The chat and the
// message list never know it holds a post.
class SharedPostMessage : public Message {
    friend class MessageFactory;

private:
    int postId;

    static const int SIDE = 200;    // the picture panel is a square of at most this size
    static const int TEXT = 44;     // two lines under it

    SharedPostMessage() : Message(), postId(0) {}

    void setPost(int post) {
        require(post >= 1, "Choose a post to share");
        postId = post;
    }

    // A line cut to fit `width`, with "..." at the end.
    static std::string fitted(const std::string& text, int width, int fontSize) {
        if (MeasureText(text.c_str(), fontSize) <= width) return text;
        std::string cut = text;
        while (!cut.empty() && MeasureText((cut + "...").c_str(), fontSize) > width) cut.erase(cut.length() - 1);
        return cut + "...";
    }

protected:
    float contentWidth(float widest) const override { return widest < SIDE ? widest : (float)SIDE; }
    float contentHeight(float width) const override { return width + TEXT; }

    void drawContent(const DrawContext& context, Rectangle inner, bool mine) const override {
        const Theme& theme = Theme::get();
        Color ink = mine ? WHITE : theme.getText();
        Color soft = mine ? Fade(WHITE, 0.8f) : theme.getMutedText();
        Rectangle panel = { inner.x, inner.y, inner.width, inner.width };
        int authorId = 0;
        std::string caption;
        std::string image;
        if (!context.lookUpPost(postId, authorId, caption, image)) {
            DrawRectangleRec(panel, theme.isDark() ? Color{ 52, 52, 58, 255 } : Color{ 214, 214, 220, 255 });
            DrawText("Post unavailable", (int)panel.x + 10, (int)(panel.y + panel.height / 2.0f - 8.0f), Theme::FONT_SMALL,
                     theme.getMutedText());
            DrawText("Shared post", (int)inner.x, (int)(panel.y + panel.height + 8.0f), Theme::FONT_SMALL, soft);
            return;
        }
        if (!image.empty()) {
            context.drawPicture(image, panel);
        } else {   // a post without pictures: its caption on a plain panel
            DrawRectangleRec(panel, theme.isDark() ? Color{ 40, 52, 70, 255 } : Color{ 222, 236, 248, 255 });
            TextLayout(caption).drawFirstLine(panel.x + 10.0f, panel.y + panel.height / 2.0f - 9.0f, panel.width - 20.0f,
                                              Theme::FONT_NORMAL, theme.getText());
        }
        int width = (int)inner.width;
        DrawText(fitted("@" + context.nameOf(authorId), width, Theme::FONT_SMALL).c_str(), (int)inner.x,
                 (int)(panel.y + panel.height + 6.0f), Theme::FONT_SMALL, ink);
        TextLayout(caption.empty() ? std::string("Shared post") : caption)
            .drawFirstLine(inner.x, panel.y + panel.height + 26.0f, (float)width, Theme::FONT_SMALL - 2, soft);
    }

public:
    static const unsigned char TAG = 3;

    SharedPostMessage(int chat, int sender, int post) : Message(chat, sender) {
        setPost(post);
        takeId();
    }

    unsigned char typeTag() const override { return TAG; }
    std::string summary() const override { return "Shared a post"; }
    int sharedPostId() const override { return postId; }

    void write(std::ostream& out) const override {
        Message::write(out);
        BinaryIO::writeInt(out, postId);
    }

    void read(std::istream& in) override {
        Message::read(in);
        setPost(BinaryIO::readInt(in));
    }
};

#endif
