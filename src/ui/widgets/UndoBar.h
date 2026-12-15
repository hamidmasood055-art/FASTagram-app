#ifndef UNDOBAR_H
#define UNDOBAR_H

#include <string>
#include "ui/widgets/Button.h"
#include "ui/widgets/Widget.h"

// The dark bar "Post deleted   Undo" near the bottom of the window (I7),
// with a line along its bottom that shrinks while the undo time runs out.
// The screen manager shows it while UndoManager has something to undo.
class UndoBar : public Widget {
private:
    std::string text;
    float fraction;     // 1 = all the time left, 0 = none
    Button undoButton;

protected:
    int cursorShape() const override { return MOUSE_CURSOR_DEFAULT; }   // only the button is clickable

    void drawWidget() const override {
        const Theme& theme = Theme::get();
        DrawRectangleRounded(bounds, 0.3f, 8, Fade(theme.getText(), 0.94f));
        DrawText(text.c_str(), (int)bounds.x + 16, (int)(bounds.y + (bounds.height - Theme::FONT_NORMAL) / 2.0f),
                 Theme::FONT_NORMAL, theme.getBackground());
        float lineWidth = (bounds.width - 24.0f) * fraction;
        DrawRectangleRec(Rectangle{ bounds.x + 12.0f, bounds.y + bounds.height - 5.0f, lineWidth, 3.0f }, theme.getAccent());
        undoButton.draw();
    }

public:
    static const int HEIGHT = 48;

    UndoBar() : fraction(0.0f), undoButton("Undo", BUTTON_TEXT) { undoButton.setTooltip("Bring it back"); }

    UndoBar& show(const std::string& message, float timeLeft) {
        text = message;
        fraction = timeLeft;
        return *this;
    }

    void update() override {
        Widget::update();
        undoButton.setBounds(Rectangle{ bounds.x + bounds.width - 96.0f, bounds.y + 4.0f, 84.0f, bounds.height - 8.0f });
        undoButton.update();
    }

    bool wasUndoClicked() const { return undoButton.wasClicked(); }
};

#endif
