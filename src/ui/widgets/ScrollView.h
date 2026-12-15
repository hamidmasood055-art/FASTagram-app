#ifndef SCROLLVIEW_H
#define SCROLLVIEW_H

#include "ui/widgets/Widget.h"

// A window onto content taller than the screen. The screen tells it the
// content height, draws its content between begin() and end() shifted up by
// getOffset(), and gives the widgets inside setClip(getBounds()).
class ScrollView : public Widget {
private:
    float contentHeight;
    float offset;

    float maxOffset() const {
        float extra = contentHeight - bounds.height;
        return extra > 0.0f ? extra : 0.0f;
    }

protected:
    int cursorShape() const override { return MOUSE_CURSOR_DEFAULT; }

    void drawWidget() const override {
        if (maxOffset() <= 0.0f) return;
        const Theme& theme = Theme::get();
        float thumbHeight = bounds.height * bounds.height / contentHeight;
        if (thumbHeight < 30.0f) thumbHeight = 30.0f;
        float thumbY = bounds.y + (bounds.height - thumbHeight) * (offset / maxOffset());
        DrawRectangleRounded(Rectangle{ bounds.x + bounds.width - 6.0f, thumbY, 4.0f, thumbHeight }, 1.0f, 4,
                             Fade(theme.getMutedText(), 0.6f));
    }

public:
    static constexpr float WHEEL_STEP = 48.0f;

    ScrollView() : contentHeight(0.0f), offset(0.0f) {}

    ScrollView& setContentHeight(float height) {
        contentHeight = height;
        if (offset > maxOffset()) offset = maxOffset();
        return *this;
    }

    float getOffset() const { return offset; }
    void scrollToTop() { offset = 0.0f; }
    void scrollToBottom() { offset = maxOffset(); }   // a chat opens at its newest message
    bool isAtBottom() const { return offset >= maxOffset() - 1.0f; }

    void update() override {
        Widget::update();
        if (!isHovered()) return;
        offset -= GetMouseWheelMove() * WHEEL_STEP;
        if (offset < 0.0f) offset = 0.0f;
        if (offset > maxOffset()) offset = maxOffset();
    }

    void begin() const {
        BeginScissorMode((int)bounds.x, (int)bounds.y, (int)bounds.width, (int)bounds.height);
    }

    void end() const { EndScissorMode(); }
};

#endif
