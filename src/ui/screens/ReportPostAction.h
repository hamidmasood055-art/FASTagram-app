#ifndef REPORTPOSTACTION_H
#define REPORTPOSTACTION_H

#include <string>
#include "core/Action.h"
#include "ui/screens/ReportScreen.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// I6 menu item: opens Report post (I5). PostMenu adds it only when ReportManager::canReport says yes.
class ReportPostAction : public Action {
private:
    AppContext& context;
    int postId;

public:
    ReportPostAction(AppContext& appContext, int id) : context(appContext), postId(id) {}

    void execute() override {
        context.screens().push(new ReportScreen(context, postId));
    }

    std::string label() const override { return "Report post"; }
};

#endif
