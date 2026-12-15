#ifndef APPMARK_H
#define APPMARK_H

#include "ui/widgets/Widget.h"

// The FASTagram app mark (section 8): a camera-lens ring around the letter F,
// drawn in code so it stays sharp at any size on light and dark themes.
class AppMark : public Widget {
protected:
    int cursorShape() const override { return MOUSE_CURSOR_DEFAULT; }

    void drawWidget() const override {
        const Theme& theme = Theme::get();
        Vector2 center = { bounds.x + bounds.width / 2.0f, bounds.y + bounds.height / 2.0f };
        float radius = (bounds.width < bounds.height ? bounds.width : bounds.height) / 2.0f;
        float thick = radius * 0.14f;
        DrawRing(center, radius - thick, radius, 0.0f, 360.0f, 48, theme.getAccent());
        DrawCircleV(Vector2{ center.x + radius * 0.62f, center.y - radius * 0.62f }, radius * 0.16f, theme.getAccent());

        int fontSize = (int)(radius * 1.05f);
        int width = MeasureText("F", fontSize);
        DrawText("F", (int)(center.x - width / 2.0f), (int)(center.y - fontSize / 2.0f), fontSize, theme.getText());
    }
};

#endif
