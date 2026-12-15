#ifndef LABEL_H
#define LABEL_H

#include <string>
#include "ui/widgets/Widget.h"

enum TextTone { TONE_NORMAL, TONE_MUTED, TONE_ACCENT, TONE_DANGER };

// Text that wraps to its width. The static wrap helper is also used by
// Modal, Toast and any screen that draws a paragraph.
class Label : public Widget {
private:
    std::string text;
    int fontSize;
    TextTone tone;

    // Walks the words; when draw is true it also draws them. Returns the height used.
    static int layoutText(const std::string& text, int x, int y, int maxWidth, int fontSize, Color color, bool draw) {
        int lineHeight = fontSize + 6;
        int startY = y;
        std::string line = "";
        std::string word = "";
        for (int i = 0; i <= (int)text.length(); i++) {
            char c = i < (int)text.length() ? text[i] : '\n';
            if (c != ' ' && c != '\n') {
                word += c;
                continue;
            }
            std::string attempt = line.empty() ? word : line + " " + word;
            if (!line.empty() && MeasureText(attempt.c_str(), fontSize) > maxWidth) {
                if (draw) DrawText(line.c_str(), x, y, fontSize, color);
                y += lineHeight;
                line = word;
            } else {
                line = attempt;
            }
            word = "";
            if (c == '\n') {
                if (draw) DrawText(line.c_str(), x, y, fontSize, color);
                y += lineHeight;
                line = "";
            }
        }
        return y - startY;
    }

protected:
    void drawWidget() const override {
        drawWrapped(text, (int)bounds.x, (int)bounds.y, (int)bounds.width, fontSize, toneColor(tone));
    }

    int cursorShape() const override { return MOUSE_CURSOR_DEFAULT; }

public:
    Label(const std::string& value = "", int size = Theme::FONT_NORMAL, TextTone textTone = TONE_NORMAL)
        : text(value), fontSize(size), tone(textTone) {}

    Label& setText(const std::string& value) { text = value; return *this; }
    Label& setTone(TextTone textTone) { tone = textTone; return *this; }
    const std::string& getText() const { return text; }

    // Height this label needs at the given width.
    int heightFor(int width) const { return measureWrapped(text, width, fontSize); }

    static Color toneColor(TextTone textTone) {
        const Theme& theme = Theme::get();
        switch (textTone) {
            case TONE_MUTED:  return theme.getMutedText();
            case TONE_ACCENT: return theme.getAccent();
            case TONE_DANGER: return theme.getDanger();
            default:          return theme.getText();
        }
    }

    // Draws wrapped text; "\n" starts a new line. Returns the y just below it.
    static int drawWrapped(const std::string& value, int x, int y, int maxWidth, int size, Color color) {
        return y + layoutText(value, x, y, maxWidth, size, color, true);
    }

    static int measureWrapped(const std::string& value, int maxWidth, int size) {
        return layoutText(value, 0, 0, maxWidth, size, BLANK, false);
    }
};

#endif
