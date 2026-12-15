#ifndef BOTTOMBAR_H
#define BOTTOMBAR_H

#include "core/Config.h"
#include "core/Event.h"
#include "core/Time.h"
#include "core/EventListener.h"
#include "core/Session.h"
#include "services/NotificationManager.h"
#include "ui/widgets/IconButton.h"

// The five-tab bar at the bottom of the main window:
// Home, Explore, New post, Notifications, Profile.
// F6: the bell carries the signed-in person's unread count. The bar is an
// EventListener: it counts again only when it hears that the notification list
// changed (or when another account signs in), never on every frame.
// X9: during calm mode's quiet hours the bell shows no number (the count is kept and comes
// back when the quiet hours end); it asks the QuietHours rule from the settings.
class BottomBar : public EventListener {
public:
    static const int HEIGHT = 60;
    static const int TAB_COUNT = 5;
    static const int BELL = 3;   // the Notifications tab

private:
    IconButton buttons[TAB_COUNT];
    Rectangle bounds;
    int clicked;
    const NotificationManager* notifications;   // not owned; nullptr until watchUnread()
    const Session* session;                     // not owned: who is signed in
    const Config* config;                       // not owned: calm mode's quiet hours (may be nullptr)
    int unread;                                 // the last count asked of the manager

    bool isQuiet() const {
        return config != nullptr && config->isQuietHoursOn() && config->quietHours().contains(Time::now());
    }

    void showBadge() { buttons[BELL].setBadge(isQuiet() ? 0 : unread); }

public:
    BottomBar()
        : buttons{ IconButton(ICON_HOME), IconButton(ICON_SEARCH), IconButton(ICON_PLUS),
                   IconButton(ICON_BELL), IconButton(ICON_USER) },
          bounds{ 0, 0, 0, 0 }, clicked(-1), notifications(nullptr), session(nullptr), config(nullptr), unread(0) {
        buttons[0].setTooltip("Home");
        buttons[1].setTooltip("Explore");
        buttons[2].setTooltip("New post (Ctrl+N)");
        buttons[3].setTooltip("Notifications");
        buttons[4].setTooltip("Profile");
    }

    float getTop() const { return bounds.y; }

    BottomBar(const BottomBar&) = delete;
    BottomBar& operator=(const BottomBar&) = delete;

    // F6: from now on the bell shows the unread count of whoever `who` says is signed in.
    // settings (may be nullptr): its quiet hours hide the number (X9).
    void watchUnread(const NotificationManager& source, const Session& who, const Config* settings = nullptr) {
        notifications = &source;
        session = &who;
        config = settings;
        recount();
    }

    // Asks the manager once (the count is kept there, N2): when the list changed or the account did.
    void recount() {
        if (notifications != nullptr && session != nullptr) unread = notifications->unreadCount(session->currentUserId());
        showBadge();
    }

    void onEvent(const Event& event) override {
        if (event.getKind() == EVENT_NOTIFICATIONS_CHANGED) recount();
    }

    int getBadge() const { return buttons[BELL].getBadge(); }

    void update(Rectangle column, int activeTab) {
        bounds = Rectangle{ column.x, column.y + column.height - HEIGHT, column.width, (float)HEIGHT };
        float slot = bounds.width / TAB_COUNT;
        clicked = -1;
        showBadge();   // quiet hours may have started or ended (one comparison a frame)
        for (int i = 0; i < TAB_COUNT; i++) {
            buttons[i].setBounds(Rectangle{ bounds.x + i * slot + (slot - 48.0f) / 2.0f, bounds.y + 6.0f, 48.0f, 48.0f });
            buttons[i].setActive(i == activeTab);
            buttons[i].update();
            if (buttons[i].wasClicked()) clicked = i;
        }
    }

    int clickedTab() const { return clicked; }   // -1 when none

    void draw() const {
        const Theme& theme = Theme::get();
        DrawRectangleRec(bounds, theme.getSurface());
        DrawLineEx(Vector2{ bounds.x, bounds.y }, Vector2{ bounds.x + bounds.width, bounds.y }, 1.0f, theme.getBorder());
        for (int i = 0; i < TAB_COUNT; i++) buttons[i].draw();
    }
};

#endif
