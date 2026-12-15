#ifndef BLOCKACTION_H
#define BLOCKACTION_H

#include <string>
#include "core/Action.h"
#include "core/ValidationException.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// Runs when the user confirms "Block @name?" (R4). UserManager ends any follow
// between the two, both ways, and from then on they vanish from each other's
// feeds, explore, profiles, people lists and comments.
class BlockAction : public Action {
private:
    AppContext& context;
    int targetId;

public:
    BlockAction(AppContext& appContext, int target) : context(appContext), targetId(target) {}

    void execute() override {
        try {
            std::string name = context.users().nameOf(targetId);
            context.users().block(context.session().currentUserId(), targetId);
            context.screens().showToast("Blocked @" + name);
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    std::string label() const override { return "Block"; }
};

#endif
