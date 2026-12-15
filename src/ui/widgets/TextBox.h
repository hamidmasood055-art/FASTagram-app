#ifndef TEXTBOX_H
#define TEXTBOX_H

#include <string>
#include "core/TextLayout.h"
#include "ui/widgets/Widget.h"

// A one-line text field: click to focus, type, Backspace (hold to repeat),
// Ctrl+V to paste, Enter to submit. Password fields show stars.
// Most boxes take the keyboard's ordinary characters only; a caption box allows every
// character (allowUnicode): Urdu and emoji are then shown by a TextLayout (B3, B4).
class TextBox : public Widget {
private:
    std::string text;
    std::string placeholder;
    int maxLength;
    bool password;
    bool focused;
    bool submitted;
    bool changed;
    float caretTime;
    float backspaceHeld;
    bool unicode;        // any character may be typed; text is UTF-8 and lengths count characters
    TextLayout shown;    // how that text looks (only for unicode boxes)

    static const int PADDING = 12;

    // The default font has ASCII only; a unicode box takes every visible character.
    bool isTypeable(int c) const { return (c >= 32 && c <= 126) || (unicode && c >= 160 && c <= 0x10FFFF); }

    void refresh() {
        if (unicode) shown.setPlain(text);
    }

    void removeLast() {
        if (text.empty()) return;
        int last = (int)text.length() - 1;
        while (last > 0 && ((unsigned char)text[last] & 0xC0) == 0x80) last--;   // back to the character's first byte
        text.erase(last);
        changed = true;
        refresh();
    }

    void append(int c) {
        if (!isTypeable(c) || length() >= maxLength) return;
        int bytes = 0;
        const char* utf8 = CodepointToUTF8(c, &bytes);
        text.append(utf8, bytes);
        changed = true;
        refresh();
    }

    // A unicode box: the text through its layout, cut off at the box's edges so the end
    // (where the typing happens) is always seen. Urdu starts at the right edge.
    void drawUnicode(Color color) const {
        Rectangle inner = { bounds.x + PADDING - 4.0f, bounds.y + 2.0f, bounds.width - 2 * PADDING + 8.0f, bounds.height - 4.0f };
        float room = bounds.width - 2 * PADDING - 4.0f;
        int fontSize = Theme::FONT_NORMAL;
        float height = shown.layout(0, 0, 100000.0f, fontSize, BLANK, BLANK, false) - 6.0f;
        if (height > bounds.height) {   // Urdu needs a tall line: smaller letters, so they fit the box
            fontSize = Theme::FONT_SMALL;
            height = shown.layout(0, 0, 100000.0f, fontSize, BLANK, BLANK, false) - 6.0f;
        }
        float wide = shown.oneLineWidth(fontSize);
        float over = wide > room ? wide - room : 0.0f;
        bool right = shown.isRightToLeft();
        float left = right ? bounds.x + bounds.width - PADDING - wide + over : bounds.x + PADDING - over;
        Rectangle visible = clipped ? GetCollisionRec(inner, clip) : inner;   // raylib clipping does not nest
        BeginScissorMode((int)visible.x, (int)visible.y, (int)visible.width, (int)visible.height);
        shown.layout(left, bounds.y + (bounds.height - height) / 2.0f, wide + 1.0f, fontSize, color, color, true);
        if (focused && ((int)(caretTime * 2.0f)) % 2 == 0)
            DrawRectangle((int)(right ? left - 3.0f : left + wide + 1.0f), (int)(bounds.y + (bounds.height - fontSize) / 2.0f) - 2, 2,
                          fontSize + 4, Theme::get().getText());
        if (clipped) BeginScissorMode((int)clip.x, (int)clip.y, (int)clip.width, (int)clip.height);
        else EndScissorMode();
    }

    std::string starredText() const { return password ? std::string(text.length(), '*') : text; }

protected:
    int cursorShape() const override { return MOUSE_CURSOR_IBEAM; }

    void drawWidget() const override {
        const Theme& theme = Theme::get();
        DrawRectangleRounded(bounds, 0.25f, 8, theme.getSurface());
        DrawRectangleRoundedLinesEx(bounds, 0.25f, 8, focused ? 2.0f : 1.0f, focused ? theme.getAccent() : theme.getBorder());

        int fontSize = Theme::FONT_NORMAL;
        int x = (int)bounds.x + PADDING;
        int y = (int)(bounds.y + (bounds.height - fontSize) / 2.0f);
        int room = (int)bounds.width - 2 * PADDING;

        if (unicode && !text.empty()) {
            drawUnicode(enabled ? theme.getText() : theme.getMutedText());
            return;
        }
        if (text.empty()) {
            DrawText(placeholder.c_str(), x, y, fontSize, theme.getMutedText());
        } else {
            // Long text: show the end, where the typing happens.
            std::string visible = starredText();
            int start = 0;
            while (start < (int)visible.length() && MeasureText(visible.substr(start).c_str(), fontSize) > room - 4) start++;
            DrawText(visible.substr(start).c_str(), x, y, fontSize, enabled ? theme.getText() : theme.getMutedText());
        }

        if (focused && ((int)(caretTime * 2.0f)) % 2 == 0) {
            std::string visible = starredText();
            int start = 0;
            while (start < (int)visible.length() && MeasureText(visible.substr(start).c_str(), fontSize) > room - 4) start++;
            int caretX = x + MeasureText(visible.substr(start).c_str(), fontSize) + 1;
            DrawRectangle(caretX, y - 2, 2, fontSize + 4, theme.getText());
        }
    }

public:
    explicit TextBox(const std::string& hint = "", int maximum = 100, bool hidden = false)
        : placeholder(hint), maxLength(maximum), password(hidden), focused(false), submitted(false),
          changed(false), caretTime(0.0f), backspaceHeld(0.0f), unicode(false) {}

    TextBox& allowUnicode() { unicode = true; return *this; }
    TextBox& setText(const std::string& value) {
        text = unicode ? value : value.substr(0, maxLength);   // a unicode text was checked by its post
        refresh();
        return *this;
    }
    TextBox& setPlaceholder(const std::string& hint) { placeholder = hint; return *this; }
    TextBox& setFocused(bool on) { focused = on && enabled; caretTime = 0.0f; return *this; }
    TextBox& clear() { text = ""; refresh(); return *this; }

    // Tab / Shift+Tab: move the focus to the next / previous box of a form.
    static void handleTab(TextBox* boxes[], int count) {
        if (count <= 0 || !IsKeyPressed(KEY_TAB)) return;
        bool backwards = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        int focusedIndex = -1;
        for (int i = 0; i < count; i++)
            if (boxes[i]->isFocused()) focusedIndex = i;
        int next = 0;
        if (focusedIndex >= 0) next = backwards ? (focusedIndex + count - 1) % count : (focusedIndex + 1) % count;
        for (int i = 0; i < count; i++) boxes[i]->setFocused(i == next);
    }

    const std::string& getText() const { return text; }
    int length() const { return unicode ? GetCodepointCount(text.c_str()) : (int)text.length(); }   // in characters
    bool isFocused() const { return focused; }
    bool wasSubmitted() const { return submitted; }   // Enter pressed this frame
    bool wasChanged() const { return changed; }       // text changed this frame

    void update() override {
        Widget::update();
        submitted = false;
        changed = false;
        if (!enabled) { focused = false; return; }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            focused = hitTest(GetMousePosition());
            caretTime = 0.0f;
        }
        if (!focused) return;

        caretTime += GetFrameTime();
        int c = GetCharPressed();
        while (c > 0) {
            append(c);
            c = GetCharPressed();
        }

        bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        if (ctrl && IsKeyPressed(KEY_V)) {
            const char* clipboard = GetClipboardText();
            int i = 0;
            while (clipboard != nullptr && clipboard[i] != '\0') {
                int bytes = 1;
                append(GetCodepointNext(clipboard + i, &bytes));
                i += bytes;
            }
        }

        if (IsKeyPressed(KEY_BACKSPACE)) {
            removeLast();
            backspaceHeld = 0.0f;
        } else if (IsKeyDown(KEY_BACKSPACE)) {
            backspaceHeld += GetFrameTime();
            if (backspaceHeld > 0.45f) {   // held: repeat quickly
                removeLast();
                backspaceHeld = 0.41f;
            }
        }
        if (changed) caretTime = 0.0f;
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) submitted = true;
    }
};

#endif
