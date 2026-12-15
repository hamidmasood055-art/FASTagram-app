#ifndef UNSENDMESSAGEACTION_H
#define UNSENDMESSAGEACTION_H

#include <string>
#include "raylib.h"
#include "core/Action.h"
#include "core/AppException.h"
#include "core/ValidationException.h"
#include "models/Message.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// M4: removes your own message, with a take-back: the same kind of action object as the
// undo of a deleted post (I7). execute() takes the message out of its chat (ChatManager
// checks it is yours) and keeps it here; undo() puts it back in its place; commit(), when
// the 5 seconds are over, deletes it for good (and a photo's file if nothing else uses it).
class UnsendMessageAction : public Action {
private:
    AppContext& context;
    int chatId;
    int messageId;
    Message* removed;   // owned while the undo chance lasts
    int senderId;

public:
    UnsendMessageAction(AppContext& appContext, int chat, int message)
        : context(appContext), chatId(chat), messageId(message), removed(nullptr), senderId(0) {}

    UnsendMessageAction(const UnsendMessageAction&) = delete;
    UnsendMessageAction& operator=(const UnsendMessageAction&) = delete;

    ~UnsendMessageAction() { delete removed; }

    void execute() override {
        int me = context.session().currentUserId();
        try {
            removed = context.chats().detachMessage(chatId, messageId, me);
            senderId = me;
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    bool canUndo() const override { return removed != nullptr; }

    void undo() override {
        if (removed == nullptr) return;
        Message* back = removed;
        removed = nullptr;   // ChatManager owns it again (or deletes it if the chat is gone)
        if (context.chats().restoreMessage(back)) context.screens().showToast("Message restored");
    }

    void commit() override {
        if (removed == nullptr) return;
        std::string picture = removed->imageName();
        context.chats().discardMessage(removed, senderId);   // deleted and announced
        removed = nullptr;
        if (picture.empty() || context.posts().usesPicture(picture) || context.chats().usesPicture(picture)) return;
        try {
            context.images().deletePostPicture(picture);
        } catch (const AppException& e) {
            TraceLog(LOG_WARNING, "FASTagram: %s", e.what());   // a leftover file does no harm
        }
    }

    std::string label() const override { return "Message unsent"; }   // shown on the undo bar
};

#endif
