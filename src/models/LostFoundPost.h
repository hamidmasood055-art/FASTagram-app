#ifndef LOSTFOUNDPOST_H
#define LOSTFOUNDPOST_H

#include "models/Post.h"

enum ItemStatus { ITEM_OPEN, ITEM_CLAIMED };

// X4: a lost or found item and the place. The status moves from Open to
// Claimed through claim() only, and only the person who posted it may claim it.
class LostFoundPost : public Post {
    friend class PostFactory;

public:
    static const unsigned char TAG = 6;
    static const int MAX_ITEM = 40;
    static const int MAX_PLACE = 60;

private:
    std::string item;
    std::string place;
    bool found;          // true: "I found this"; false: "I lost this"
    ItemStatus status;

    LostFoundPost() : Post(), found(false), status(ITEM_OPEN) {}

    void setDetails(const std::string& what, const std::string& where) {
        require(!what.empty(), "Say what the item is");
        require((int)what.length() <= MAX_ITEM, "Item must be at most 40 characters");
        require(!where.empty(), "Say where it was lost or found");
        require((int)where.length() <= MAX_PLACE, "Place must be at most 60 characters");
        item = what;
        place = where;
    }

protected:
    float bodyHeight(float width) const override {
        (void)width;
        return 118.0f;
    }

    void drawBody(const DrawContext& context, Rectangle body) const override {
        (void)context;
        const Theme& theme = Theme::get();
        float x = body.x + PADDING;
        float y = body.y + 12.0f;
        const char* kind = found ? "FOUND" : "LOST";
        Rectangle kindPill = { x, y, (float)MeasureText(kind, Theme::FONT_SMALL) + 20.0f, 24.0f };
        DrawRectangleRounded(kindPill, 1.0f, 8, found ? Color{ 39, 174, 96, 255 } : theme.getDanger());
        DrawText(kind, (int)kindPill.x + 10, (int)kindPill.y + 5, Theme::FONT_SMALL, WHITE);

        const char* statusText = status == ITEM_OPEN ? "OPEN" : "CLAIMED";
        float stateWidth = (float)MeasureText(statusText, Theme::FONT_SMALL) + 20.0f;
        Rectangle statePill = { body.x + body.width - PADDING - stateWidth, y, stateWidth, 24.0f };
        DrawRectangleRounded(statePill, 1.0f, 8, status == ITEM_OPEN ? theme.getAccent() : theme.getBorder());
        DrawText(statusText, (int)statePill.x + 10, (int)statePill.y + 5, Theme::FONT_SMALL, status == ITEM_OPEN ? WHITE : theme.getText());

        DrawText(item.c_str(), (int)x, (int)y + 38, Theme::FONT_NORMAL + 2, theme.getText());
        DrawText(("Place: " + place).c_str(), (int)x, (int)y + 70, Theme::FONT_SMALL, theme.getMutedText());
    }

public:
    LostFoundPost(int author, const std::string& what, const std::string& where, bool isFound, const std::string& text)
        : Post(author, text), found(isFound), status(ITEM_OPEN) {
        setDetails(what, where);
    }

    const std::string& getItem() const { return item; }
    const std::string& getPlace() const { return place; }
    bool isFound() const { return found; }
    ItemStatus getStatus() const { return status; }

    unsigned char typeTag() const override { return TAG; }
    std::string kindLabel() const override { return found ? "Found item" : "Lost item"; }
    CampusSection campusSection() const override { return CAMPUS_LOST_FOUND; }

    bool canBeClaimedBy(int userId) const override { return userId == getAuthorId() && status == ITEM_OPEN; }

    // The only way the status changes: Open -> Claimed, by the poster.
    void claim(int userId) override {
        require(userId == getAuthorId(), "Only the person who posted it can mark it claimed");
        require(status == ITEM_OPEN, "This item is already claimed");
        status = ITEM_CLAIMED;
    }

    void write(std::ostream& out) const override {
        Post::write(out);
        BinaryIO::writeString(out, item);
        BinaryIO::writeString(out, place);
        BinaryIO::writeBool(out, found);
        BinaryIO::writeByte(out, (unsigned char)status);
    }

    void read(std::istream& in) override {
        Post::read(in);
        std::string what = BinaryIO::readString(in);
        std::string where = BinaryIO::readString(in);
        setDetails(what, where);
        found = BinaryIO::readBool(in);
        unsigned char statusByte = BinaryIO::readByte(in);
        require(statusByte <= ITEM_CLAIMED, "lost-and-found post has a bad status");
        status = (ItemStatus)statusByte;
    }
};

#endif
