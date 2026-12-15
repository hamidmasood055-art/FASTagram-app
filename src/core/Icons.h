#ifndef ICONS_H
#define ICONS_H

#include <cmath>
#include "raylib.h"

// The 18 icons of the handbook (section 8), drawn in code from lines,
// circles and rings, so they can be tinted any colour and need no image files.
// It lives in core (it only needs raylib) so models can name and draw an icon
// too: each notification kind answers with its own icon (N1).
enum Icon {
    ICON_HOME, ICON_SEARCH, ICON_PLUS, ICON_BELL, ICON_USER, ICON_HEART,
    ICON_COMMENT, ICON_SEND, ICON_BOOKMARK, ICON_BACK, ICON_CLOSE, ICON_GEAR,
    ICON_DOTS, ICON_CHECK, ICON_PIN, ICON_CALENDAR, ICON_MEGAPHONE, ICON_USERS,
    ICON_COUNT
};

class Icons {
private:
    static void line(Vector2 a, Vector2 b, float thick, Color color) { DrawLineEx(a, b, thick, color); }

    static void ring(Vector2 center, float radius, float thick, float startAngle, float endAngle, Color color) {
        DrawRing(center, radius - thick / 2.0f, radius + thick / 2.0f, startAngle, endAngle, 36, color);
    }

    static Vector2 at(Vector2 c, float s, float dx, float dy) { return Vector2{ c.x + s * dx, c.y + s * dy }; }

public:
    // center: middle of the icon; size: width and height in pixels.
    // filled: only the heart (liked / not liked) and the bookmark (saved / not saved) use it.
    static void draw(Icon icon, Vector2 c, float size, Color color, bool filled = false) {
        float s = size / 2.0f;                   // half the size: coordinates below run from -1 to 1
        float t = size / 12.0f;
        if (t < 1.5f) t = 1.5f;                  // line thickness

        switch (icon) {
        case ICON_HOME:
            line(at(c, s, 0.0f, -0.85f), at(c, s, -0.9f, 0.0f), t, color);
            line(at(c, s, 0.0f, -0.85f), at(c, s, 0.9f, 0.0f), t, color);
            line(at(c, s, -0.6f, -0.25f), at(c, s, -0.6f, 0.8f), t, color);
            line(at(c, s, 0.6f, -0.25f), at(c, s, 0.6f, 0.8f), t, color);
            line(at(c, s, -0.6f, 0.8f), at(c, s, 0.6f, 0.8f), t, color);
            line(at(c, s, 0.0f, 0.8f), at(c, s, 0.0f, 0.3f), t, color);
            break;
        case ICON_SEARCH:
            ring(at(c, s, -0.15f, -0.15f), s * 0.55f, t, 0.0f, 360.0f, color);
            line(at(c, s, 0.27f, 0.27f), at(c, s, 0.85f, 0.85f), t * 1.3f, color);
            break;
        case ICON_PLUS:
            DrawRectangleRoundedLinesEx(Rectangle{ c.x - s * 0.85f, c.y - s * 0.85f, s * 1.7f, s * 1.7f }, 0.35f, 8, t, color);
            line(at(c, s, -0.45f, 0.0f), at(c, s, 0.45f, 0.0f), t, color);
            line(at(c, s, 0.0f, -0.45f), at(c, s, 0.0f, 0.45f), t, color);
            break;
        case ICON_BELL:
            ring(at(c, s, 0.0f, -0.15f), s * 0.55f, t, 180.0f, 360.0f, color);
            line(at(c, s, -0.55f, -0.15f), at(c, s, -0.65f, 0.5f), t, color);
            line(at(c, s, 0.55f, -0.15f), at(c, s, 0.65f, 0.5f), t, color);
            line(at(c, s, -0.85f, 0.5f), at(c, s, 0.85f, 0.5f), t, color);
            DrawCircleV(at(c, s, 0.0f, 0.78f), t * 1.3f, color);
            break;
        case ICON_USER:
            ring(at(c, s, 0.0f, -0.4f), s * 0.38f, t, 0.0f, 360.0f, color);
            ring(at(c, s, 0.0f, 0.9f), s * 0.75f, t, 180.0f, 360.0f, color);
            break;
        case ICON_HEART: {
            Vector2 left = at(c, s, -0.42f, -0.25f);
            Vector2 right = at(c, s, 0.42f, -0.25f);
            Vector2 tip = at(c, s, 0.0f, 0.85f);
            float r = s * 0.44f;
            float a = 140.0f * DEG2RAD;
            Vector2 leftEdge = { left.x + r * cosf(a), left.y + r * sinf(a) };
            Vector2 rightEdge = { right.x - r * cosf(a), right.y + r * sinf(a) };
            if (filled) {
                DrawCircleV(left, r, color);
                DrawCircleV(right, r, color);
                DrawTriangle(leftEdge, tip, rightEdge, color);
                DrawTriangle(leftEdge, rightEdge, at(c, s, 0.0f, -0.1f), color);
            } else {
                ring(left, r, t, 140.0f, 360.0f, color);
                ring(right, r, t, 180.0f, 400.0f, color);
                line(leftEdge, tip, t, color);
                line(rightEdge, tip, t, color);
            }
            break;
        }
        case ICON_COMMENT:
            ring(at(c, s, 0.05f, -0.1f), s * 0.72f, t, 0.0f, 360.0f, color);
            line(at(c, s, -0.48f, 0.42f), at(c, s, -0.85f, 0.85f), t, color);   // speech-bubble tail
            line(at(c, s, -0.85f, 0.85f), at(c, s, -0.12f, 0.6f), t, color);
            break;
        case ICON_SEND:
            line(at(c, s, 0.85f, -0.85f), at(c, s, -0.85f, -0.1f), t, color);
            line(at(c, s, -0.85f, -0.1f), at(c, s, -0.15f, 0.15f), t, color);
            line(at(c, s, -0.15f, 0.15f), at(c, s, 0.1f, 0.85f), t, color);
            line(at(c, s, 0.1f, 0.85f), at(c, s, 0.85f, -0.85f), t, color);
            line(at(c, s, -0.15f, 0.15f), at(c, s, 0.85f, -0.85f), t, color);
            break;
        case ICON_BOOKMARK:
            if (filled) {   // the body, then the two points at the bottom
                DrawRectangleRec(Rectangle{ c.x - s * 0.55f, c.y - s * 0.85f, s * 1.1f, s * 1.25f }, color);
                // raylib draws a triangle only when its corners go round one way; both orders are given
                DrawTriangle(at(c, s, -0.55f, 0.4f), at(c, s, -0.55f, 0.85f), at(c, s, 0.0f, 0.4f), color);
                DrawTriangle(at(c, s, -0.55f, 0.4f), at(c, s, 0.0f, 0.4f), at(c, s, -0.55f, 0.85f), color);
                DrawTriangle(at(c, s, 0.55f, 0.4f), at(c, s, 0.0f, 0.4f), at(c, s, 0.55f, 0.85f), color);
                DrawTriangle(at(c, s, 0.55f, 0.4f), at(c, s, 0.55f, 0.85f), at(c, s, 0.0f, 0.4f), color);
            }
            line(at(c, s, -0.55f, -0.85f), at(c, s, 0.55f, -0.85f), t, color);
            line(at(c, s, -0.55f, -0.85f), at(c, s, -0.55f, 0.85f), t, color);
            line(at(c, s, 0.55f, -0.85f), at(c, s, 0.55f, 0.85f), t, color);
            line(at(c, s, -0.55f, 0.85f), at(c, s, 0.0f, 0.4f), t, color);
            line(at(c, s, 0.55f, 0.85f), at(c, s, 0.0f, 0.4f), t, color);
            break;
        case ICON_BACK:
            line(at(c, s, 0.3f, -0.7f), at(c, s, -0.35f, 0.0f), t * 1.2f, color);
            line(at(c, s, -0.35f, 0.0f), at(c, s, 0.3f, 0.7f), t * 1.2f, color);
            break;
        case ICON_CLOSE:
            line(at(c, s, -0.65f, -0.65f), at(c, s, 0.65f, 0.65f), t * 1.2f, color);
            line(at(c, s, 0.65f, -0.65f), at(c, s, -0.65f, 0.65f), t * 1.2f, color);
            break;
        case ICON_GEAR:
            ring(c, s * 0.48f, t, 0.0f, 360.0f, color);
            ring(c, s * 0.18f, t, 0.0f, 360.0f, color);
            for (int i = 0; i < 8; i++) {
                float angle = i * 45.0f * DEG2RAD;
                Vector2 from = { c.x + s * 0.55f * cosf(angle), c.y + s * 0.55f * sinf(angle) };
                Vector2 to = { c.x + s * 0.85f * cosf(angle), c.y + s * 0.85f * sinf(angle) };
                line(from, to, t * 1.6f, color);
            }
            break;
        case ICON_DOTS:
            DrawCircleV(at(c, s, -0.6f, 0.0f), t * 1.2f, color);
            DrawCircleV(c, t * 1.2f, color);
            DrawCircleV(at(c, s, 0.6f, 0.0f), t * 1.2f, color);
            break;
        case ICON_CHECK:
            line(at(c, s, -0.7f, 0.0f), at(c, s, -0.2f, 0.5f), t * 1.2f, color);
            line(at(c, s, -0.2f, 0.5f), at(c, s, 0.75f, -0.55f), t * 1.2f, color);
            break;
        case ICON_PIN:
            ring(at(c, s, 0.0f, -0.35f), s * 0.4f, t, 0.0f, 360.0f, color);
            line(at(c, s, 0.0f, 0.05f), at(c, s, 0.0f, 0.9f), t, color);
            break;
        case ICON_CALENDAR:
            DrawRectangleLinesEx(Rectangle{ c.x - s * 0.8f, c.y - s * 0.6f, s * 1.6f, s * 1.45f }, t, color);
            line(at(c, s, -0.8f, -0.2f), at(c, s, 0.8f, -0.2f), t, color);
            line(at(c, s, -0.4f, -0.85f), at(c, s, -0.4f, -0.45f), t, color);
            line(at(c, s, 0.4f, -0.85f), at(c, s, 0.4f, -0.45f), t, color);
            break;
        case ICON_MEGAPHONE:
            line(at(c, s, -0.7f, -0.25f), at(c, s, 0.6f, -0.75f), t, color);
            line(at(c, s, 0.6f, -0.75f), at(c, s, 0.6f, 0.75f), t, color);
            line(at(c, s, 0.6f, 0.75f), at(c, s, -0.7f, 0.25f), t, color);
            line(at(c, s, -0.7f, 0.25f), at(c, s, -0.7f, -0.25f), t, color);
            line(at(c, s, -0.4f, 0.3f), at(c, s, -0.25f, 0.85f), t, color);
            break;
        case ICON_USERS:
            draw(ICON_USER, at(c, s, -0.32f, 0.05f), size * 0.7f, color);
            draw(ICON_USER, at(c, s, 0.38f, 0.05f), size * 0.7f, color);
            break;
        default:
            break;
        }
    }
};

#endif
