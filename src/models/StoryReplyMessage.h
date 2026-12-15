#ifndef STORYREPLYMESSAGE_H
#define STORYREPLYMESSAGE_H

#include <string>
#include "raylib.h"
#include "core/BinaryIO.h"
#include "core/Theme.h"
#include "models/TextMessage.h"

// A reply to a story, sent into the chat with the story's owner (S4): one more kind of
// message, delivered through the same ChatManager. It is a text message (the words, with
// their #tag and @name links) plus the Id of the story it answers, and draws a small
// line above the words ("Replied to your story"). Stored in messages.dat with tag 4.
class StoryReplyMessage : public TextMessage {
    friend class MessageFactory;

private:
    int storyId;

    static const int HEADER = 20;   // the "Replied to ..." line

    StoryReplyMessage() : TextMessage(), storyId(0) {}

    void setStory(int story) {
        require(story >= 1, "Choose a story to reply to");
        storyId = story;
    }

    static std::string headerFor(bool mine) { return mine ? "You replied to their story" : "Replied to your story"; }

protected:
    float contentWidth(float widest) const override {
        float words = TextMessage::contentWidth(widest);
        float header = (float)MeasureText(headerFor(false).c_str(), Theme::FONT_SMALL - 2) + 4.0f;
        float wanted = words > header ? words : header;
        return wanted < widest ? wanted : widest;
    }

    float contentHeight(float width) const override { return TextMessage::contentHeight(width) + HEADER; }

    void drawContent(const DrawContext& context, Rectangle inner, bool mine) const override {
        Color soft = mine ? Fade(WHITE, 0.8f) : Theme::get().getMutedText();
        DrawText(headerFor(mine).c_str(), (int)inner.x, (int)inner.y, Theme::FONT_SMALL - 2, soft);
        TextMessage::drawContent(context, Rectangle{ inner.x, inner.y + HEADER, inner.width, inner.height - HEADER }, mine);
    }

public:
    static const unsigned char TAG = 4;

    StoryReplyMessage(int chat, int sender, int story, const std::string& words)
        : TextMessage(chat, sender, words), storyId(0) {
        setStory(story);
    }

    unsigned char typeTag() const override { return TAG; }
    int getStoryId() const { return storyId; }
    std::string summary() const override { return "Story reply: " + getText(); }

    // The words are drawn one header line lower than in a plain text message.
    TextToken linkAt(Rectangle row, int viewerId, Vector2 point) const override {
        return TextMessage::linkAt(row, viewerId, Vector2{ point.x, point.y - HEADER });
    }

    void write(std::ostream& out) const override {
        TextMessage::write(out);
        BinaryIO::writeInt(out, storyId);
    }

    void read(std::istream& in) override {
        TextMessage::read(in);
        setStory(BinaryIO::readInt(in));
    }
};

#endif
