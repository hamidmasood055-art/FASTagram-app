#ifndef CHATLIST_H
#define CHATLIST_H

#include "raylib.h"
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/TextureSource.h"
#include "core/Time.h"
#include "models/Chat.h"
#include "services/ChatManager.h"
#include "services/UserManager.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Widget.h"

// The chat list (M1): one row per chat, most recent first. Each row is drawn by the
// chat itself (Chat::draw: name, summary line, time, unread count); this widget only
// places the rows and scrolls. After update(), clickedId() is the chat clicked (0 = none).
class ChatList : public Widget {
private:
    ScrollView scroll;
    IdList ids;                       // the chats shown (a copy)
    const ChatManager* chats;         // not owned
    const UserManager* users;         // not owned (names and avatars)
    const TextureSource* textures;    // not owned (avatar pictures); may be nullptr
    int viewerId;
    int clicked;

    Rectangle rowRect(int index) const {
        return Rectangle{ bounds.x, bounds.y + index * Chat::ROW - scroll.getOffset(), bounds.width, (float)Chat::ROW };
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
        if (chats == nullptr || users == nullptr) return;
        scroll.begin();
        Time now = Time::now();
        int hovered = rowAt(GetMousePosition());
        for (int i = 0; i < ids.size(); i++) {
            Rectangle row = rowRect(i);
            if (row.y + row.height < bounds.y || row.y > bounds.y + bounds.height) continue;   // only rows that can be seen
            const Chat* chat = chats->findChat(ids[i]);
            if (chat == nullptr) continue;
            if (i == hovered) DrawRectangleRec(row, Fade(Theme::get().getAccent(), 0.06f));
            chat->draw(DrawContext(row, viewerId, now, *users, textures));
        }
        scroll.end();
        scroll.draw();
    }

public:
    ChatList() : chats(nullptr), users(nullptr), textures(nullptr), viewerId(0), clicked(0) {}

    // Set every frame: the list may change while it is shown.
    ChatList& show(const IdList& chatIds, const ChatManager& chatManager, const UserManager& people,
                   const TextureSource* pictures, int viewer) {
        ids = chatIds;
        chats = &chatManager;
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
        scroll.setContentHeight((float)(ids.size() * Chat::ROW));
        scroll.update();
        clicked = 0;
        if (!enabled || !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
        int index = rowAt(GetMousePosition());
        if (index >= 0) clicked = ids[index];
    }
};

#endif
