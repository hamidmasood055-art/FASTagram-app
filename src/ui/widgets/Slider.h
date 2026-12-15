#ifndef SLIDER_H
#define SLIDER_H

#include <string>
#include "ui/widgets/Widget.h"

// Picks a whole number between a minimum and a maximum by dragging.
// The label shows the value with a unit, e.g. "Usage reminder: 60 min".
class Slider : public Widget {
private:
    std::string label;
    std::string unit;
    int minimum;
    int maximum;
    int step;
    int value;
    bool dragging;
    bool released;   // drag finished this frame and the value changed

    int valueAt(float mouseX) const {
        float ratio = (mouseX - bounds.x) / bounds.width;
        if (ratio < 0.0f) ratio = 0.0f;
        if (ratio > 1.0f) ratio = 1.0f;
        int raw = minimum + (int)(ratio * (maximum - minimum) + 0.5f);
        int snapped = minimum + ((raw - minimum + step / 2) / step) * step;
        return snapped > maximum ? maximum : snapped;
    }

protected:
    void drawWidget() const override {
        const Theme& theme = Theme::get();
        int fontSize = Theme::FONT_NORMAL;
        std::string text = label + ": " + std::to_string(value) + " " + unit;
        DrawText(text.c_str(), (int)bounds.x, (int)bounds.y, fontSize, theme.getText());

        float trackY = bounds.y + bounds.height - 12.0f;
        float ratio = maximum > minimum ? (float)(value - minimum) / (float)(maximum - minimum) : 0.0f;
        float knobX = bounds.x + ratio * bounds.width;
        DrawRectangleRounded(Rectangle{ bounds.x, trackY - 3.0f, bounds.width, 6.0f }, 1.0f, 6, theme.getBorder());
        DrawRectangleRounded(Rectangle{ bounds.x, trackY - 3.0f, knobX - bounds.x, 6.0f }, 1.0f, 6, theme.getAccent());
        DrawCircleV(Vector2{ knobX, trackY }, dragging ? 11.0f : 9.0f, theme.getAccent());
    }

public:
    Slider(const std::string& text, const std::string& valueUnit, int low, int high, int stepSize, int start)
        : label(text), unit(valueUnit), minimum(low), maximum(high), step(stepSize < 1 ? 1 : stepSize),
          value(start), dragging(false), released(false) {
        setValue(start);
    }

    Slider& setValue(int v) {
        value = v < minimum ? minimum : (v > maximum ? maximum : v);
        return *this;
    }
    int getValue() const { return value; }
    bool isDragging() const { return dragging; }
    bool wasReleased() const { return released; }

    void update() override {
        Widget::update();
        released = false;
        if (isHovered() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) dragging = true;
        if (!dragging) return;
        value = valueAt(GetMousePosition().x);
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            dragging = false;
            released = true;
        }
    }
};

#endif
