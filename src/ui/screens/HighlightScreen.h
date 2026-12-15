#ifndef HIGHLIGHTSCREEN_H
#define HIGHLIGHTSCREEN_H

#include <string>
#include "raylib.h"
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/Icons.h"
#include "core/ValidationException.h"
#include "models/Highlight.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// Makes a highlight (R5): a name and a choice of your own stories, active or expired, shown
// as a grid of pictures (newest first; a click chooses or un-chooses one). "Create highlight"
// asks StoryManager, which keeps only the story Ids.
class HighlightScreen : public Screen {
private:
    static const int COLUMNS = 3;
    static const int GAP = 6;
    static const int TOP = 100;      // name box and the line above the grid
    static const int BOTTOM = 68;    // the button

    TextBox nameBox;
    Button createButton;
    ScrollView scroll;
    IdList mine;      // every story of mine, newest first
    IdList chosen;    // in the order they were clicked
    Rectangle gridArea;
    float tileSide;

    int me() const { return context.session().currentUserId(); }

    Rectangle tile(int index) const {
        int row = index / COLUMNS;
        int column = index % COLUMNS;
        return Rectangle{ gridArea.x + column * (tileSide + GAP), gridArea.y + row * (tileSide + 22.0f) - scroll.getOffset(),
                          tileSide, tileSide };
    }

    // The chosen stories in the order they were posted (oldest first), the order a highlight plays.
    IdList inPostedOrder() const {
        IdList result;
        for (int i = mine.size() - 1; i >= 0; i--)
            if (chosen.contains(mine[i])) result.add(mine[i]);
        return result;
    }

public:
    explicit HighlightScreen(AppContext& appContext)
        : Screen(appContext), nameBox("Highlight name", Highlight::MAX_NAME), createButton("Create highlight"),
          gridArea{ 0, 0, 0, 0 }, tileSide(0.0f) {
        nameBox.setTooltip("Up to 20 characters");
        createButton.setTooltip("Keep the chosen stories on your profile");
    }

    std::string title() const override { return "New highlight"; }

    void update(Rectangle area) override {
        mine = context.stories().storiesOf(me());
        for (int i = chosen.size() - 1; i >= 0; i--)
            if (!mine.contains(chosen[i])) chosen.remove(chosen[i]);
        nameBox.setBounds(Rectangle{ area.x + 16.0f, area.y + 16.0f, area.width - 32.0f, 44.0f });
        nameBox.update();

        gridArea = Rectangle{ area.x + 16.0f, area.y + TOP, area.width - 32.0f, area.height - TOP - BOTTOM };
        tileSide = (gridArea.width - GAP * (COLUMNS - 1)) / COLUMNS;
        int rows = (mine.size() + COLUMNS - 1) / COLUMNS;
        scroll.setBounds(gridArea);
        scroll.setContentHeight(rows * (tileSide + 22.0f));
        scroll.update();
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), gridArea)) {
            for (int i = 0; i < mine.size(); i++) {
                if (!CheckCollisionPointRec(GetMousePosition(), tile(i))) continue;
                if (!chosen.remove(mine[i])) chosen.add(mine[i]);
            }
        }

        createButton.setBounds(Rectangle{ area.x + 16.0f, area.y + area.height - BOTTOM + 12.0f, area.width - 32.0f, 44.0f });
        createButton.setEnabled(!chosen.isEmpty());
        createButton.update();
        if (createButton.wasClicked() || (nameBox.wasSubmitted() && !chosen.isEmpty())) {
            try {
                context.stories().createHighlight(me(), nameBox.getText(), inPostedOrder());
                context.screens().showToast("Highlight added to your profile");
                context.screens().pop();
            } catch (const ValidationException& e) {
                context.screens().showToast(e.what());
            }
        }
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        nameBox.draw();
        std::string line = mine.isEmpty() ? std::string("You have no stories yet. Add one from Home.")
                                          : "Choose stories to keep (" + std::to_string(chosen.size()) + " chosen)";
        DrawText(line.c_str(), (int)area.x + 16, (int)area.y + 72, Theme::FONT_SMALL, theme.getMutedText());
        DrawContext pictures(gridArea, me(), Time::now(), context.users(), &context.images());
        Time now = Time::now();
        scroll.begin();
        for (int i = 0; i < mine.size(); i++) {
            Rectangle square = tile(i);
            if (square.y + square.height + 22.0f < gridArea.y || square.y > gridArea.y + gridArea.height) continue;
            const Story* story = context.stories().findStory(mine[i]);
            if (story == nullptr) continue;
            pictures.drawPicture(story->getImageName(), square);
            if (chosen.contains(mine[i])) {
                DrawRectangleLinesEx(square, 4.0f, theme.getAccent());
                Vector2 mark = { square.x + square.width - 18.0f, square.y + 18.0f };
                DrawCircleV(mark, 12.0f, theme.getAccent());
                Icons::draw(ICON_CHECK, mark, 14.0f, WHITE, false);
            }
            std::string when = story->isActive(now) ? "Active" : story->getPosted().label(now);
            DrawText(when.c_str(), (int)square.x + 2, (int)(square.y + square.height + 4.0f), Theme::FONT_SMALL - 2,
                     theme.getMutedText());
        }
        scroll.end();
        scroll.draw();
        createButton.draw();
    }
};

#endif
