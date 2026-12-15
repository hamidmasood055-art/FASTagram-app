#ifndef POSTMENU_H
#define POSTMENU_H

#include "raylib.h"
#include "core/Action.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ConfirmDeletePostAction.h"
#include "ui/screens/EditCaptionAction.h"
#include "ui/screens/OpenPostAction.h"
#include "ui/screens/ReportPostAction.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/ContextMenu.h"

// I6: builds the right-click menu of one post. Each item is a small Action object,
// chosen by asking the managers' own permission functions (PostManager::canEdit /
// canDelete, ReportManager::canReport); the ContextMenu then shows exactly these and
// never checks anything itself, so the same menu serves every account. Screens with
// post cards or tiles call open() when their FeedView or ImageGrid reports a right-click.
class PostMenu {
public:
    static void open(AppContext& context, int postId, Vector2 at) {
        const Post* post = context.posts().findById(postId);
        const Account* me = context.users().findById(context.session().currentUserId());
        if (post == nullptr || me == nullptr) return;
        Action* actions[ContextMenu::MAX_ITEMS];
        int count = 0;
        actions[count++] = new OpenPostAction(context, postId);
        if (context.posts().canEdit(*me, *post)) actions[count++] = new EditCaptionAction(context, postId);
        if (context.posts().canDelete(*me, *post)) actions[count++] = new ConfirmDeletePostAction(context, postId);
        if (context.reports().canReport(me->getId(), postId)) actions[count++] = new ReportPostAction(context, postId);
        context.screens().openMenu(at, actions, count);   // the menu owns them now
    }
};

#endif
