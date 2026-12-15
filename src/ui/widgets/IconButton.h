#ifndef ICONBUTTON_H
#define ICONBUTTON_H

#include "core/Icons.h"
#include "ui/widgets/Widget.h"

// A clickable icon, optionally highlighted (active tab) and with a small
// count badge (the bell's unread count, F6).
class IconButton : public Widget {
private:
    Icon icon;
    bool active;
    int badge;
    bool clicked;

protected:
    void drawWidget() const override {
        const Theme& theme = Theme::get();
        Vector2 center = { bounds.x + bounds.width / 2.0f, bounds.y + bounds.height / 2.0f };
        float size = (bounds.width < bounds.height ? bounds.width : bounds.height) * 0.55f;

        if (isHovered()) DrawCircleV(center, size, Fade(theme.getMutedText(), 0.15f));
        Color color = active ? theme.getAccent() : theme.getText();
        if (!enabled) color = theme.getMutedText();
        Icons::draw(icon, center, size, color);

        if (badge > 0) {
            const char* text = badge > 99 ? "99+" : TextFormat("%d", badge);
            int fontSize = 12;
            float width = (float)MeasureText(text, fontSize) + 8.0f;
            if (width < 18.0f) width = 18.0f;
            Rectangle pill = { center.x + size * 0.2f, center.y - size * 0.95f, width, 18.0f };
            DrawRectangleRounded(pill, 1.0f, 8, theme.getDanger());
            DrawText(text, (int)(pill.x + (pill.width - MeasureText(text, fontSize)) / 2.0f), (int)pill.y + 3, fontSize, WHITE);
        }
    }

public:
    explicit IconButton(Icon shape = ICON_DOTS) : icon(shape), active(false), badge(0), clicked(false) {}

    IconButton& setIcon(Icon shape) { icon = shape; return *this; }
    IconButton& setActive(bool on) { active = on; return *this; }
    IconButton& setBadge(int count) { badge = count < 0 ? 0 : count; return *this; }
    int getBadge() const { return badge; }

    void update() override {
        Widget::update();
        clicked = isHovered() && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    }

    bool wasClicked() const { return clicked; }
};

#endif
