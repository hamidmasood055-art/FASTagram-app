#ifndef CAMPUSSCREEN_H
#define CAMPUSSCREEN_H

#include "core/ValidationException.h"
#include "services/Feed.h"
#include "services/NewestFirst.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/PostMenu.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/FeedView.h"
#include "ui/widgets/Label.h"

// Screen 10, the campus board: the notices (X2), the events (X3) and the
// lost-and-found items (X4) with their statuses, newest first. Each post says its own board column
// (Post::campusSection), so this screen never asks which kind a post is; the same
// visibility rule as the feeds applies (Feed::rebuildFrom). Opened by clicking a
// pinned notice on Home. A card opens the post (Mark claimed is there, X4); an
// event card's Going / Maybe / Can't go buttons are answered on the post's page.
class CampusScreen : public Screen {
private:
    CampusSection section;
    CampusSection builtSection;
    Button noticesButton;
    Button eventsButton;
    Button lostFoundButton;
    NewestFirst newest;
    Feed feed;
    FeedView view;

    static const int TABS = 52;

    void refresh() {
        int viewer = context.session().currentUserId();
        if (section != builtSection || feed.needsRebuild(context.posts(), context.users(), viewer)) {
            feed.rebuildFrom(context.posts().campusPosts(section), context.posts(), context.users(), viewer);
            builtSection = section;
        }
        view.show(feed, context.users(), viewer, &context.images()).setHideLikeCounts(context.config().hidesLikeCounts());
    }

    void choose(CampusSection chosen) {
        section = chosen;
        noticesButton.setStyle(chosen == CAMPUS_NOTICES ? BUTTON_PRIMARY : BUTTON_SECONDARY);
        eventsButton.setStyle(chosen == CAMPUS_EVENTS ? BUTTON_PRIMARY : BUTTON_SECONDARY);
        lostFoundButton.setStyle(chosen == CAMPUS_LOST_FOUND ? BUTTON_PRIMARY : BUTTON_SECONDARY);
        view.scrollToTop();
    }

public:
    CampusScreen(AppContext& appContext, CampusSection first)
        : Screen(appContext), section(first), builtSection(CAMPUS_NONE), noticesButton("Notices"),
          eventsButton("Events", BUTTON_SECONDARY), lostFoundButton("Lost & found", BUTTON_SECONDARY) {
        noticesButton.setTooltip("Official notices from faculty, societies and admins");
        eventsButton.setTooltip("Events with their going, maybe and can't-go counts");
        lostFoundButton.setTooltip("Lost and found items and whether they were claimed");
        feed.setOrder(newest);
        choose(first);
    }

    std::string title() const override { return "Campus board"; }

    void update(Rectangle area) override {
        float third = (area.width - 48.0f) / 3.0f;
        noticesButton.setBounds(Rectangle{ area.x + 16.0f, area.y + 10.0f, third, 32.0f });
        eventsButton.setBounds(Rectangle{ area.x + 24.0f + third, area.y + 10.0f, third, 32.0f });
        lostFoundButton.setBounds(Rectangle{ area.x + 32.0f + 2 * third, area.y + 10.0f, third, 32.0f });
        noticesButton.update();
        eventsButton.update();
        lostFoundButton.update();
        if (noticesButton.wasClicked()) choose(CAMPUS_NOTICES);
        if (eventsButton.wasClicked()) choose(CAMPUS_EVENTS);
        if (lostFoundButton.wasClicked()) choose(CAMPUS_LOST_FOUND);

        refresh();
        view.setBounds(Rectangle{ area.x, area.y + TABS, area.width, area.height - TABS });
        view.update();
        if (view.rightClickedId() != 0) PostMenu::open(context, view.rightClickedId(), GetMousePosition());   // I6
        int me = context.session().currentUserId();
        try {
            if (view.heartClickedId() != 0) context.posts().toggleLike(view.heartClickedId(), me);
            if (view.doubleClickedId() != 0) context.posts().like(view.doubleClickedId(), me);
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
        if (view.clickedPostId() != 0) context.screens().push(new PostDetailScreen(context, view.clickedPostId()));
        if (view.authorClickedId() != 0) context.requestProfile(view.authorClickedId());
        if (view.clickedLink().isLink()) context.requestLink(view.clickedLink());
    }

    void draw(Rectangle area) const override {
        noticesButton.draw();
        eventsButton.draw();
        lostFoundButton.draw();
        const char* empty = section == CAMPUS_NOTICES ? "No notices yet."
                          : section == CAMPUS_EVENTS  ? "No events yet." : "Nothing lost or found yet.";
        if (feed.size() == 0)
            Label::drawWrapped(empty, (int)area.x + 24,
                               (int)area.y + TABS + 20, (int)area.width - 48, Theme::FONT_NORMAL, Theme::get().getMutedText());
        view.draw();
    }
};

#endif
