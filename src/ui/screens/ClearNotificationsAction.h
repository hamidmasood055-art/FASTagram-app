#ifndef CLEARNOTIFICATIONSACTION_H
#define CLEARNOTIFICATIONSACTION_H

#include "core/Action.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// Runs when the user confirms "Clear notifications?" (N2): the signed-in
// account's list is emptied by NotificationManager (other accounts keep theirs).
class ClearNotificationsAction : public Action {
private:
    AppContext& context;

public:
    explicit ClearNotificationsAction(AppContext& appContext) : context(appContext) {}

    void execute() override {
        context.notifications().clearAll(context.session().currentUserId());
        context.screens().showToast("Notifications cleared");
    }

    std::string label() const override { return "Clear notifications"; }
};

#endif
