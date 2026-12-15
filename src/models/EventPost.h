#ifndef EVENTPOST_H
#define EVENTPOST_H

#include "core/IdList.h"
#include "models/Post.h"

// The three answers to an event (X3), in the order they are drawn.
enum RsvpAnswer { RSVP_GOING, RSVP_MAYBE, RSVP_CANNOT, RSVP_COUNT };

// X3: an event with a title, a date and a venue, and the going / maybe / cannot-go
// counts. The answers are held in the post's own RSVP list: one IdList per answer,
// and a user is in at most one of them. choose() checks that, so a second click
// moves the user to the new answer instead of adding a second one.
class EventPost : public Post {
    friend class PostFactory;

public:
    static const unsigned char TAG = 7;
    static const int MAX_TITLE = 40;
    static const int MAX_VENUE = 40;

private:
    std::string title;
    Time date;
    std::string venue;
    IdList answers[RSVP_COUNT];   // answers[RSVP_GOING] = the users going, ...

    static const int TOP = 76;      // the calendar block with the title, date and venue
    static const int BUTTON = 38;   // the row of three answer buttons

    EventPost() : Post() {}

    void setDetails(const std::string& name, const Time& when, const std::string& where) {
        require(!name.empty(), "Give the event a title");
        require((int)name.length() <= MAX_TITLE, "Title must be at most 40 characters");
        require(when.getSeconds() > 0, "Say when the event is");
        require(!where.empty(), "Say where the event is");
        require((int)where.length() <= MAX_VENUE, "Venue must be at most 40 characters");
        title = name;
        date = when;
        venue = where;
    }

    // "2026-12-05 18:00", or only the date when no time was given.
    std::string dateLine() const {
        std::string text = date.dateText();
        return text.substr(11) == "00:00" ? text.substr(0, 10) : text;
    }

    static const char* answerLabel(int answer) {
        static const char* labels[RSVP_COUNT] = { "Going", "Maybe", "Can't go" };
        return labels[answer];
    }

    // Button `answer` for a body drawn at `body`; drawBody() and optionAt() both use it.
    Rectangle answerArea(Rectangle body, int answer) const {
        float width = (body.width - 2 * PADDING - 2 * 8.0f) / RSVP_COUNT;
        return Rectangle{ body.x + PADDING + answer * (width + 8.0f), body.y + 12.0f + TOP, width, (float)BUTTON };
    }

    // The text cut short with ".." so it fits `room` pixels (a grid tile is narrow).
    static std::string fitted(const std::string& text, int font, float room) {
        std::string result = text;
        while (result.length() > 3 && MeasureText(result.c_str(), font) > room)
            result = result.substr(0, result.length() - 3) + "..";
        return result;
    }

    // The calendar block (month over day) with the title, the date and the venue beside
    // it, or under it when the body is narrow (a grid tile).
    void drawDetails(Rectangle body) const {
        const Theme& theme = Theme::get();
        float x = body.x + PADDING;
        float y = body.y + 12.0f;
        Rectangle block = { x, y, 56.0f, 62.0f };
        DrawRectangleRounded(block, 0.2f, 8, theme.getBackground());
        DrawRectangleRoundedLinesEx(block, 0.2f, 8, 1.0f, theme.getBorder());
        DrawRectangleRounded(Rectangle{ x, y, 56.0f, 20.0f }, 0.4f, 8, theme.getAccent());
        std::string month = date.monthText();
        for (int i = 0; i < (int)month.length(); i++)
            if (month[i] >= 'a' && month[i] <= 'z') month[i] = (char)(month[i] - 'a' + 'A');
        DrawText(month.c_str(), (int)(x + (56 - MeasureText(month.c_str(), Theme::FONT_SMALL - 2)) / 2.0f), (int)y + 4,
                 Theme::FONT_SMALL - 2, WHITE);
        std::string day = std::to_string(date.dayOfMonth());
        DrawText(day.c_str(), (int)(x + (56 - MeasureText(day.c_str(), Theme::FONT_TITLE - 4)) / 2.0f), (int)y + 28,
                 Theme::FONT_TITLE - 4, theme.getText());

        bool narrow = body.width < 240.0f;
        float textX = narrow ? x : x + 70.0f;
        float textY = narrow ? y + 70.0f : y + 2.0f;
        float room = body.x + body.width - PADDING - textX;
        int font = narrow ? Theme::FONT_SMALL : Theme::FONT_NORMAL;
        int small = narrow ? Theme::FONT_SMALL - 2 : Theme::FONT_SMALL;
        DrawText(fitted(title, font, room).c_str(), (int)textX, (int)textY, font, theme.getText());
        DrawText(fitted(dateLine(), small, room).c_str(), (int)textX, (int)textY + font + 6, small, theme.getMutedText());
        DrawText(fitted("Venue: " + venue, small, room).c_str(), (int)textX, (int)textY + font + small + 12, small,
                 theme.getMutedText());
    }

protected:
    float bodyHeight(float width) const override {
        (void)width;
        return 12.0f + TOP + BUTTON + 12.0f;
    }

    // A grid tile (compact) shows only the details; a card adds the answer buttons.
    void drawBody(const DrawContext& context, Rectangle body) const override {
        const Theme& theme = Theme::get();
        drawDetails(body);
        if (context.isCompact()) return;
        int mine = answerOf(context.getViewerId());
        for (int i = 0; i < RSVP_COUNT; i++) {
            Rectangle button = answerArea(body, i);
            DrawRectangleRounded(button, 0.3f, 8, i == mine ? Fade(theme.getAccent(), 0.25f) : theme.getBackground());
            DrawRectangleRoundedLinesEx(button, 0.3f, 8, i == mine ? 2.0f : 1.0f, i == mine ? theme.getAccent() : theme.getBorder());
            std::string text = std::string(answerLabel(i)) + "  " + std::to_string(answers[i].size());
            DrawText(text.c_str(), (int)(button.x + (button.width - MeasureText(text.c_str(), Theme::FONT_SMALL)) / 2.0f),
                     (int)(button.y + (button.height - Theme::FONT_SMALL) / 2.0f), Theme::FONT_SMALL, theme.getText());
        }
    }

public:
    EventPost(int author, const std::string& name, const Time& when, const std::string& where, const std::string& text)
        : Post(author, text) {
        setDetails(name, when, where);
    }

    const std::string& getTitle() const { return title; }
    const std::string& getVenue() const { return venue; }
    Time eventDate() const override { return date; }

    unsigned char typeTag() const override { return TAG; }
    std::string kindLabel() const override { return "Event"; }
    CampusSection campusSection() const override { return CAMPUS_EVENTS; }

    int optionCount() const override { return RSVP_COUNT; }
    std::string choiceSavedText() const override { return "Answer saved"; }

    int optionAt(Rectangle body, Vector2 point) const override {
        for (int i = 0; i < RSVP_COUNT; i++)
            if (CheckCollisionPointRec(point, answerArea(body, i))) return i;
        return -1;
    }

    int countFor(int answer) const {
        require(answer >= 0 && answer < RSVP_COUNT, "event answer out of range");
        return answers[answer].size();
    }

    // The user's answer, or -1 if they have not answered.
    int answerOf(int userId) const {
        for (int i = 0; i < RSVP_COUNT; i++)
            if (answers[i].contains(userId)) return i;
        return -1;
    }

    // The RSVP rule lives here: one answer per user. A new answer replaces the old one;
    // the same answer again changes nothing.
    void choose(int userId, int answer) override {
        require(userId >= 1, "Log in to answer");
        require(answer >= 0 && answer < RSVP_COUNT, "That answer does not exist");
        for (int i = 0; i < RSVP_COUNT; i++) answers[i].remove(userId);
        answers[answer].add(userId);
    }

    // A6: the deleted account's answer goes too.
    void forgetUser(int userId) override {
        Post::forgetUser(userId);
        for (int i = 0; i < RSVP_COUNT; i++) answers[i].remove(userId);
    }

    void write(std::ostream& out) const override {
        Post::write(out);
        BinaryIO::writeString(out, title);
        BinaryIO::writeLong(out, date.getSeconds());
        BinaryIO::writeString(out, venue);
        for (int i = 0; i < RSVP_COUNT; i++) answers[i].write(out);
    }

    void read(std::istream& in) override {
        Post::read(in);
        std::string name = BinaryIO::readString(in);
        Time when(BinaryIO::readLong(in));
        std::string where = BinaryIO::readString(in);
        setDetails(name, when, where);
        IdList loaded[RSVP_COUNT];
        for (int i = 0; i < RSVP_COUNT; i++) loaded[i].read(in);
        for (int i = 0; i < RSVP_COUNT; i++) {
            for (int j = 0; j < loaded[i].size(); j++)
                require(answerOf(loaded[i][j]) < 0, "an event has two answers from one user");
            answers[i] = loaded[i];
        }
    }
};

#endif
