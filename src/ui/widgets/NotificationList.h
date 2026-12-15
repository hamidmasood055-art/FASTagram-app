#ifndef NOTIFICATIONLIST_H
#define NOTIFICATIONLIST_H

#include "raylib.h"
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/TextureSource.h"
#include "core/Time.h"
#include "models/Notification.h"
#include "services/NotificationManager.h"
#include "services/UserManager.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Widget.h"

// A scrolling column of notifications (N1). One loop draws every row through the
// notifications' own draw(); this widget never asks which kind a row is. After
// update(), clickedId() is the notification that was clicked (0 = none).
class NotificationList : public Widget {
private:
    ScrollView scroll;
    IdList ids;                               // the rows, newest first (a copy)
    const NotificationManager* manager;       // not owned
    const UserManager* users;                 // not owned (names and avatars)
    const TextureSource* textures;            // not owned (avatar pictures); may be nullptr
    int viewerId;
    int clicked;

    Rectangle rowRect(int index) const {
        return Rectangle{ bounds.x, bounds.y + index * Notification::HEIGHT - scroll.getOffset(), bounds.width,
                          (float)Notification::HEIGHT };
    }

    int rowAt(Vector2 point) const {
        if (!CheckCollisionPointRec(point, bounds)) return -1;
        for (int i = 0; i < ids.size(); i++)
            if (CheckCollisionPointRec(point, rowRect(i))) return i;
        return -1;
    }

protected:
    int cursorShape() const override {
        return rowAt(GetMousePosition()) >= 0 ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT;
    }

    void drawWidget() const override {
        if (manager == nullptr || users == nullptr) return;
        scroll.begin();
        Time now = Time::now();
        for (int i = 0; i < ids.size(); i++) {
            Rectangle row = rowRect(i);
            if (row.y + row.height < bounds.y || row.y > bounds.y + bounds.height) continue;   // only rows that can be seen
            const Notification* notification = manager->findById(ids[i]);
            if (notification != nullptr) notification->draw(DrawContext(row, viewerId, now, *users, textures));
        }
        scroll.end();
        scroll.draw();
    }

public:
    NotificationList() : manager(nullptr), users(nullptr), textures(nullptr), viewerId(0), clicked(0) {}

    // Set every frame: the list may change while it is shown.
    NotificationList& show(const IdList& rows, const NotificationManager& notifications, const UserManager& people,
                           const TextureSource* pictures, int viewer) {
        ids = rows;
        manager = &notifications;
        users = &people;
        textures = pictures;
        viewerId = viewer;
        return *this;
    }

    int size() const { return ids.size(); }
    int clickedId() const { return clicked; }

    void update() override {
        Widget::update();
        scroll.setBounds(bounds);
        scroll.setContentHeight((float)(ids.size() * Notification::HEIGHT));
        scroll.update();
        clicked = 0;
        if (!enabled || !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
        int index = rowAt(GetMousePosition());
        if (index >= 0) clicked = ids[index];
    }
};

#endif
