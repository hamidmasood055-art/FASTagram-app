#ifndef TOGGLE_H
#define TOGGLE_H

#include <string>
#include "ui/widgets/Widget.h"

// An on/off switch with a label on the left; clicking the row flips it.
class Toggle : public Widget {
private:
    std::string label;
    bool on;
    bool changed;

protected:
    void drawWidget() const override {
        const Theme& theme = Theme::get();
        int fontSize = Theme::FONT_NORMAL;
        DrawText(label.c_str(), (int)bounds.x, (int)(bounds.y + (bounds.height - fontSize) / 2.0f), fontSize,
                 enabled ? theme.getText() : theme.getMutedText());

        float width = 46.0f;
        float height = 26.0f;
        Rectangle track = { bounds.x + bounds.width - width, bounds.y + (bounds.height - height) / 2.0f, width, height };
        DrawRectangleRounded(track, 1.0f, 12, on ? theme.getAccent() : theme.getBorder());
        float knobX = on ? track.x + width - height / 2.0f : track.x + height / 2.0f;
        DrawCircleV(Vector2{ knobX, track.y + height / 2.0f }, height / 2.0f - 3.0f, WHITE);
    }

public:
    explicit Toggle(const std::string& text = "", bool startOn = false) : label(text), on(startOn), changed(false) {}

    Toggle& setOn(bool value) { on = value; return *this; }
    bool isOn() const { return on; }
    bool wasChanged() const { return changed; }

    void update() override {
        Widget::update();
        changed = false;
        if (isHovered() && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            on = !on;
            changed = true;
        }
    }
};

#endif
