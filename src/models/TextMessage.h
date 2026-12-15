#ifndef TEXTMESSAGE_H
#define TEXTMESSAGE_H

#include <string>
#include "raylib.h"
#include "core/BinaryIO.h"
#include "core/TextLayout.h"
#include "core/Theme.h"
#include "models/Message.h"

// A message of words (M2), 1-500 characters. Its text is laid out by a
// TextLayout, so links are coloured and can be clicked, as in captions (P6, B8).
// A story reply (S4) is a text message too: StoryReplyMessage derives from it.
class TextMessage : public Message {
    friend class MessageFactory;

private:
    std::string text;
    TextLayout parsedText;

    static const int FONT = 16;

    void setText(const std::string& words) {
        require(words.find_first_not_of(" \n") != std::string::npos, "Write something first");
        require((int)words.length() <= MAX_TEXT, "A message must be at most 500 characters");
        text = words;
        parsedText.parse(words);
    }

    float wrap(float width, Rectangle inner, bool mine, bool draw) const {
        const Theme& theme = Theme::get();
        Color normal = mine ? WHITE : theme.getText();
        Color link = mine ? Color{ 255, 236, 160, 255 } : theme.getAccent();   // a pale yellow stands out on the blue bubble
        return parsedText.layout(inner.x, inner.y, width, FONT, normal, link, draw);
    }

protected:
    // An empty message for the factory (and for StoryReplyMessage's empty one, S4); read() fills it.
    TextMessage() : Message() {}

    float contentWidth(float widest) const override {
        float single = parsedText.oneLineWidth(FONT) + 4.0f;   // one line, if it fits
        return single < widest ? single : widest;
    }

    float contentHeight(float width) const override { return wrap(width, Rectangle{ 0, 0, width, 0 }, false, false) - 6.0f; }

    void drawContent(const DrawContext& context, Rectangle inner, bool mine) const override {
        (void)context;
        wrap(inner.width, inner, mine, true);
    }

public:
    static const unsigned char TAG = 1;

    TextMessage(int chat, int sender, const std::string& words) : Message(chat, sender) {
        setText(words);
        takeId();
    }

    unsigned char typeTag() const override { return TAG; }
    const std::string& getText() const { return text; }
    std::string summary() const override { return text; }

    TextToken linkAt(Rectangle row, int viewerId, Vector2 point) const override {
        Rectangle inner = innerArea(row, viewerId);
        int index = parsedText.tokenAt(inner.x, inner.y, inner.width, FONT, point);
        return index >= 0 && parsedText[index].isLink() ? parsedText[index] : TextToken();
    }

    void write(std::ostream& out) const override {
        Message::write(out);
        BinaryIO::writeString(out, text);
    }

    void read(std::istream& in) override {
        Message::read(in);
        setText(BinaryIO::readString(in));
    }
};

#endif
