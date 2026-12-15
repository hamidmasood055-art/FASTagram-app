#ifndef BUTTON_H
#define BUTTON_H

#include <string>
#include "ui/widgets/Widget.h"

enum ButtonStyle { BUTTON_PRIMARY, BUTTON_SECONDARY, BUTTON_DANGER, BUTTON_TEXT };

// A text button. The screen asks wasClicked() after update().
class Button : public Widget {
private:
    std::string label;
    ButtonStyle style;
    bool clicked;

protected:
    void drawWidget() const override {
        const Theme& theme = Theme::get();
        bool hovered = isHovered();
        Color fill = BLANK;
        Color text = theme.getText();
        Color border = BLANK;

        if (style == BUTTON_PRIMARY) { fill = theme.getAccent(); text = WHITE; }
        else if (style == BUTTON_DANGER) { fill = theme.getDanger(); text = WHITE; }
        else if (style == BUTTON_SECONDARY) { fill = theme.getSurface(); border = theme.getBorder(); }
        else { text = theme.getAccent(); }

        if (!enabled) { fill = Fade(fill, 0.4f); text = Fade(text, 0.5f); }
        else if (hovered && style != BUTTON_TEXT) fill = ColorBrightness(fill, theme.isDark() ? 0.12f : -0.08f);

        if (fill.a > 0) DrawRectangleRounded(bounds, 0.35f, 8, fill);
        if (border.a > 0) DrawRectangleRoundedLinesEx(bounds, 0.35f, 8, 1.0f, border);

        int fontSize = Theme::FONT_NORMAL;
        int textWidth = MeasureText(label.c_str(), fontSize);
        int x = (int)(bounds.x + (bounds.width - textWidth) / 2.0f);
        int y = (int)(bounds.y + (bounds.height - fontSize) / 2.0f);
        DrawText(label.c_str(), x, y, fontSize, text);
        if (style == BUTTON_TEXT && hovered && enabled)
            DrawLine(x, y + fontSize + 1, x + textWidth, y + fontSize + 1, text);
    }

public:
    explicit Button(const std::string& text = "", ButtonStyle buttonStyle = BUTTON_PRIMARY)
        : label(text), style(buttonStyle), clicked(false) {}

    Button& setLabel(const std::string& text) { label = text; return *this; }
    Button& setStyle(ButtonStyle buttonStyle) { style = buttonStyle; return *this; }
    const std::string& getLabel() const { return label; }

    void update() override {
        Widget::update();
        clicked = isHovered() && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    }

    bool wasClicked() const { return clicked; }
};

#endif
