#ifndef THEME_H
#define THEME_H

#include "raylib.h"

// The program's single theme (T1). Reached through the static get(), never
// through a global variable. Screens ask for colours every frame and never
// cache them, so a switch shows everywhere in the same frame.
class Theme {
private:
    bool dark;
    Color window;        // outside the centred column
    Color background;    // the app column
    Color surface;       // cards, bars
    Color text;
    Color mutedText;
    Color accent;
    Color border;
    Color danger;

    Theme() { setDark(false); }

public:
    static const int FONT_SMALL = 14;
    static const int FONT_NORMAL = 18;
    static const int FONT_TITLE = 28;

    Theme(const Theme&) = delete;
    Theme& operator=(const Theme&) = delete;

    static Theme& get() {
        static Theme instance;   // created once, on first use
        return instance;
    }

    void setDark(bool on) {
        dark = on;
        if (dark) {
            window     = Color{ 10, 10, 12, 255 };
            background = Color{ 18, 18, 20, 255 };
            surface    = Color{ 32, 32, 36, 255 };
            text       = Color{ 240, 240, 240, 255 };
            mutedText  = Color{ 150, 150, 158, 255 };
            border     = Color{ 58, 58, 64, 255 };
        } else {
            window     = Color{ 226, 226, 230, 255 };
            background = Color{ 250, 250, 250, 255 };
            surface    = Color{ 255, 255, 255, 255 };
            text       = Color{ 20, 20, 22, 255 };
            mutedText  = Color{ 110, 110, 118, 255 };
            border     = Color{ 219, 219, 224, 255 };
        }
        accent = Color{ 0, 122, 204, 255 };
        danger = Color{ 220, 53, 69, 255 };
    }

    void toggle() { setDark(!dark); }
    bool isDark() const { return dark; }

    Color getWindow() const { return window; }
    Color getBackground() const { return background; }
    Color getSurface() const { return surface; }
    Color getText() const { return text; }
    Color getMutedText() const { return mutedText; }
    Color getAccent() const { return accent; }
    Color getBorder() const { return border; }
    Color getDanger() const { return danger; }
};

#endif
