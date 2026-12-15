#ifndef HOMESCREEN_H
#define HOMESCREEN_H

#include "core/ValidationException.h"
#include "services/Feed.h"
#include "services/FollowingOnly.h"
#include "services/MostLiked.h"
#include "services/NewestFirst.h"
#include "ui/screens/CampusScreen.h"
#include "ui/screens/ChatListScreen.h"
#include "ui/screens/NewStoryScreen.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/PostMenu.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StoryScreen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/FeedView.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/StoryRow.h"

// Tab 1, screen 02: the home feed (F1, F4): your own posts and the posts of the
// accounts you follow (Feed scope FEED_HOME), notices pinned on top, in the chosen
// order. The order is a swappable functor: Newest, Most liked, or Following only.
// Clicking a post's author opens their profile (R1). The paper plane opens the chat list (M1).
// A pinned notice opens the campus board (screen 10); other cards open the post.
// Step 21: the story row (S1) sits above everything: "Your story" (the viewer of your
// active stories, or the New story screen when you have none) and the people you follow
// with active stories (a click opens the story viewer, S2, on their active stories).
// Step 22, calm mode (X9): like counts hidden when chosen in Settings, and after a long
// scroll through the feed (FeedView::LONG_SCROLL) a reminder to take a pause.
class HomeScreen : public Screen {
private:
    NewestFirst newest;
    MostLiked mostLiked;
    FollowingOnly followingOnly;
    Feed feed;
    Button newestButton;
    Button likedButton;
    Button followingButton;
    IconButton chatsButton;
    FeedView view;
    StoryRow storyRow;

    static const int STORY_ROW = 96;
    static const int SORT_ROW = 52;

    void useOrder(const FeedOrder& order) {
        feed.setOrder(order);
        newestButton.setStyle(&order == &newest ? BUTTON_PRIMARY : BUTTON_SECONDARY);
        likedButton.setStyle(&order == &mostLiked ? BUTTON_PRIMARY : BUTTON_SECONDARY);
        followingButton.setStyle(&order == &followingOnly ? BUTTON_PRIMARY : BUTTON_SECONDARY);
        view.scrollToTop();
    }

    void refresh() {
        int viewer = context.session().currentUserId();
        if (feed.needsRebuild(context.posts(), context.users(), viewer))
            feed.rebuild(context.posts(), context.users(), viewer, FEED_HOME);
        view.show(feed, context.users(), viewer, &context.images()).setHideLikeCounts(context.config().hidesLikeCounts());
    }

public:
    explicit HomeScreen(AppContext& appContext)
        : Screen(appContext), newestButton("Newest"), likedButton("Most liked", BUTTON_SECONDARY),
          followingButton("Following", BUTTON_SECONDARY), chatsButton(ICON_SEND) {
        chatsButton.setTooltip("Messages");
        newestButton.setTooltip("Newest posts first");
        likedButton.setTooltip("Most liked posts first");
        followingButton.setTooltip("Only people you follow");
        useOrder(newest);
    }

    std::string title() const override { return "FASTagram"; }
    bool hasBack() const override { return false; }

    void onShow() override { refresh(); }

    void update(Rectangle area) override {
        int me = context.session().currentUserId();
        storyRow.setBounds(Rectangle{ area.x, area.y + 4.0f, area.width, (float)STORY_ROW - 4.0f });
        storyRow.showPeople(context.stories(), context.users(), &context.images(), me, Time::now()).update();
        area.y += STORY_ROW;
        area.height -= STORY_ROW;

        // three sort buttons share the row with the paper plane at the right end
        float width = (area.width - 16.0f - 2 * 8.0f - 60.0f) / 3.0f;
        if (width > 120.0f) width = 120.0f;
        newestButton.setBounds(Rectangle{ area.x + 16.0f, area.y + 10.0f, width, 32.0f });
        likedButton.setBounds(Rectangle{ area.x + 24.0f + width, area.y + 10.0f, width, 32.0f });
        followingButton.setBounds(Rectangle{ area.x + 32.0f + 2 * width, area.y + 10.0f, width, 32.0f });
        chatsButton.setBounds(Rectangle{ area.x + area.width - 52.0f, area.y + 4.0f, 44.0f, 44.0f });
        newestButton.update();
        likedButton.update();
        followingButton.update();
        chatsButton.update();
        if (newestButton.wasClicked()) useOrder(newest);
        if (likedButton.wasClicked()) useOrder(mostLiked);
        if (followingButton.wasClicked()) useOrder(followingOnly);

        refresh();
        view.setBounds(Rectangle{ area.x, area.y + SORT_ROW, area.width, area.height - SORT_ROW });
        view.update();
        context.videos().keepPlaying(view.videoInView());   // B1: the video on screen plays
        if (view.scrolledDistance() >= FeedView::LONG_SCROLL) {
            view.resetScrolledDistance();
            if (context.config().isScrollReminderOn() && !context.screens().isModalOpen())
                context.screens().showMessage("Still scrolling?", "You have scrolled a long way through your feed. "
                                              "Maybe it is a good moment for a short pause.");
        }
        if (view.rightClickedId() != 0) PostMenu::open(context, view.rightClickedId(), GetMousePosition());   // I6
        try {
            if (view.heartClickedId() != 0) context.posts().toggleLike(view.heartClickedId(), me);
            if (view.doubleClickedId() != 0) context.posts().like(view.doubleClickedId(), me);
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
        if (chatsButton.wasClicked()) context.screens().push(new ChatListScreen(context));
        if (view.clickedPostId() != 0) {
            const Post* post = context.posts().findById(view.clickedPostId());
            if (post != nullptr && post->isPinnedToFeed()) context.screens().push(new CampusScreen(context, CAMPUS_NOTICES));
            else context.screens().push(new PostDetailScreen(context, view.clickedPostId()));
        }
        if (view.authorClickedId() != 0) context.requestProfile(view.authorClickedId());
        if (view.clickedLink().isLink()) context.requestLink(view.clickedLink());
        int person = storyRow.clickedId();
        if (person != 0) {
            IdList active = context.stories().activeStoriesOf(person, Time::now());
            if (person == me && active.isEmpty()) context.screens().push(new NewStoryScreen(context));
            else if (!active.isEmpty()) context.screens().push(new StoryScreen(context, active));
        }
    }

    void draw(Rectangle area) const override {
        storyRow.draw();
        DrawLineEx(Vector2{ area.x, area.y + STORY_ROW - 1.0f }, Vector2{ area.x + area.width, area.y + STORY_ROW - 1.0f }, 1.0f,
                   Theme::get().getBorder());
        area.y += STORY_ROW;
        newestButton.draw();
        likedButton.draw();
        followingButton.draw();
        chatsButton.draw();
        if (feed.size() == 0)
            Label::drawWrapped("Nothing here yet. Follow people (find them on Explore) and their posts will appear here.",
                               (int)area.x + 24,
                               (int)area.y + SORT_ROW + 30, (int)area.width - 48, Theme::FONT_NORMAL, Theme::get().getMutedText());
        view.draw();
    }
};

#endif
