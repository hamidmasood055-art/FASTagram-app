#ifndef WIDGET_H
#define WIDGET_H

#include <string>
#include "raylib.h"
#include "core/Theme.h"

// Base of every control (T2). Hover, the mouse cursor shape, tooltips and the
// F1 layout overlay are written once here and inherited by every widget.
// Each frame: Widget::beginFrame(), then widgets update(), then
// Widget::endFrame(); while drawing, draw() each widget, then drawTooltip().
class Widget {
private:
    // Class-wide facts for the current frame (static members, not globals).
    static inline bool layoutOverlay = false;
    static inline int requestedCursor = MOUSE_CURSOR_DEFAULT;
    static inline int shownCursor = MOUSE_CURSOR_DEFAULT;
    static inline std::string tooltipText = "";
    static inline Vector2 tooltipPosition = { 0.0f, 0.0f };

    static constexpr float TOOLTIP_DELAY = 0.6f;   // seconds of hovering before a tooltip shows

    float hoverSeconds;

protected:
    Rectangle bounds;
    Rectangle clip;      // only points inside clip count (used inside a ScrollView)
    bool clipped;
    std::string tooltip;
    bool enabled;

    // Each widget kind draws itself here.
    virtual void drawWidget() const = 0;

    // The cursor shown while hovering: a hand for most controls.
    virtual int cursorShape() const { return MOUSE_CURSOR_POINTING_HAND; }

public:
    Widget() : hoverSeconds(0.0f), bounds{ 0, 0, 0, 0 }, clip{ 0, 0, 0, 0 }, clipped(false), enabled(true) {}
    virtual ~Widget() {}

    // Setters return *this so calls can be chained.
    Widget& setBounds(Rectangle area) { bounds = area; return *this; }
    Widget& setTooltip(const std::string& text) { tooltip = text; return *this; }
    Widget& setEnabled(bool on) { enabled = on; return *this; }
    Widget& setClip(Rectangle area) { clip = area; clipped = true; return *this; }

    Rectangle getBounds() const { return bounds; }
    bool isEnabled() const { return enabled; }

    virtual bool hitTest(Vector2 point) const {
        if (clipped && !CheckCollisionPointRec(point, clip)) return false;
        return CheckCollisionPointRec(point, bounds);
    }

    bool isHovered() const { return enabled && hitTest(GetMousePosition()); }

    // Derived update() functions call Widget::update() first.
    virtual void update() {
        if (!isHovered()) {
            hoverSeconds = 0.0f;
            return;
        }
        requestedCursor = cursorShape();
        hoverSeconds += GetFrameTime();
        if (hoverSeconds >= TOOLTIP_DELAY && !tooltip.empty()) {
            tooltipText = tooltip;
            tooltipPosition = GetMousePosition();
        }
    }

    void draw() const {
        drawWidget();
        if (layoutOverlay) DrawRectangleLinesEx(bounds, 1.0f, MAGENTA);
    }

    // ----- once per frame, called by Application -----
    static void beginFrame() {
        requestedCursor = MOUSE_CURSOR_DEFAULT;
        tooltipText = "";
    }

    static void endFrame() {
        if (requestedCursor != shownCursor) {
            SetMouseCursor(requestedCursor);
            shownCursor = requestedCursor;
        }
    }

    static void drawTooltip() {
        if (tooltipText.empty()) return;
        const Theme& theme = Theme::get();
        int fontSize = Theme::FONT_SMALL;
        float width = (float)MeasureText(tooltipText.c_str(), fontSize) + 16.0f;
        float height = (float)fontSize + 10.0f;
        float x = tooltipPosition.x + 12.0f;
        float y = tooltipPosition.y + 18.0f;
        if (x + width > GetScreenWidth()) x = GetScreenWidth() - width - 4.0f;
        if (y + height > GetScreenHeight()) y = tooltipPosition.y - height - 6.0f;
        DrawRectangleRounded(Rectangle{ x, y, width, height }, 0.3f, 6, theme.getText());
        DrawText(tooltipText.c_str(), (int)x + 8, (int)y + 5, fontSize, theme.getBackground());
    }

    static void toggleLayoutOverlay() { layoutOverlay = !layoutOverlay; }
    static bool isLayoutOverlayOn() { return layoutOverlay; }
};

#endif
