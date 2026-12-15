#ifndef TOAST_H
#define TOAST_H

#include <string>
#include "core/Theme.h"
#include "raylib.h"

// A short message such as "Saved" near the bottom of the window that fades
// out by itself (T4). One instance serves the whole program.
class Toast {
private:
    std::string text;
    float secondsLeft;

    static constexpr float FADE_SECONDS = 0.3f;

public:
    Toast() : secondsLeft(0.0f) {}

    void show(const std::string& message, float seconds = 2.0f) {
        text = message;
        secondsLeft = seconds;
    }

    bool isVisible() const { return secondsLeft > 0.0f; }
    const std::string& getText() const { return text; }

    void update() {
        if (secondsLeft > 0.0f) secondsLeft -= GetFrameTime();
    }

    // bottomY: the line the toast sits above (the top of the bottom bar).
    void draw(Rectangle column, float bottomY) const {
        if (secondsLeft <= 0.0f) return;
        const Theme& theme = Theme::get();
        float alpha = secondsLeft < FADE_SECONDS ? secondsLeft / FADE_SECONDS : 1.0f;
        int fontSize = Theme::FONT_SMALL;
        float width = (float)MeasureText(text.c_str(), fontSize) + 32.0f;
        if (width > column.width - 32.0f) width = column.width - 32.0f;
        float height = (float)fontSize + 20.0f;
        Rectangle pill = { column.x + (column.width - width) / 2.0f, bottomY - height - 16.0f, width, height };
        DrawRectangleRounded(pill, 1.0f, 12, Fade(theme.getText(), 0.92f * alpha));
        DrawText(text.c_str(), (int)pill.x + 16, (int)pill.y + 10, fontSize, Fade(theme.getBackground(), alpha));
    }
};

#endif
