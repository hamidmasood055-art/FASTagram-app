#ifndef PEOPLELIST_H
#define PEOPLELIST_H

#include <string>
#include "raylib.h"
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/TextureSource.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "services/UserManager.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Widget.h"

// A scrolling list of people (R3): avatar, display name, "@username - badge".
// Clicking a row reports that account. With answers on, each row also has two
// buttons: Accept and Decline for follow requests (R6), or other words set with
// setAnswerLabels (study group members, X6: "Moderator" / "Remove"); an empty word
// hides that button. Like other widgets it only reports clicks; the screen does the work.
class PeopleList : public Widget {
private:
    ScrollView scroll;
    IdList ids;                     // the accounts shown, in order (a copy)
    const UserManager* users;       // not owned
    const TextureSource* textures;  // not owned (avatar pictures); may be nullptr
    bool answers;
    std::string acceptLabel;
    std::string declineLabel;
    int clicked;
    int accepted;
    int declined;

    static const int ROW = 64;

    Rectangle rowRect(int index) const {
        return Rectangle{ bounds.x, bounds.y + index * ROW - scroll.getOffset(), bounds.width, (float)ROW };
    }
    Rectangle acceptRect(Rectangle row) const {
        return Rectangle{ row.x + row.width - 186.0f, row.y + 16.0f, 86.0f, 32.0f };
    }
    Rectangle declineRect(Rectangle row) const {
        return Rectangle{ row.x + row.width - 94.0f, row.y + 16.0f, 82.0f, 32.0f };
    }

    // The row under a point, -1 for none.
    int rowAt(Vector2 point) const {
        if (!CheckCollisionPointRec(point, bounds)) return -1;
        for (int i = 0; i < ids.size(); i++)
            if (CheckCollisionPointRec(point, rowRect(i))) return i;
        return -1;
    }

    static void drawChip(Rectangle area, const char* text, Color fill, Color ink) {
        DrawRectangleRounded(area, 0.4f, 8, fill);
        int size = Theme::FONT_SMALL;
        DrawText(text, (int)(area.x + (area.width - MeasureText(text, size)) / 2.0f), (int)(area.y + (area.height - size) / 2.0f),
                 size, ink);
    }

protected:
    void drawWidget() const override {
        if (users == nullptr) return;
        const Theme& theme = Theme::get();
        scroll.begin();
        for (int i = 0; i < ids.size(); i++) {
            Rectangle row = rowRect(i);
            if (row.y + row.height < bounds.y || row.y > bounds.y + bounds.height) continue;   // only rows that can be seen
            const Account* account = users->findById(ids[i]);
            if (account == nullptr) continue;
            if (CheckCollisionPointRec(GetMousePosition(), row) && CheckCollisionPointRec(GetMousePosition(), bounds))
                DrawRectangleRec(row, Fade(theme.getAccent(), 0.06f));
            const Texture2D* picture = textures != nullptr && !account->getAvatar().empty() ? textures->find(account->getAvatar())
                                                                                             : nullptr;
            DrawContext::drawAvatarCircle(account->getUsername(), picture, Vector2{ row.x + 36.0f, row.y + ROW / 2.0f }, 22.0f);
            DrawText(account->getDisplayName().c_str(), (int)row.x + 70, (int)row.y + 13, Theme::FONT_NORMAL, theme.getText());
            std::string handle = "@" + account->getUsername() + "  -  " + account->badgeLabel();
            DrawText(handle.c_str(), (int)row.x + 70, (int)row.y + 37, Theme::FONT_SMALL - 2, theme.getMutedText());
            if (answers && !acceptLabel.empty()) drawChip(acceptRect(row), acceptLabel.c_str(), theme.getAccent(), WHITE);
            if (answers && !declineLabel.empty()) drawChip(declineRect(row), declineLabel.c_str(), theme.getBorder(), theme.getText());
            DrawLineEx(Vector2{ row.x + 70.0f, row.y + ROW - 1.0f }, Vector2{ row.x + row.width, row.y + ROW - 1.0f }, 1.0f,
                       theme.getBorder());
        }
        scroll.end();
        scroll.draw();
    }

public:
    PeopleList()
        : users(nullptr), textures(nullptr), answers(false), acceptLabel("Accept"), declineLabel("Decline"), clicked(0),
          accepted(0), declined(0) {}

    PeopleList& setAnswerLabels(const std::string& accept, const std::string& decline) {
        acceptLabel = accept;
        declineLabel = decline;
        return *this;
    }

    // Set every frame: the list may change while it is shown.
    PeopleList& show(const IdList& accountIds, const UserManager& people, const TextureSource* pictures, bool withAnswers) {
        ids = accountIds;
        users = &people;
        textures = pictures;
        answers = withAnswers;
        return *this;
    }

    int size() const { return ids.size(); }
    int clickedId() const { return clicked; }     // a row: open that profile
    int acceptedId() const { return accepted; }   // the first answer button
    int declinedId() const { return declined; }

    void update() override {
        Widget::update();
        scroll.setBounds(bounds);
        scroll.setContentHeight((float)(ids.size() * ROW));
        scroll.update();
        clicked = 0;
        accepted = 0;
        declined = 0;
        if (!enabled || !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
        Vector2 mouse = GetMousePosition();
        int index = rowAt(mouse);
        if (index < 0) return;
        Rectangle row = rowRect(index);
        if (answers && !acceptLabel.empty() && CheckCollisionPointRec(mouse, acceptRect(row))) accepted = ids[index];
        else if (answers && !declineLabel.empty() && CheckCollisionPointRec(mouse, declineRect(row))) declined = ids[index];
        else clicked = ids[index];
    }
};

#endif
