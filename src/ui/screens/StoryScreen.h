#ifndef STORYSCREEN_H
#define STORYSCREEN_H

#include <string>
#include "raylib.h"
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/Timer.h"
#include "core/ValidationException.h"
#include "models/Message.h"
#include "models/Story.h"
#include "ui/screens/NewStoryScreen.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/PeopleList.h"
#include "ui/widgets/TextBox.h"

// Screen 07, the story viewer (S2): the whole window, without the top and bottom bars.
// It is given a list of story Ids (one person's active stories, or a highlight's, R5)
// and holds ONE of them at a time: the picture, with a progress bar that fills in
// SECONDS and then moves on to the next story; after the last one the viewer closes
// itself. Esc (or x) closes it early. Each story is asked whether this viewer may still
// see it (StoryManager::canView), and is marked seen when shown (S1 rings, S4 viewers).
// Under someone else's story: a reply box; the reply goes into the chat with the owner
// (S4, ChatManager::replyToStory). Under your own: "Seen by N" opens the list of viewers
// (S4) and "Add story" adds another (S1). The timer waits while a reply is being typed or
// the viewer list is open (the Timer is only moved on when the screen lets it).
class StoryScreen : public Screen {
private:
    static constexpr double SECONDS = 5.0;   // how long one story is shown
    static const int BARS = 16;              // the progress bars at the top
    static const int BOTTOM = 64;            // the reply box or the owner's buttons
    static const int PANEL = 260;            // the viewer list, when open

    IdList storyIds;
    std::string heading;   // the highlight's name ("" for someone's active stories)
    int current;           // the story shown: an index into storyIds
    Timer timer;
    bool viewersOpen;
    IconButton closeButton;
    TextBox replyBox;
    IconButton sendButton;
    Button seenByButton;
    Button addButton;
    PeopleList viewers;
    bool own;              // worked out in update(): the story shown is the viewer's own

    int me() const { return context.session().currentUserId(); }

    const Story* shownStory() const {
        return current < storyIds.size() ? context.stories().findStory(storyIds[current]) : nullptr;
    }

    void next() {
        current++;
        timer.restart();
        viewersOpen = false;
        replyBox.clear();
    }

    void sendReply(const Story& story) {
        try {
            context.chats().replyToStory(me(), story, replyBox.getText(), GetTime());
            replyBox.clear();
            context.screens().showToast("Reply sent to @" + context.users().nameOf(story.getOwnerId()));
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

public:
    StoryScreen(AppContext& appContext, const IdList& stories, const std::string& highlightName = "")
        : Screen(appContext), storyIds(stories), heading(highlightName), current(0), timer(SECONDS), viewersOpen(false),
          closeButton(ICON_CLOSE), replyBox("Reply...", Message::MAX_TEXT), sendButton(ICON_SEND), seenByButton("Seen by 0", BUTTON_SECONDARY),
          addButton("Add story", BUTTON_SECONDARY), own(false) {
        closeButton.setActive(true).setTooltip("Close (Esc)");
        sendButton.setTooltip("Send the reply to their chat (Enter)");
        seenByButton.setTooltip("Who has seen this story");
        addButton.setTooltip("Add another picture to your story");
    }

    std::string title() const override { return heading.empty() ? std::string("Story") : heading; }
    bool showsTopBar() const override { return false; }
    bool showsBottomBar() const override { return false; }

    void update(Rectangle area) override {
        Time now = Time::now();
        // skip what this viewer may no longer see (expired, blocked, made private, deleted)
        while (current < storyIds.size() && !context.stories().canView(storyIds[current], me(), now)) next();
        const Story* story = shownStory();
        if (story == nullptr) {   // after the last story the viewer closes itself
            context.screens().pop();
            return;
        }
        context.stories().markSeen(story->getId(), me(), now);   // the ring (S1) and the viewer list (S4)
        own = story->getOwnerId() == me();

        closeButton.setBounds(Rectangle{ area.x + area.width - 48.0f, area.y + BARS + 6.0f, 40.0f, 40.0f });
        closeButton.update();
        float bottom = area.y + area.height - BOTTOM;
        if (own) {
            IdList seen = context.stories().viewersOf(story->getId(), me());
            seenByButton.setLabel("Seen by " + std::to_string(seen.size()));
            float half = (area.width - 40.0f) / 2.0f;
            seenByButton.setBounds(Rectangle{ area.x + 16.0f, bottom + 10.0f, half, 44.0f });
            addButton.setBounds(Rectangle{ area.x + 24.0f + half, bottom + 10.0f, half, 44.0f });
            seenByButton.update();
            addButton.update();
            if (seenByButton.wasClicked()) viewersOpen = !viewersOpen;
            if (viewersOpen) {
                viewers.setBounds(Rectangle{ area.x, bottom - PANEL + 30.0f, area.width, PANEL - 30.0f });
                viewers.show(seen, context.users(), &context.images(), false).update();
                if (viewers.clickedId() != 0) context.requestProfile(viewers.clickedId());
            }
        } else {
            replyBox.setPlaceholder("Reply to @" + context.users().nameOf(story->getOwnerId()) + "...");
            replyBox.setBounds(Rectangle{ area.x + 16.0f, bottom + 10.0f, area.width - 16.0f - 64.0f, 44.0f });
            sendButton.setBounds(Rectangle{ area.x + area.width - 56.0f, bottom + 10.0f, 44.0f, 44.0f });
            replyBox.update();
            sendButton.update();
            if (sendButton.wasClicked() || replyBox.wasSubmitted()) sendReply(*story);
        }

        bool waiting = viewersOpen || replyBox.isFocused() || !replyBox.getText().empty();
        if (!waiting) timer.advance(GetFrameTime());
        if (timer.isDone()) next();
        if (closeButton.wasClicked()) context.screens().pop();
        else if (own && addButton.wasClicked()) context.screens().push(new NewStoryScreen(context));
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        DrawRectangleRec(area, BLACK);
        const Story* story = shownStory();
        if (story == nullptr) return;

        // one bar per story: the ones before are full, the one shown fills with the timer
        int total = storyIds.size();
        float gap = 4.0f;
        float each = (area.width - 24.0f - gap * (total - 1)) / total;
        for (int i = 0; i < total; i++) {
            Rectangle bar = { area.x + 12.0f + i * (each + gap), area.y + 8.0f, each, 4.0f };
            float filled = i < current ? 1.0f : (i == current ? timer.progress() : 0.0f);
            DrawRectangleRec(bar, Fade(WHITE, 0.3f));
            DrawRectangleRec(Rectangle{ bar.x, bar.y, bar.width * filled, bar.height }, WHITE);
        }
        if (!heading.empty()) {
            int width = MeasureText(heading.c_str(), Theme::FONT_SMALL);
            DrawText(heading.c_str(), (int)(area.x + area.width - 56.0f) - width, (int)area.y + BARS + 18, Theme::FONT_SMALL,
                     Fade(WHITE, 0.8f));
        }
        float bottom = area.y + area.height - BOTTOM;
        Rectangle picture = { area.x, area.y + BARS, area.width, bottom - area.y - BARS - 8.0f };
        story->draw(DrawContext(picture, me(), Time::now(), context.users(), &context.images()));
        closeButton.draw();

        if (own) {
            if (viewersOpen) {
                Rectangle panel = { area.x, bottom - PANEL, area.width, (float)PANEL };
                DrawRectangleRec(panel, theme.getWindow());
                DrawText("Viewers", (int)panel.x + 16, (int)panel.y + 8, Theme::FONT_NORMAL, theme.getText());
                if (viewers.size() == 0)
                    DrawText("Nobody has seen it yet.", (int)panel.x + 16, (int)panel.y + 44, Theme::FONT_SMALL, theme.getMutedText());
                viewers.draw();
            }
            seenByButton.draw();
            addButton.draw();
        } else {
            replyBox.draw();
            sendButton.draw();
        }
    }
};

#endif
