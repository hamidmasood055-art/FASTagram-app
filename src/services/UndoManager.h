#ifndef UNDOMANAGER_H
#define UNDOMANAGER_H

#include <string>
#include "core/Action.h"

// Keeps the last action that can be taken back (I7), for 5 seconds.
// Undo within that time runs its undo(); after it, or when a newer action
// arrives, or when the program closes, the action is committed (made final).
// The time is passed in (raylib GetTime() in the app), so this class never reads a clock itself.
class UndoManager {
private:
    Action* pending;   // owned; nullptr when there is nothing to undo
    double deadline;   // the time when the undo chance ends

public:
    static constexpr double UNDO_SECONDS = 5.0;

    UndoManager() : pending(nullptr), deadline(0.0) {}

    UndoManager(const UndoManager&) = delete;
    UndoManager& operator=(const UndoManager&) = delete;

    // Not committed here: this may run after the window is gone. Deleting the action
    // only frees memory (commitNow() is called at the proper time before that).
    ~UndoManager() { delete pending; }

    // Takes ownership of an action that has just run. An older one is made final first.
    void remember(Action* action, double now) {
        commitNow();
        pending = action;
        deadline = now + UNDO_SECONDS;
    }

    bool canUndo() const { return pending != nullptr; }
    std::string label() const { return pending == nullptr ? std::string("") : pending->label(); }

    // 1 just after the action, 0 when the time is over (for the shrinking line).
    float fractionLeft(double now) const {
        if (pending == nullptr) return 0.0f;
        double left = (deadline - now) / UNDO_SECONDS;
        if (left < 0.0) return 0.0f;
        return left > 1.0 ? 1.0f : (float)left;
    }

    // Call every frame: commits the action once its time is over.
    void update(double now) {
        if (pending != nullptr && now >= deadline) commitNow();
    }

    void undo() {
        if (pending == nullptr) return;
        Action* action = pending;   // cleared first, so the action may safely remember a new one
        pending = nullptr;
        action->undo();
        delete action;
    }

    void commitNow() {
        if (pending == nullptr) return;
        Action* action = pending;
        pending = nullptr;
        action->commit();
        delete action;
    }
};

#endif
