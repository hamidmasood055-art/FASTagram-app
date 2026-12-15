#ifndef MESSAGELIST_H
#define MESSAGELIST_H

#include <string>
#include "raylib.h"
#include "core/DrawContext.h"
#include "core/PostLookup.h"
#include "core/TextToken.h"
#include "core/TextureSource.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/Chat.h"
#include "models/Message.h"
#include "services/UserManager.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Widget.h"

// The bubbles of one chat (M2), oldest at the top. One loop draws every message
// through the family's shared draw(); this widget never asks which kind a message
// is. Under the newest message the viewer sent, its delivery state writes its own
// word ("Sent", "Delivered", "Seen": M3). It stays at the bottom when a message
// arrives. After update(), clickedLink() is a #tag or @name clicked in a message (P6),
// clickedMessageId() a bubble clicked anywhere else (M4: the screen selects it); the
// selected bubble is outlined. Shared posts (I4) ask the PostLookup given to show().
class MessageList : public Widget {
private:
    ScrollView scroll;
    const Chat* chat;               // not owned; set again every frame by show()
    const UserManager* users;       // not owned
    const TextureSource* textures;  // not owned; may be nullptr
    const PostLookup* posts;        // not owned; may be nullptr (I4)
    int viewerId;
    int clickedMessage;             // 0 = none
    int selectedId;                 // outlined (0 = none)
    int shownCount;                 // messages when last laid out: more means scroll down
    TextToken linkClicked;

    static const int TOP = 10;
    static const int STATE_LINE = 20;

    // The newest message the viewer sent, if it is the last one (index; -1 = none).
    int lastOwnIndex() const {
        if (chat == nullptr || chat->messageCount() == 0) return -1;
        int last = chat->messageCount() - 1;
        return chat->messageAt(last).getSenderId() == viewerId ? last : -1;
    }

    float contentHeight() const {
        if (chat == nullptr) return 0.0f;
        float total = TOP;
        for (int i = 0; i < chat->messageCount(); i++) total += chat->messageAt(i).height(bounds.width);
        return total + (lastOwnIndex() >= 0 ? STATE_LINE : 0.0f) + TOP;
    }

    // The row of message i on screen.
    Rectangle rowOf(int index) const {
        float y = bounds.y + TOP - scroll.getOffset();
        for (int i = 0; i < index; i++) y += chat->messageAt(i).height(bounds.width);
        return Rectangle{ bounds.x, y, bounds.width, chat->messageAt(index).height(bounds.width) };
    }

protected:
    void drawWidget() const override {
        if (chat == nullptr || users == nullptr) return;
        scroll.begin();
        Time now = Time::now();
        for (int i = 0; i < chat->messageCount(); i++) {
            Rectangle row = rowOf(i);
            if (row.y + row.height < bounds.y || row.y > bounds.y + bounds.height) continue;   // only rows that can be seen
            const Message& message = chat->messageAt(i);
            message.draw(DrawContext(row, viewerId, now, *users, textures).setPosts(posts));
            if (message.getId() == selectedId)
                DrawRectangleRoundedLinesEx(message.bubbleArea(row, viewerId), 0.3f, 8, 3.0f, Theme::get().getDanger());
        }
        int last = lastOwnIndex();
        if (last >= 0) {
            Rectangle row = rowOf(last);
            std::string word = chat->messageAt(last).getState().label();
            int width = MeasureText(word.c_str(), Theme::FONT_SMALL - 2);
            DrawText(word.c_str(), (int)(row.x + row.width - 14 - width), (int)(row.y + row.height - 4),
                     Theme::FONT_SMALL - 2, Theme::get().getMutedText());
        }
        scroll.end();
        scroll.draw();
    }

public:
    MessageList()
        : chat(nullptr), users(nullptr), textures(nullptr), posts(nullptr), viewerId(0), clickedMessage(0), selectedId(0),
          shownCount(-1) {}

    MessageList& show(const Chat& shown, const UserManager& people, const TextureSource* pictures, int viewer,
                      const PostLookup* lookup = nullptr) {
        chat = &shown;
        users = &people;
        textures = pictures;
        viewerId = viewer;
        posts = lookup;
        return *this;
    }

    MessageList& setSelected(int messageId) {
        selectedId = messageId;
        return *this;
    }

    int clickedMessageId() const { return clickedMessage; }

    const TextToken& clickedLink() const { return linkClicked; }   // isLink() false = none

    void update() override {
        Widget::update();
        scroll.setBounds(bounds);
        scroll.setContentHeight(contentHeight());
        if (chat != nullptr && chat->messageCount() != shownCount) {   // opened, or a message came: show the newest
            scroll.scrollToBottom();
            shownCount = chat->messageCount();
        }
        scroll.update();
        linkClicked = TextToken();
        clickedMessage = 0;
        if (!enabled || chat == nullptr || !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
        Vector2 mouse = GetMousePosition();
        if (!CheckCollisionPointRec(mouse, bounds)) return;
        for (int i = 0; i < chat->messageCount(); i++) {
            Rectangle row = rowOf(i);
            TextToken link = chat->messageAt(i).linkAt(row, viewerId, mouse);
            if (link.isLink()) linkClicked = link;
            else if (CheckCollisionPointRec(mouse, chat->messageAt(i).bubbleArea(row, viewerId)))
                clickedMessage = chat->messageAt(i).getId();
        }
    }
};

#endif
