#ifndef NOTIFICATIONSCREEN_H
#define NOTIFICATIONSCREEN_H

#include <string>
#include "core/ContentOpener.h"
#include "core/ValidationException.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/ClearNotificationsAction.h"
#include "ui/screens/PeopleListScreen.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/NotificationList.h"

// Tab 4, screen 09: the signed-in account's notifications, newest first (N1),
// with how many are unread, "Mark all read" and "Clear" (N2). Clicking a row marks
// it read and lets the notification open what it is about: this screen is the
// ContentOpener each notification kind is given, so it never asks which kind it is.
class NotificationScreen : public Screen, public ContentOpener {
private:
    Button markAllButton;
    Button clearButton;
    NotificationList list;
    int unread;

    static const int TOP = 56;

    int me() const { return context.session().currentUserId(); }

public:
    explicit NotificationScreen(AppContext& appContext)
        : Screen(appContext), markAllButton("Mark all read", BUTTON_SECONDARY), clearButton("Clear", BUTTON_SECONDARY), unread(0) {
        markAllButton.setTooltip("Mark every notification as read");
        clearButton.setTooltip("Remove all your notifications");
    }

    std::string title() const override { return "Notifications"; }
    bool hasBack() const override { return false; }

    // ----- ContentOpener: what a notification may open -----
    void openPost(int postId) override {
        if (context.posts().findById(postId) == nullptr) {
            context.screens().showToast("That post no longer exists");
            return;
        }
        context.screens().push(new PostDetailScreen(context, postId));
    }

    void openProfile(int accountId) override { context.requestProfile(accountId); }

    void openFollowRequests() override {
        context.screens().push(new PeopleListScreen(context, me(), PeopleListScreen::PEOPLE_REQUESTS));
    }

    // A story reply (S4): the chat with the person who replied, where the reply is.
    void openChatWith(int accountId) override {
        try {
            context.screens().push(new ChatScreen(context, context.chats().openChat(me(), accountId)));
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    void update(Rectangle area) override {
        NotificationManager& notifications = context.notifications();
        unread = notifications.unreadCount(me());
        markAllButton.setBounds(Rectangle{ area.x + area.width - 236.0f, area.y + 12.0f, 130.0f, 32.0f });
        clearButton.setBounds(Rectangle{ area.x + area.width - 98.0f, area.y + 12.0f, 82.0f, 32.0f });
        IdList rows = notifications.idsFor(me());
        markAllButton.setEnabled(unread > 0);
        clearButton.setEnabled(rows.size() > 0);
        markAllButton.update();
        clearButton.update();
        list.setBounds(Rectangle{ area.x, area.y + TOP, area.width, area.height - TOP });
        list.show(rows, notifications, context.users(), &context.images(), me()).update();

        if (markAllButton.wasClicked()) notifications.markAllRead(me());
        if (clearButton.wasClicked())
            context.screens().ask("Clear notifications?", "All your notifications will be removed.", "Clear",
                                  new ClearNotificationsAction(context));
        if (list.clickedId() != 0) {
            try {
                notifications.markRead(list.clickedId(), me());
                const Notification* clicked = notifications.findById(list.clickedId());
                if (clicked != nullptr) clicked->open(*this);   // each kind knows what it opens
            } catch (const ValidationException& e) {
                context.screens().showToast(e.what());
            }
        }
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        std::string summary = unread == 0 ? std::string("All read") : std::to_string(unread) + " unread";
        DrawText(summary.c_str(), (int)area.x + 16, (int)area.y + 20, Theme::FONT_SMALL, unread == 0 ? theme.getMutedText()
                                                                                                    : theme.getAccent());
        markAllButton.draw();
        clearButton.draw();
        if (list.size() == 0)
            Label::drawWrapped("No notifications yet. Likes, comments, follows and notices will appear here.",
                               (int)area.x + 24, (int)area.y + TOP + 20, (int)area.width - 48, Theme::FONT_NORMAL,
                               theme.getMutedText());
        list.draw();
    }
};

#endif
