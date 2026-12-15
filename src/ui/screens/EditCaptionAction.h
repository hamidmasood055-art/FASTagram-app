#ifndef EDITCAPTIONACTION_H
#define EDITCAPTIONACTION_H

#include <string>
#include "core/Action.h"
#include "ui/screens/EditCaptionScreen.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// I6 menu item: opens Edit caption. PostMenu adds it only when PostManager::canEdit says yes (P5).
class EditCaptionAction : public Action {
private:
    AppContext& context;
    int postId;

public:
    EditCaptionAction(AppContext& appContext, int id) : context(appContext), postId(id) {}

    void execute() override {
        context.screens().push(new EditCaptionScreen(context, postId));
    }

    std::string label() const override { return "Edit caption"; }
};

#endif
