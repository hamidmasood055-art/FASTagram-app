#ifndef DELETECOMMENTACTION_H
#define DELETECOMMENTACTION_H

#include "core/Action.h"
#include "core/ValidationException.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// Runs when the user confirms "Delete comment?" (I2). PostManager checks the
// permission again (the comment's author, the post's author or an Admin).
class DeleteCommentAction : public Action {
private:
    AppContext& context;
    int postId;
    int commentId;

public:
    DeleteCommentAction(AppContext& appContext, int post, int comment)
        : context(appContext), postId(post), commentId(comment) {}

    void execute() override {
        const Account* me = context.users().findById(context.session().currentUserId());
        if (me == nullptr) return;
        try {
            context.posts().deleteComment(postId, commentId, *me);
            context.screens().showToast("Comment deleted");
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    std::string label() const override { return "Delete comment"; }
};

#endif
