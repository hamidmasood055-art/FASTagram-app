#ifndef SHORTCUT_H
#define SHORTCUT_H

#include "raylib.h"
#include "core/Action.h"

// A key (optionally with Ctrl) bound to an Action (T3). The same action
// object is also used by a button, so a key and a click do the same thing.
class Shortcut {
private:
    int key;
    bool needsCtrl;
    Action* action;   // not owned: ScreenManager owns its actions

public:
    Shortcut(int keyCode, bool ctrl, Action& boundAction) : key(keyCode), needsCtrl(ctrl), action(&boundAction) {}

    bool isTriggered() const {
        bool ctrlDown = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        return IsKeyPressed(key) && ctrlDown == needsCtrl;
    }

    void run() { action->execute(); }
    std::string label() const { return action->label(); }
};

#endif
