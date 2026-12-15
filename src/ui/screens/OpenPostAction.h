#ifndef OPENPOSTACTION_H
#define OPENPOSTACTION_H

#include <string>
#include "core/Action.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// I6 menu item: opens the post's page. Everyone who sees a post may open it.
class OpenPostAction : public Action {
private:
    AppContext& context;
    int postId;

public:
    OpenPostAction(AppContext& appContext, int id) : context(appContext), postId(id) {}

    void execute() override {
        context.screens().push(new PostDetailScreen(context, postId));
    }

    std::string label() const override { return "Open post"; }
};

#endif
