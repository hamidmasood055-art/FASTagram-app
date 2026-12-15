#ifndef POLLPOST_H
#define POLLPOST_H

#include "core/IdList.h"
#include "models/Post.h"

// P4: a question (the caption) with two to four options. One vote per user,
// checked here, so a vote from any screen is a legal vote.
class PollPost : public Post {
    friend class PostFactory;

public:
    static const unsigned char TAG = 4;
    static const int MIN_OPTIONS = 2;
    static const int MAX_OPTIONS = 4;
    static const int MAX_OPTION_LENGTH = 40;

private:
    std::string options[MAX_OPTIONS];
    IdList voters[MAX_OPTIONS];   // voters[i] = the users who chose option i
    int count;

    static const int ROW = 44;

    PollPost() : Post(), count(0) {}

    void setOptions(const std::string* texts, int howMany) {
        require(howMany >= MIN_OPTIONS, "A poll needs at least 2 options");
        require(howMany <= MAX_OPTIONS, "A poll can have at most 4 options");
        for (int i = 0; i < howMany; i++) {
            require(!texts[i].empty(), "Poll options cannot be empty");
            require((int)texts[i].length() <= MAX_OPTION_LENGTH, "Poll options must be at most 40 characters");
            for (int j = 0; j < i; j++) require(texts[i] != texts[j], "Two poll options are the same");
        }
        for (int i = 0; i < howMany; i++) options[i] = texts[i];
        count = howMany;
    }

protected:
    float bodyHeight(float width) const override {
        return 16.0f + captionLayout(0, 0, width - 2 * PADDING, Theme::FONT_NORMAL, false) + 10.0f + count * ROW + 26.0f;
    }

    void drawBody(const DrawContext& context, Rectangle body) const override {
        const Theme& theme = Theme::get();
        float x = body.x + PADDING;
        float width = body.width - 2 * PADDING;
        float y = body.y + 16.0f + drawCaption(body) + 10.0f;
        int total = totalVotes();
        int mine = optionVotedBy(context.getViewerId());
        for (int i = 0; i < count; i++) {
            Rectangle row = { x, y, width, (float)ROW - 8.0f };
            float share = total > 0 ? (float)voters[i].size() / (float)total : 0.0f;
            DrawRectangleRounded(row, 0.3f, 8, theme.getBackground());
            if (share > 0.0f) DrawRectangleRounded(Rectangle{ row.x, row.y, row.width * share, row.height }, 0.3f, 8, Fade(theme.getAccent(), 0.25f));
            DrawRectangleRoundedLinesEx(row, 0.3f, 8, i == mine ? 2.0f : 1.0f, i == mine ? theme.getAccent() : theme.getBorder());
            DrawText(options[i].c_str(), (int)row.x + 12, (int)(row.y + (row.height - Theme::FONT_SMALL) / 2.0f), Theme::FONT_SMALL, theme.getText());
            std::string percent = std::to_string((int)(share * 100.0f + 0.5f)) + "%";
            DrawText(percent.c_str(), (int)(row.x + row.width - 12 - MeasureText(percent.c_str(), Theme::FONT_SMALL)),
                     (int)(row.y + (row.height - Theme::FONT_SMALL) / 2.0f), Theme::FONT_SMALL, theme.getMutedText());
            y += ROW;
        }
        std::string votes = std::to_string(total) + (total == 1 ? " vote" : " votes");
        DrawText(votes.c_str(), (int)x, (int)y + 2, Theme::FONT_SMALL - 2, theme.getMutedText());
    }

    // The question, above the options.
    Rectangle captionArea(Rectangle body) const override {
        return Rectangle{ body.x + PADDING, body.y + 16.0f, body.width - 2 * PADDING, 0.0f };
    }
    int captionFont() const override { return Theme::FONT_NORMAL; }

public:
    PollPost(int author, const std::string& question, const std::string* texts, int howMany) : Post(author, question) {
        require(!question.empty(), "A poll needs a question");
        setOptions(texts, howMany);
    }

    unsigned char typeTag() const override { return TAG; }
    std::string kindLabel() const override { return "Poll"; }
    bool captionRequired() const override { return true; }
    bool showsCaptionBelow() const override { return false; }

    int optionCount() const override { return count; }
    std::string choiceSavedText() const override { return "Vote saved"; }

    // Uses the same positions as drawBody(), so a click lands on the option drawn there.
    int optionAt(Rectangle body, Vector2 point) const override {
        float x = body.x + PADDING;
        float width = body.width - 2 * PADDING;
        float y = body.y + 16.0f + captionLayout(0, 0, width, Theme::FONT_NORMAL, false) + 10.0f;
        for (int i = 0; i < count; i++) {
            if (CheckCollisionPointRec(point, Rectangle{ x, y + i * ROW, width, (float)ROW - 8.0f })) return i;
        }
        return -1;
    }

    const std::string& optionText(int index) const {
        require(index >= 0 && index < count, "poll option index out of range");
        return options[index];
    }

    int votesFor(int index) const {
        require(index >= 0 && index < count, "poll option index out of range");
        return voters[index].size();
    }

    int totalVotes() const {
        int total = 0;
        for (int i = 0; i < count; i++) total += voters[i].size();
        return total;
    }

    // -1 if the user has not voted.
    int optionVotedBy(int userId) const {
        for (int i = 0; i < count; i++)
            if (voters[i].contains(userId)) return i;
        return -1;
    }

    // The vote rule lives here: a valid option, and only one vote per user.
    void choose(int userId, int option) override {
        require(userId >= 1, "Log in to vote");
        require(option >= 0 && option < count, "That option does not exist");
        require(optionVotedBy(userId) < 0, "You have already voted in this poll");
        voters[option].add(userId);
    }

    // A6: the deleted account's vote goes too.
    void forgetUser(int userId) override {
        Post::forgetUser(userId);
        for (int i = 0; i < count; i++) voters[i].remove(userId);
    }

    void write(std::ostream& out) const override {
        Post::write(out);
        BinaryIO::writeInt(out, count);
        for (int i = 0; i < count; i++) {
            BinaryIO::writeString(out, options[i]);
            voters[i].write(out);
        }
    }

    void read(std::istream& in) override {
        Post::read(in);
        int howMany = BinaryIO::readInt(in);
        require(howMany >= MIN_OPTIONS && howMany <= MAX_OPTIONS, "poll has a bad option count");
        std::string texts[MAX_OPTIONS];
        IdList loaded[MAX_OPTIONS];
        for (int i = 0; i < howMany; i++) {
            texts[i] = BinaryIO::readString(in);
            loaded[i].read(in);
        }
        setOptions(texts, howMany);
        for (int i = 0; i < howMany; i++) {
            for (int j = 0; j < loaded[i].size(); j++)
                require(optionVotedBy(loaded[i][j]) < 0, "a poll has two votes from one user");
            voters[i] = loaded[i];
        }
    }
};

#endif
