#ifndef TOPBAR_H
#define TOPBAR_H

#include <string>
#include "ui/widgets/IconButton.h"

// The bar at the top of the main window: a back arrow when there is a
// screen to go back to, and the current screen's title.
class TopBar {
private:
    IconButton backButton;
    std::string title;
    bool showBack;
    Rectangle bounds;

public:
    static const int HEIGHT = 56;

    TopBar() : backButton(ICON_BACK), showBack(false), bounds{ 0, 0, 0, 0 } {
        backButton.setTooltip("Back (Esc)");
    }

    void update(Rectangle column, const std::string& screenTitle, bool canGoBack) {
        bounds = Rectangle{ column.x, column.y, column.width, (float)HEIGHT };
        title = screenTitle;
        showBack = canGoBack;
        backButton.setBounds(Rectangle{ bounds.x + 6.0f, bounds.y + 8.0f, 40.0f, 40.0f });
        if (showBack) backButton.update();
    }

    bool wasBackClicked() const { return showBack && backButton.wasClicked(); }

    void draw() const {
        const Theme& theme = Theme::get();
        DrawRectangleRec(bounds, theme.getSurface());
        DrawLineEx(Vector2{ bounds.x, bounds.y + bounds.height }, Vector2{ bounds.x + bounds.width, bounds.y + bounds.height },
                   1.0f, theme.getBorder());
        if (showBack) backButton.draw();

        int fontSize = Theme::FONT_TITLE - 4;
        int width = MeasureText(title.c_str(), fontSize);
        DrawText(title.c_str(), (int)(bounds.x + (bounds.width - width) / 2.0f),
                 (int)(bounds.y + (bounds.height - fontSize) / 2.0f), fontSize, theme.getText());
    }
};

#endif
