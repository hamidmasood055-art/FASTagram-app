#ifndef TAGSCREEN_H
#define TAGSCREEN_H

#include <string>
#include "services/Feed.h"
#include "services/NewestFirst.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/PostMenu.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/ImageGrid.h"
#include "ui/widgets/Label.h"

// The tag page (Q2, P6): every post with one #tag that this viewer may see, newest
// first, in the same grid as Explore; a tile opens the post. The posts come from
// SearchEngine::postsWithTag, which asks the tag index (tags.txt).
// Opened from a tag chip on Explore or a clicked #tag in a caption or comment.
class TagScreen : public Screen {
private:
    std::string tag;   // lower case, without '#'
    NewestFirst newest;
    Feed feed;
    ImageGrid grid;

    static const int TOP = 44;

public:
    TagScreen(AppContext& appContext, const std::string& shownTag) : Screen(appContext), tag(shownTag) {
        feed.setOrder(newest);
    }

    std::string title() const override { return "#" + tag; }

    void onShow() override {
        int viewer = context.session().currentUserId();
        if (feed.needsRebuild(context.posts(), context.users(), viewer))
            feed.rebuildFrom(context.search().postsWithTag(tag, viewer), context.posts(), context.users(), viewer);
        grid.show(feed, context.users(), viewer, &context.images());
    }

    void update(Rectangle area) override {
        onShow();
        grid.setBounds(Rectangle{ area.x, area.y + TOP, area.width, area.height - TOP });
        grid.update();
        if (grid.rightClickedId() != 0) PostMenu::open(context, grid.rightClickedId(), GetMousePosition());   // I6
        if (grid.clickedPostId() != 0) context.screens().push(new PostDetailScreen(context, grid.clickedPostId()));
    }

    void draw(Rectangle area) const override {
        std::string line = std::to_string(feed.size()) + (feed.size() == 1 ? " post" : " posts");
        DrawText(line.c_str(), (int)area.x + 16, (int)area.y + 14, Theme::FONT_NORMAL, Theme::get().getText());
        if (feed.size() == 0)
            Label::drawWrapped("No posts with this tag that you can see.", (int)area.x + 24, (int)area.y + TOP + 20,
                               (int)area.width - 48, Theme::FONT_NORMAL, Theme::get().getMutedText());
        grid.draw();
    }
};

#endif
