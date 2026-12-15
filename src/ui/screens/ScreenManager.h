#ifndef SCREENMANAGER_H
#define SCREENMANAGER_H

#include <string>
#include "raylib.h"
#include "core/Action.h"
#include "core/Navigator.h"
#include "services/UndoManager.h"
#include "ui/screens/BackAction.h"
#include "ui/screens/FullscreenAction.h"
#include "ui/screens/LayoutOverlayAction.h"
#include "ui/screens/OpenTabAction.h"
#include "ui/screens/Screen.h"
#include "ui/screens/Shortcut.h"
#include "ui/widgets/BottomBar.h"
#include "ui/widgets/ContextMenu.h"
#include "ui/widgets/Modal.h"
#include "ui/widgets/Toast.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UndoBar.h"
#include "ui/widgets/Widget.h"

// Owns every screen (F3): the five tab screens, which stay alive together,
// and a stack of detail screens pushed on top of them. All of them are
// created with new by their opener, handed over here, and deleted here.
// Removed screens are deleted at the end of update(), never while one of
// them is still running its own update().
// It also owns the feedback shared by every screen: dialog, toast, and the
// undo bar with the UndoManager behind it (I7).
class ScreenManager : public Navigator {
public:
    enum Tab { TAB_HOME, TAB_EXPLORE, TAB_NEW_POST, TAB_NOTIFICATIONS, TAB_PROFILE, TAB_COUNT };
    static const int COLUMN_WIDTH = 480;   // on wide windows the app stays in this centred column

private:
    Screen* tabs[TAB_COUNT];   // owned
    int activeTab;
    Screen** stack;            // owned: detail screens, top = last
    int count;
    int capacity;
    Screen** trash;            // owned: removed this frame, deleted at the end of update()
    int trashCount;
    int trashCapacity;

    TopBar topBar;
    BottomBar bottomBar;
    Modal modal;
    ContextMenu menu;        // the right-click menu (I6)
    Toast toast;
    UndoManager undo;
    UndoBar undoBar;

    BackAction backAction;
    OpenTabAction tabActions[TAB_COUNT];
    FullscreenAction fullscreenAction;
    LayoutOverlayAction overlayAction;
    static const int SHORTCUT_COUNT = 4;
    Shortcut shortcuts[SHORTCUT_COUNT];

    // Returns a bigger copy of a pointer array and deletes the old one.
    static Screen** grown(Screen** old, int used, int& cap) {
        int newCapacity = cap * 2;
        Screen** bigger = new Screen*[newCapacity];
        for (int i = 0; i < used; i++) bigger[i] = old[i];
        delete[] old;
        cap = newCapacity;
        return bigger;
    }

    void throwAway(Screen* screen) {
        if (screen == nullptr) return;
        if (trashCount == trashCapacity) trash = grown(trash, trashCount, trashCapacity);
        trash[trashCount] = screen;
        trashCount++;
    }

    void emptyTrash() {
        for (int i = 0; i < trashCount; i++) delete trash[i];
        trashCount = 0;
    }

    // The undo bar sits just above the bottom bar (or the window's bottom edge).
    Rectangle undoBarArea(const Screen* screen) const {
        Rectangle col = column();
        float bottom = col.y + col.height;
        if (screen != nullptr && screen->showsBottomBar()) bottom -= (float)BottomBar::HEIGHT;
        if (screen != nullptr) bottom -= screen->undoBarInset();   // e.g. above the chat's message box
        return Rectangle{ col.x + 12.0f, bottom - UndoBar::HEIGHT - 12.0f, col.width - 24.0f, (float)UndoBar::HEIGHT };
    }

    // A confirmed dialog action that can still be undone goes to the UndoManager.
    void keepUndoable() {
        Action* done = modal.takeUndoable();
        if (done != nullptr) undo.remember(done, GetTime());
    }

    Rectangle contentArea(const Screen& screen) const {
        Rectangle col = column();
        float top = screen.showsTopBar() ? (float)TopBar::HEIGHT : 0.0f;
        float bottom = screen.showsBottomBar() ? (float)BottomBar::HEIGHT : 0.0f;
        return Rectangle{ col.x, col.y + top, col.width, col.height - top - bottom };
    }

public:
    ScreenManager()
        : activeTab(TAB_HOME), stack(new Screen*[8]), count(0), capacity(8),
          trash(new Screen*[8]), trashCount(0), trashCapacity(8),
          backAction(*this),
          tabActions{ OpenTabAction(*this, TAB_HOME, "Home"), OpenTabAction(*this, TAB_EXPLORE, "Explore"),
                      OpenTabAction(*this, TAB_NEW_POST, "New post"), OpenTabAction(*this, TAB_NOTIFICATIONS, "Notifications"),
                      OpenTabAction(*this, TAB_PROFILE, "Profile") },
          shortcuts{ Shortcut(KEY_ESCAPE, false, backAction), Shortcut(KEY_N, true, tabActions[TAB_NEW_POST]),
                     Shortcut(KEY_F11, false, fullscreenAction), Shortcut(KEY_F1, false, overlayAction) } {
        for (int i = 0; i < TAB_COUNT; i++) tabs[i] = nullptr;
    }

    ScreenManager(const ScreenManager&) = delete;
    ScreenManager& operator=(const ScreenManager&) = delete;

    ~ScreenManager() {
        for (int i = 0; i < count; i++) delete stack[i];
        for (int i = 0; i < TAB_COUNT; i++) delete tabs[i];
        emptyTrash();
        delete[] stack;
        delete[] trash;
    }

    // The centred app column inside the window.
    static Rectangle column() {
        float width = (float)GetScreenWidth();
        if (width > COLUMN_WIDTH) width = COLUMN_WIDTH;
        return Rectangle{ ((float)GetScreenWidth() - width) / 2.0f, 0.0f, width, (float)GetScreenHeight() };
    }

    // ----- building the screen set -----

    // Takes ownership of five new tab screens and shows Home.
    // (A waiting undo is made final first: it belonged to the account that was signed in.)
    void showMainWindow(Screen* home, Screen* explore, Screen* newPost, Screen* notifications, Screen* profile) {
        undo.commitNow();
        menu.close();
        popAll();
        Screen* fresh[TAB_COUNT] = { home, explore, newPost, notifications, profile };
        for (int i = 0; i < TAB_COUNT; i++) {
            throwAway(tabs[i]);
            tabs[i] = fresh[i];
        }
        activeTab = TAB_HOME;
        tabs[activeTab]->onShow();
        bottomBar.recount();   // F6: another account may be signed in now
    }

    // Removes every screen and shows just this one (the login screen).
    void showOnly(Screen* screen) {
        undo.commitNow();
        menu.close();
        popAll();
        for (int i = 0; i < TAB_COUNT; i++) {
            throwAway(tabs[i]);
            tabs[i] = nullptr;
        }
        push(screen);
    }

    // Deletes every screen now (at shutdown, while the window still exists).
    // A waiting undo is made final here too, while picture textures can still be freed.
    void closeAll() {
        undo.commitNow();
        menu.close();
        popAll();
        for (int i = 0; i < TAB_COUNT; i++) {
            throwAway(tabs[i]);
            tabs[i] = nullptr;
        }
        emptyTrash();
    }

    // Takes ownership of a new detail screen.
    void push(Screen* screen) {
        if (count == capacity) stack = grown(stack, count, capacity);
        stack[count] = screen;
        count++;
        screen->onShow();
    }

    void pop() {
        if (count == 0) return;
        count--;
        throwAway(stack[count]);
        Screen* below = currentScreen();
        if (below != nullptr) below->onShow();
    }

    void popAll() {
        while (count > 0) {
            count--;
            throwAway(stack[count]);
        }
    }

    // nullptr only before the first screen is shown.
    Screen* currentScreen() const {
        if (count > 0) return stack[count - 1];
        return tabs[activeTab];
    }

    int getActiveTab() const { return activeTab; }
    int stackSize() const { return count; }

    // ----- Navigator -----

    void goBack() override {
        Screen* screen = currentScreen();
        if (count > 0 && screen != nullptr && screen->hasBack()) pop();
    }

    void openTab(int tabIndex) override {
        if (tabIndex < 0 || tabIndex >= TAB_COUNT || tabs[tabIndex] == nullptr) return;
        popAll();
        activeTab = tabIndex;
        tabs[activeTab]->onShow();
    }

    // ----- feedback shared by the whole program (T4) -----

    void showToast(const std::string& text) { toast.show(text); }

    void showMessage(const std::string& title, const std::string& text) {
        modal.showMessage(title, text);
        modal.layout(column());
    }

    // Takes ownership of action; it runs only if the user confirms.
    void ask(const std::string& title, const std::string& text, const std::string& confirmLabel, Action* action) {
        modal.ask(title, text, confirmLabel, action);
        modal.layout(column());
    }

    // Runs an action at once (no dialog) and, if it can be taken back, gives it to the
    // UndoManager like a confirmed dialog does (M4: unsend and react). Takes ownership.
    void runUndoable(Action* action) {
        if (action == nullptr) return;
        action->execute();
        if (action->canUndo()) undo.remember(action, GetTime());
        else delete action;
    }

    bool isModalOpen() const { return modal.isOpen(); }

    // I6: opens the right-click menu at a point with these actions (it owns them now).
    void openMenu(Vector2 at, Action** actions, int total) { menu.show(at, actions, total); }
    bool isMenuOpen() const { return menu.isOpen(); }
    const ContextMenu& getMenu() const { return menu; }
    const Toast& getToast() const { return toast; }

    // F6: the bottom bar hears the EventBus itself; Application subscribes it and tells it whom to count for.
    EventListener& unreadListener() { return bottomBar; }
    void watchUnread(const NotificationManager& notifications, const Session& session, const Config* config = nullptr) {
        bottomBar.watchUnread(notifications, session, config);
    }
    int unreadBadge() const { return bottomBar.getBadge(); }

    // ----- each frame -----

    void update() {
        Rectangle col = column();
        toast.update();
        undo.update(GetTime());         // the undo chance ends after 5 seconds, even behind a dialog
        modal.layout(col);
        if (modal.isOpen()) {           // a dialog blocks everything behind it
            modal.update();
            keepUndoable();
            emptyTrash();
            return;
        }

        if (menu.isOpen()) {            // the right-click menu also blocks what is behind it
            menu.update(col);
            emptyTrash();
            return;
        }

        Screen* screen = currentScreen();
        if (screen != nullptr && screen->showsTopBar()) {
            topBar.update(col, screen->title(), screen->hasBack() && count > 0);
            if (topBar.wasBackClicked()) backAction.execute();
        }
        if (screen != nullptr && screen->showsBottomBar()) {
            bottomBar.update(col, activeTab);
            if (bottomBar.clickedTab() >= 0) tabActions[bottomBar.clickedTab()].execute();
        }
        for (int i = 0; i < SHORTCUT_COUNT; i++)
            if (shortcuts[i].isTriggered()) shortcuts[i].run();

        screen = currentScreen();       // navigation above may have changed it
        bool mouseOnBar = false;
        if (undo.canUndo()) {
            undoBar.setBounds(undoBarArea(screen));
            undoBar.show(undo.label(), undo.fractionLeft(GetTime())).update();
            mouseOnBar = undoBar.isHovered();
            if (undoBar.wasUndoClicked()) undo.undo();
        }
        // The bar lies on top of the screen, so the screen does not react under it.
        if (screen != nullptr && !mouseOnBar) screen->update(contentArea(*screen));
        emptyTrash();
    }

    void draw() const {
        const Theme& theme = Theme::get();
        Rectangle col = column();
        DrawRectangleRec(col, theme.getBackground());

        Screen* screen = currentScreen();
        float toastBottom = col.y + col.height;
        if (screen != nullptr) {
            Rectangle area = contentArea(*screen);
            screen->draw(area);
            if (screen->showsTopBar()) topBar.draw();
            if (screen->showsBottomBar()) {
                bottomBar.draw();
                toastBottom = bottomBar.getTop();
            }
            if (Widget::isLayoutOverlayOn()) DrawRectangleLinesEx(area, 2.0f, ORANGE);
        }
        if (undo.canUndo()) {
            undoBar.draw();
            toastBottom = undoBar.getBounds().y;
        }
        toast.draw(col, toastBottom);
        menu.draw();
        modal.draw(col);
    }
};

#endif
