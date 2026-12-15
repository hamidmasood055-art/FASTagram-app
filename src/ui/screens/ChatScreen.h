#ifndef CHATSCREEN_H
#define CHATSCREEN_H

#include <string>
#include "raylib.h"
#include "core/AppException.h"
#include "core/DrawContext.h"
#include "core/ValidationException.h"
#include "models/Chat.h"
#include "services/ImageEditor.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/ReactAction.h"
#include "ui/screens/Screen.h"
#include "ui/screens/UnsendMessageAction.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/MessageList.h"
#include "ui/widgets/TextBox.h"

// Screen 08, one chat (M2, M3): the other person at the top (a click opens their
// profile), the bubbles (MessageList), and a bar to write a message or send a photo
// (+ shows the app pictures; a picture can also be dropped on the window).
// While it is open, the other person's messages are marked Seen (M3).
// It keeps the chat's Id and closes itself if the chat may no longer be shown
// (an account was deleted, or someone blocked the other).
// Step 18: a click on a bubble selects it and shows a strip: Heart (M4, react; again
// removes it), Unsend (M4, your own messages), Open post (I4, a shared post). Heart and
// Unsend are undoable actions run through ScreenManager::runUndoable (the undo bar of I7).
// A message request (M5) says so above the messages; replying accepts it.
class ChatScreen : public Screen {
private:
    static const int MAX_LIBRARY = 8;
    static const int HEADER = 56;
    static const int BAR = 64;
    static const int PICKER = 48;
    static const int STRIP = 48;          // the selected message's buttons
    static const int REQUEST_LINE = 30;   // "... Reply to accept." on a message request

    int chatId;
    MessageList list;
    TextBox messageBox;
    IconButton sendButton;
    IconButton photoButton;
    bool choosingPhoto;
    std::string library[MAX_LIBRARY];   // paths of the app pictures
    Button libraryButtons[MAX_LIBRARY];
    int libraryCount;
    Rectangle header;
    int selected;                // the selected message (0 = none)
    Button reactButton;
    Button unsendButton;
    Button openPostButton;
    IconButton closeStripButton;
    bool request;                // M5: this chat is a message request for me

    int me() const { return context.session().currentUserId(); }

    int otherId() const {
        const Chat* chat = context.chats().findChat(chatId);
        return chat == nullptr ? 0 : chat->otherOf(me());
    }

    void sendText() {
        try {
            context.chats().sendText(chatId, me(), messageBox.getText(), GetTime());
            messageBox.clear();
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    // The picture is cut square and made 720 x 720 (the same editor as posts), saved
    // through ImageStore, and sent; if sending is refused, the saved file is deleted again.
    void sendPhoto(const std::string& path) {
        std::string saved = "";
        try {
            ImageEditor editor;
            editor.open(context.images().openPicture(path));
            saved = context.images().savePostPicture(editor.result());
            context.chats().sendPhoto(chatId, me(), saved, GetTime());
            choosingPhoto = false;
        } catch (const AppException& e) {
            if (!saved.empty()) {
                try {
                    context.images().deletePostPicture(saved);
                } catch (const AppException&) {
                    // a leftover file does no harm
                }
            }
            context.screens().showToast(e.what());
        }
    }

    // The buttons for the selected message (M4, I4).
    void updateStrip(const Chat& chat, float y, Rectangle area) {
        const Message* message = selected != 0 ? chat.findMessage(selected) : nullptr;
        if (message == nullptr) return;
        bool mine = message->getSenderId() == me();
        bool shared = message->sharedPostId() != 0;
        reactButton.setLabel(message->hasReactionFrom(me()) ? "Remove heart" : "Heart");
        float x = area.x + 12.0f;
        reactButton.setBounds(Rectangle{ x, y + 6.0f, 130.0f, 36.0f });
        x += 138.0f;
        if (mine) {
            unsendButton.setBounds(Rectangle{ x, y + 6.0f, 100.0f, 36.0f });
            x += 108.0f;
        }
        if (shared) openPostButton.setBounds(Rectangle{ x, y + 6.0f, 120.0f, 36.0f });
        closeStripButton.setBounds(Rectangle{ area.x + area.width - 48.0f, y + 4.0f, 40.0f, 40.0f });
        reactButton.update();
        if (mine) unsendButton.update();
        if (shared) openPostButton.update();
        closeStripButton.update();

        int messageId = selected;
        if (reactButton.wasClicked()) {
            selected = 0;
            context.screens().runUndoable(new ReactAction(context, chatId, messageId));
        } else if (mine && unsendButton.wasClicked()) {
            selected = 0;
            context.screens().runUndoable(new UnsendMessageAction(context, chatId, messageId));
        } else if (shared && openPostButton.wasClicked()) {
            int authorId = 0;
            std::string caption;
            std::string image;
            if (context.search().lookUpPost(message->sharedPostId(), me(), authorId, caption, image))
                context.screens().push(new PostDetailScreen(context, message->sharedPostId()));
            else
                context.screens().showToast("This post is not available");
        } else if (closeStripButton.wasClicked()) {
            selected = 0;
        }
    }

public:
    ChatScreen(AppContext& appContext, int chat)
        : Screen(appContext), chatId(chat), messageBox("Message...", Message::MAX_TEXT), sendButton(ICON_SEND),
          photoButton(ICON_PLUS), choosingPhoto(false), libraryCount(0), header{ 0, 0, 0, 0 }, selected(0),
          reactButton("Heart", BUTTON_SECONDARY), unsendButton("Unsend", BUTTON_DANGER),
          openPostButton("Open post", BUTTON_SECONDARY), closeStripButton(ICON_CLOSE), request(false) {
        reactButton.setTooltip("React with a heart (click again to take it away)");
        unsendButton.setTooltip("Remove your message (you can undo for 5 seconds)");
        closeStripButton.setTooltip("Done");
        sendButton.setTooltip("Send (Enter)");
        photoButton.setTooltip("Send a photo (or drop a picture on the window)");
        libraryCount = context.images().listLibrary(library, MAX_LIBRARY);
        for (int i = 0; i < libraryCount; i++) {
            std::string name = GetFileName(library[i].c_str());
            libraryButtons[i].setLabel(name.length() > 9 ? name.substr(0, 8) + "." : name).setTooltip(name);
            libraryButtons[i].setStyle(BUTTON_SECONDARY);
        }
    }

    std::string title() const override { return "Chat"; }
    float undoBarInset() const override { return (float)BAR; }   // keep the message box usable during an undo

    void update(Rectangle area) override {
        if (!context.chats().canOpen(chatId, me())) {   // deleted, or a block between the two
            context.screens().pop();
            return;
        }
        const Chat& chat = *context.chats().findChat(chatId);
        context.chats().markSeen(chatId, me());   // M3: the viewer has the chat open

        if (IsFileDropped()) {
            FilePathList dropped = LoadDroppedFiles();
            if (dropped.count > 0) sendPhoto(dropped.paths[0]);
            UnloadDroppedFiles(dropped);
        }

        header = Rectangle{ area.x, area.y, area.width, (float)HEADER };
        request = context.chats().isRequest(chat, me());
        if (selected != 0 && chat.findMessage(selected) == nullptr) selected = 0;   // unsent or gone
        float bottom = area.y + area.height - BAR;
        float pickerHeight = choosingPhoto ? (float)PICKER : 0.0f;
        float stripHeight = selected != 0 ? (float)STRIP : 0.0f;
        float top = area.y + HEADER + (request ? (float)REQUEST_LINE : 0.0f);
        list.setBounds(Rectangle{ area.x, top, area.width, bottom - pickerHeight - stripHeight - top });
        list.show(chat, context.users(), &context.images(), me(), &context.search()).setSelected(selected).update();
        if (list.clickedMessageId() != 0) selected = list.clickedMessageId() == selected ? 0 : list.clickedMessageId();
        updateStrip(chat, bottom - pickerHeight - (float)STRIP, area);

        if (choosingPhoto) {
            float x = area.x + 12.0f;
            for (int i = 0; i < libraryCount; i++) {
                float width = (float)MeasureText(libraryButtons[i].getLabel().c_str(), Theme::FONT_NORMAL) + 20.0f;
                libraryButtons[i].setBounds(Rectangle{ x, bottom - PICKER + 6.0f, width, 36.0f });
                libraryButtons[i].setEnabled(x + width <= area.x + area.width - 12.0f);   // only the ones that fit
                libraryButtons[i].update();
                x += width + 6.0f;
            }
        }

        float y = bottom + 10.0f;
        photoButton.setBounds(Rectangle{ area.x + 8.0f, y, 44.0f, 44.0f });
        messageBox.setBounds(Rectangle{ area.x + 56.0f, y, area.width - 56.0f - 60.0f, 44.0f });
        sendButton.setBounds(Rectangle{ area.x + area.width - 56.0f, y, 44.0f, 44.0f });
        photoButton.setActive(choosingPhoto).update();
        messageBox.update();
        sendButton.update();

        if (photoButton.wasClicked()) choosingPhoto = !choosingPhoto;
        if (sendButton.wasClicked() || messageBox.wasSubmitted()) sendText();
        for (int i = 0; i < libraryCount && choosingPhoto; i++)
            if (libraryButtons[i].wasClicked()) sendPhoto(library[i]);
        if (list.clickedLink().isLink()) context.requestLink(list.clickedLink());
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), header))
            context.requestProfile(otherId());
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        int other = otherId();
        const Account* person = context.users().findById(other);
        if (person != nullptr) {
            DrawRectangleRec(header, theme.getSurface());
            const Texture2D* picture = person->getAvatar().empty() ? nullptr : context.images().find(person->getAvatar());
            DrawContext::drawAvatarCircle(person->getUsername(), picture, Vector2{ header.x + 34.0f, header.y + HEADER / 2.0f }, 20.0f);
            DrawText(person->getDisplayName().c_str(), (int)header.x + 64, (int)header.y + 10, Theme::FONT_NORMAL, theme.getText());
            std::string handle = "@" + person->getUsername() + "  -  " + person->badgeLabel();
            DrawText(handle.c_str(), (int)header.x + 64, (int)header.y + 32, Theme::FONT_SMALL - 2, theme.getMutedText());
            DrawLineEx(Vector2{ header.x, header.y + HEADER }, Vector2{ header.x + header.width, header.y + HEADER }, 1.0f,
                       theme.getBorder());
        }
        const Chat* chat = context.chats().findChat(chatId);
        if (chat != nullptr && chat->messageCount() == 0)
            DrawText("Say hello!", (int)area.x + 24, (int)area.y + HEADER + 20, Theme::FONT_NORMAL, theme.getMutedText());
        if (request && person != nullptr) {
            std::string line = "@" + person->getUsername() + " is not someone you follow. Reply to accept.";
            DrawText(line.c_str(), (int)area.x + 16, (int)area.y + HEADER + 8, Theme::FONT_SMALL, theme.getMutedText());
        }
        list.draw();
        float bottom = area.y + area.height - BAR;
        const Message* message = selected != 0 && chat != nullptr ? chat->findMessage(selected) : nullptr;
        if (message != nullptr) {
            float stripY = bottom - (choosingPhoto ? (float)PICKER : 0.0f) - (float)STRIP;
            DrawRectangleRec(Rectangle{ area.x, stripY, area.width, (float)STRIP }, theme.getSurface());
            DrawLineEx(Vector2{ area.x, stripY }, Vector2{ area.x + area.width, stripY }, 1.0f, theme.getBorder());
            reactButton.draw();
            if (message->getSenderId() == me()) unsendButton.draw();
            if (message->sharedPostId() != 0) openPostButton.draw();
            closeStripButton.draw();
        }
        if (choosingPhoto)
            for (int i = 0; i < libraryCount; i++)
                if (libraryButtons[i].isEnabled()) libraryButtons[i].draw();
        DrawLineEx(Vector2{ area.x, bottom }, Vector2{ area.x + area.width, bottom }, 1.0f, theme.getBorder());
        photoButton.draw();
        messageBox.draw();
        sendButton.draw();
    }
};

#endif
