#ifndef MODAL_H
#define MODAL_H

#include <string>
#include "core/Action.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"

// The one dialog class of the program (T4): a message with OK, or an
// "Are you sure?" question whose confirm button runs an Action.
// While it is open nothing behind it reacts. Esc cancels, Enter confirms.
// An action that can still be undone after it ran (deleting a post, I7) is
// not deleted here: takeUndoable() hands it on to the UndoManager.
class Modal {
private:
    bool open;
    std::string title;
    std::string message;
    bool asking;          // true: Confirm + Cancel; false: OK only
    Action* onConfirm;    // owned: deleted after it runs or when the dialog closes
    Action* undoable;     // owned: ran and can still be undone, waiting for takeUndoable()
    Button confirmButton;
    Button cancelButton;
    Rectangle card;

    static const int PADDING = 20;
    static const int BUTTON_HEIGHT = 42;

    void forgetAction() {
        delete onConfirm;
        onConfirm = nullptr;
    }

    void confirm() {
        Action* action = onConfirm;   // take it first: the action may open another dialog
        onConfirm = nullptr;
        open = false;
        if (action == nullptr) return;
        action->execute();
        if (action->canUndo()) {
            delete undoable;   // never left waiting: taken in the same frame
            undoable = action;
        } else {
            delete action;
        }
    }

public:
    Modal() : open(false), asking(false), onConfirm(nullptr), undoable(nullptr), confirmButton("OK"),
              cancelButton("Cancel", BUTTON_SECONDARY), card{ 0, 0, 0, 0 } {}

    Modal(const Modal&) = delete;
    Modal& operator=(const Modal&) = delete;
    ~Modal() {
        forgetAction();
        delete undoable;
    }

    bool isOpen() const { return open; }

    // The confirmed action that can still be undone, once; nullptr if none. The caller owns it.
    Action* takeUndoable() {
        Action* action = undoable;
        undoable = nullptr;
        return action;
    }

    void showMessage(const std::string& heading, const std::string& text) {
        forgetAction();
        title = heading;
        message = text;
        asking = false;
        confirmButton.setLabel("OK");
        open = true;
    }

    // Takes ownership of action; it runs only if the user confirms.
    void ask(const std::string& heading, const std::string& text, const std::string& confirmLabel, Action* action) {
        forgetAction();
        title = heading;
        message = text;
        asking = true;
        confirmButton.setLabel(confirmLabel);
        onConfirm = action;
        open = true;
    }

    void close() {
        forgetAction();
        open = false;
    }

    // Places the card in the middle of the app column (called every frame).
    void layout(Rectangle column) {
        float width = column.width - 2 * 24.0f;
        if (width > 400.0f) width = 400.0f;
        int textWidth = (int)width - 2 * PADDING;
        float height = (float)(PADDING + Theme::FONT_NORMAL + 12
                               + Label::measureWrapped(message, textWidth, Theme::FONT_SMALL)
                               + 16 + BUTTON_HEIGHT + PADDING);
        card = Rectangle{ column.x + (column.width - width) / 2.0f, column.y + (column.height - height) / 2.0f, width, height };

        float buttonY = card.y + card.height - PADDING - BUTTON_HEIGHT;
        float inner = card.width - 2 * PADDING;
        if (asking) {
            float half = (inner - 12.0f) / 2.0f;
            cancelButton.setBounds(Rectangle{ card.x + PADDING, buttonY, half, (float)BUTTON_HEIGHT });
            confirmButton.setBounds(Rectangle{ card.x + PADDING + half + 12.0f, buttonY, half, (float)BUTTON_HEIGHT });
        } else {
            confirmButton.setBounds(Rectangle{ card.x + PADDING, buttonY, inner, (float)BUTTON_HEIGHT });
        }
    }

    void update() {
        if (!open) return;
        confirmButton.update();
        if (asking) cancelButton.update();

        if (confirmButton.wasClicked() || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) confirm();
        else if ((asking && cancelButton.wasClicked()) || IsKeyPressed(KEY_ESCAPE)) close();
    }

    void draw(Rectangle column) const {
        if (!open) return;
        const Theme& theme = Theme::get();
        DrawRectangleRec(column, Fade(BLACK, 0.45f));
        DrawRectangleRounded(card, 0.08f, 8, theme.getSurface());
        DrawRectangleRoundedLinesEx(card, 0.08f, 8, 1.0f, theme.getBorder());

        int x = (int)card.x + PADDING;
        int width = (int)card.width - 2 * PADDING;
        int y = Label::drawWrapped(title, x, (int)card.y + PADDING, width, Theme::FONT_NORMAL, theme.getText());
        Label::drawWrapped(message, x, y + 6, width, Theme::FONT_SMALL, theme.getMutedText());
        confirmButton.draw();
        if (asking) cancelButton.draw();
    }
};

#endif
