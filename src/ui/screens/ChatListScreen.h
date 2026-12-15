#ifndef CHATLISTSCREEN_H
#define CHATLISTSCREEN_H

#include <string>
#include "ui/screens/ChatScreen.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ChatList.h"
#include "ui/widgets/Label.h"

// The chat list (M1), opened by the paper plane on Home: one row per chat, most
// recent first, each drawn by the chat itself. Looking at the list counts as the
// messages reaching you (M3: Delivered). A row opens the chat. A new chat is
// started with Message on someone's profile.
// One class, two lists (M5): the chats, and the message requests (chats from people
// you do not follow that you have not answered). Which chat goes where is ChatManager's
// one rule (isRequest); the chats list has a "Message requests (n)" button on top.
class ChatListScreen : public Screen {
private:
    bool requests;       // true: the message requests list
    ChatList list;
    Button requestsButton;
    int waiting;         // message requests (shown on the button)

    static const int TOP = 56;

public:
    ChatListScreen(AppContext& appContext, bool showRequests = false)
        : Screen(appContext), requests(showRequests), requestsButton("", BUTTON_SECONDARY), waiting(0) {
        requestsButton.setTooltip("Messages from people you do not follow");
    }

    std::string title() const override { return requests ? "Message requests" : "Messages"; }

    void update(Rectangle area) override {
        int me = context.session().currentUserId();
        context.chats().deliverTo(me);
        waiting = requests ? 0 : context.chats().requestsFor(me).size();
        float top = area.y;
        if (waiting > 0) {
            requestsButton.setLabel("Message requests (" + std::to_string(waiting) + ")");
            requestsButton.setBounds(Rectangle{ area.x + 16.0f, area.y + 8.0f, area.width - 32.0f, 40.0f });
            requestsButton.update();
            top += TOP;
        }
        list.setBounds(Rectangle{ area.x, top, area.width, area.y + area.height - top });
        IdList shown = requests ? context.chats().requestsFor(me) : context.chats().chatsFor(me);
        list.show(shown, context.chats(), context.users(), &context.images(), me).update();
        if (list.clickedId() != 0) context.screens().push(new ChatScreen(context, list.clickedId()));
        else if (waiting > 0 && requestsButton.wasClicked()) context.screens().push(new ChatListScreen(context, true));
    }

    void draw(Rectangle area) const override {
        if (waiting > 0) requestsButton.draw();
        if (list.size() == 0) {
            const char* empty = requests ? "No message requests."
                                         : "No chats yet. Open someone's profile and press Message. "
                                           "Practice Partner (@fastbot) always answers.";
            Label::drawWrapped(empty, (int)area.x + 24, (int)area.y + 24 + (waiting > 0 ? TOP : 0), (int)area.width - 48,
                               Theme::FONT_NORMAL, Theme::get().getMutedText());
        }
        list.draw();
    }
};

#endif
