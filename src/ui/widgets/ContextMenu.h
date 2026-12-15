#ifndef CONTEXTMENU_H
#define CONTEXTMENU_H

#include "raylib.h"
#include "core/Action.h"
#include "core/Theme.h"

// The right-click menu (I6). It is given ready-made Action objects and only shows their
// labels; a click runs the chosen one. It never checks a permission: whoever opens it
// passes only the actions this user may perform (PostMenu asks the managers), so the
// same menu code serves every account. It owns the actions while it is open.
// ScreenManager owns one menu, like the dialog; while it is open nothing behind it reacts.
class ContextMenu {
public:
    static const int MAX_ITEMS = 8;

private:
    Action* items[MAX_ITEMS];   // owned while open
    int count;
    bool open;
    Vector2 at;                 // where it was asked for
    Rectangle box;
    int hovered;                // the row under the mouse, -1 for none

    static const int ROW = 38;
    static const int WIDTH = 190;

public:
    ContextMenu() : count(0), open(false), at{ 0, 0 }, box{ 0, 0, 0, 0 }, hovered(-1) {
        for (int i = 0; i < MAX_ITEMS; i++) items[i] = nullptr;
    }

    ContextMenu(const ContextMenu&) = delete;
    ContextMenu& operator=(const ContextMenu&) = delete;

    ~ContextMenu() { close(); }

    // Takes ownership of the actions; with none it does not open.
    void show(Vector2 point, Action** actions, int total) {
        close();
        for (int i = 0; i < total; i++) {
            if (count < MAX_ITEMS) items[count++] = actions[i];
            else delete actions[i];
        }
        at = point;
        open = count > 0;
    }

    // Closes it and deletes the actions that were not chosen.
    void close() {
        for (int i = 0; i < count; i++) delete items[i];
        count = 0;
        open = false;
        hovered = -1;
    }

    bool isOpen() const { return open; }
    int size() const { return count; }
    const Action& itemAt(int index) const { return *items[index]; }   // for the self-test

    // Keeps the box inside the column; a click on a row runs that action, a click anywhere
    // else (or Esc) closes the menu.
    void update(Rectangle column) {
        if (!open) return;
        float height = count * (float)ROW + 8.0f;
        float x = at.x;
        float y = at.y;
        if (x + WIDTH > column.x + column.width) x = column.x + column.width - WIDTH;
        if (x < column.x) x = column.x;
        if (y + height > column.y + column.height) y = column.y + column.height - height;
        box = Rectangle{ x, y, (float)WIDTH, height };
        Vector2 mouse = GetMousePosition();
        hovered = -1;
        if (CheckCollisionPointRec(mouse, box)) hovered = (int)((mouse.y - box.y - 4.0f) / ROW);
        if (hovered >= count) hovered = -1;
        if (IsKeyPressed(KEY_ESCAPE)) {
            close();
            return;
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) || IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) {
            Action* chosen = nullptr;
            if (hovered >= 0 && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                chosen = items[hovered];
                items[hovered] = nullptr;   // not deleted by close(): it runs first
            }
            close();
            if (chosen != nullptr) {
                chosen->execute();
                delete chosen;
            }
        }
    }

    void draw() const {
        if (!open) return;
        const Theme& theme = Theme::get();
        DrawRectangleRec(Rectangle{ box.x + 3.0f, box.y + 3.0f, box.width, box.height }, Fade(BLACK, 0.25f));   // shadow
        DrawRectangleRec(box, theme.getSurface());
        DrawRectangleLinesEx(box, 1.0f, theme.getBorder());
        for (int i = 0; i < count; i++) {
            Rectangle row = { box.x, box.y + 4.0f + i * ROW, box.width, (float)ROW };
            if (i == hovered) DrawRectangleRec(row, Fade(theme.getAccent(), 0.15f));
            DrawText(items[i]->label().c_str(), (int)row.x + 14, (int)(row.y + (ROW - Theme::FONT_NORMAL) / 2.0f),
                     Theme::FONT_NORMAL, theme.getText());
        }
    }
};

#endif
