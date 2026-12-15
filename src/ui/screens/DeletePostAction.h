#ifndef DELETEPOSTACTION_H
#define DELETEPOSTACTION_H

#include <string>
#include "raylib.h"
#include "core/Action.h"
#include "core/AppException.h"
#include "core/ValidationException.h"
#include "models/Post.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// Runs when the user confirms "Delete post?" (P5) and can be undone for
// 5 seconds (I7). execute() takes the post out of PostManager (the permission,
// author or Admin, is checked there) and keeps it here, with its comments and likes.
// undo() gives it back. commit(), when the time is over, deletes it for good,
// along with its picture files if no other post uses them, and its video (B1).
class DeletePostAction : public Action {
private:
    AppContext& context;
    int postId;
    Post* removed;   // owned while the undo chance lasts; nullptr before execute and after undo/commit
    int deleterId;   // who deleted it (the signed-in account may change before commit)
    bool closeScreen;   // the post's own screen closes; from a right-click menu (I6) nothing closes

public:
    DeletePostAction(AppContext& appContext, int id, bool closePostScreen = true)
        : context(appContext), postId(id), removed(nullptr), deleterId(0), closeScreen(closePostScreen) {}

    DeletePostAction(const DeletePostAction&) = delete;
    DeletePostAction& operator=(const DeletePostAction&) = delete;

    ~DeletePostAction() { delete removed; }

    void execute() override {
        const Account* me = context.users().findById(context.session().currentUserId());
        if (me == nullptr) return;
        try {
            removed = context.posts().detach(postId, *me);
            deleterId = me->getId();
            if (closeScreen) context.screens().pop();
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    bool canUndo() const override { return removed != nullptr; }

    void undo() override {
        if (removed == nullptr) return;
        try {
            context.posts().restore(removed);
            removed = nullptr;   // PostManager owns it again
            context.screens().showToast("Post restored");
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    void commit() override {
        if (removed == nullptr) return;
        for (int i = 0; i < removed->imageCount(); i++) {
            std::string picture = removed->imageAt(i);
            if (context.posts().usesPicture(picture)) continue;
            try {
                context.images().deletePostPicture(picture);
            } catch (const AppException& e) {
                TraceLog(LOG_WARNING, "FASTagram: %s", e.what());   // a leftover file does no harm
            }
        }
        if (!removed->videoName().empty()) context.videos().deleteVideo(removed->videoName());   // B1: no other post uses it
        context.posts().discard(removed, deleterId);   // deleted and announced
        removed = nullptr;
    }

    std::string label() const override { return "Post deleted"; }   // shown on the undo bar
};

#endif
