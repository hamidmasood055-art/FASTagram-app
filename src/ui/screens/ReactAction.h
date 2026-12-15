#ifndef REACTACTION_H
#define REACTACTION_H

#include <string>
#include "core/Action.h"
#include "core/ValidationException.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// M4: a heart on a message (or taking yours away), with a take-back: the same kind of
// action object as the undo of I7. execute() toggles it through ChatManager; undo()
// toggles it back; commit() has nothing left to do.
class ReactAction : public Action {
private:
    AppContext& context;
    int chatId;
    int messageId;
    bool done;      // execute() worked, so undo() may toggle back
    bool added;     // the heart is there after execute()

public:
    ReactAction(AppContext& appContext, int chat, int message)
        : context(appContext), chatId(chat), messageId(message), done(false), added(false) {}

    void execute() override {
        try {
            added = context.chats().toggleReaction(chatId, messageId, context.session().currentUserId());
            done = true;
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    bool canUndo() const override { return done; }

    void undo() override {
        if (!done) return;
        done = false;
        try {
            context.chats().toggleReaction(chatId, messageId, context.session().currentUserId());
        } catch (const ValidationException&) {
            // the message or the chat is gone: nothing to take back
        }
    }

    void commit() override { done = false; }

    std::string label() const override { return added ? "Reacted" : "Reaction removed"; }
};

#endif
