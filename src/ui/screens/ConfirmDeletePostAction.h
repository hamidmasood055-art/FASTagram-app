#ifndef CONFIRMDELETEPOSTACTION_H
#define CONFIRMDELETEPOSTACTION_H

#include <string>
#include "core/Action.h"
#include "ui/screens/DeletePostAction.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// I6 menu item: asks "Delete post?" and, if confirmed, runs the undoable DeletePostAction (P5, I7)
// without closing the screen underneath. PostMenu adds it only when PostManager::canDelete says yes.
class ConfirmDeletePostAction : public Action {
private:
    AppContext& context;
    int postId;

public:
    ConfirmDeletePostAction(AppContext& appContext, int id) : context(appContext), postId(id) {}

    void execute() override {
        context.screens().ask("Delete post?", "This post will be removed for everyone. You can undo it for 5 seconds.",
                              "Delete", new DeletePostAction(context, postId, false));
    }

    std::string label() const override { return "Delete post"; }
};

#endif
