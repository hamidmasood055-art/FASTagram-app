#ifndef LOGOUTACTION_H
#define LOGOUTACTION_H

#include "core/Action.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// Runs when the user confirms "Log out?". If another account is still open
// in this session, that one takes over; otherwise the login screen returns.
class LogOutAction : public Action {
private:
    AppContext& context;

public:
    explicit LogOutAction(AppContext& appContext) : context(appContext) {}

    void execute() override {
        context.session().logOut();
        if (context.session().isLoggedIn()) {
            const Account* next = context.users().findById(context.session().currentUserId());
            context.requestMainWindow();
            if (next != nullptr) context.screens().showToast("Switched to @" + next->getUsername());
        } else {
            context.requestLogin();
        }
    }

    std::string label() const override { return "Log out"; }
};

#endif
