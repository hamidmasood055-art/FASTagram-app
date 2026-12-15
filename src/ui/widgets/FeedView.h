#ifndef FEEDVIEW_H
#define FEEDVIEW_H

#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/NameSource.h"
#include "core/TextToken.h"
#include "core/TextureSource.h"
#include "core/Time.h"
#include "services/Feed.h"
#include "ui/widgets/DoubleClick.h"
#include "ui/widgets/PostActions.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Widget.h"

// A scrolling column of post cards (F1). One loop draws every kind through
// the posts' virtual draw(); this widget never asks which kind a post is.
// After update(): clickedPostId() = a card to open, heartClickedId() = a heart
// clicked (like or unlike), doubleClickedId() = a picture double-clicked (like),
// authorClickedId() = the account whose name/avatar was clicked (open the profile),
// clickedLink() = a #tag or @name clicked in a caption (P6; isLink() false = none),
// rightClickedId() = a card right-clicked (I6: the screen opens its menu there).
// Each is 0 when nothing happened. A single click on the picture opens the post
// only after the double-click time, so a double-click does not open it.
// X7: a time capsule that opened in the last day plays its opening animation the
// first time this view shows it.
// F5: it shows PAGE (10) cards at first and 10 more each time the bottom is reached.
// The paging lives only here: the Feed still holds every post and the screens never
// see the limit (scrollToTop() starts again at 10).
// X9 calm mode: the screen may hide the like counts (setHideLikeCounts), and the view adds up
// how far it has been scrolled (scrolledDistance), so a screen can remind after LONG_SCROLL.
class FeedView : public Widget {
private:
    ScrollView scroll;
    const Feed* feed;            // not owned
    const NameSource* names;     // not owned
    const TextureSource* textures;   // not owned (may be nullptr)
    int viewerId;
    int clicked;
    int heartClicked;
    int doubleClicked;
    int authorClicked;
    TextToken linkClicked;
    int rightClicked;
    DoubleClick pictureClicks;
    int animatedId;           // the post whose heart animates (0 = none)
    double animationStart;
    bool animationBurst;      // a double-click: the big heart shows too
    IdList seenCapsules;      // X7: time capsules this view has shown already
    IdList openingCapsules;   // the ones opening now
    double openingStart;
    int limit;                // F5: how many cards are shown now
    bool hideLikes;           // X9: "Likes hidden" instead of the count
    float travelled;          // X9: pixels scrolled (up and down) since the last reset

    static const int GAP = 10;
    static const int PAGE = 10;   // F5
    static constexpr double OPENING_TIME = 1.5;       // seconds the doors take to open
    static const long long FRESH_CAPSULE = 86400;     // a capsule opened less than a day ago still plays it

    // X7: capsules new to this view start opening together.
    void noticeCapsules() {
        if (feed == nullptr) return;
        Time now = Time::now();
        for (int i = 0; i < shownCount(); i++) {
            const Post& post = (*feed)[i];
            if (!post.isTimeCapsule() || now - post.getVisibleFrom() >= FRESH_CAPSULE) continue;
            if (seenCapsules.add(post.getId())) {
                openingCapsules.add(post.getId());
                openingStart = GetTime();
            }
        }
        if (!openingCapsules.isEmpty() && GetTime() - openingStart > OPENING_TIME) openingCapsules.clear();
    }

    // F5: the cards shown so far (the first `limit` of the feed).
    int shownCount() const {
        if (feed == nullptr) return 0;
        return feed->size() < limit ? feed->size() : limit;
    }

    float totalHeight() const {
        if (feed == nullptr) return 0.0f;
        float height = 0.0f;
        for (int i = 0; i < shownCount(); i++) height += (*feed)[i].height(bounds.width) + GAP;
        return height;
    }

    // Index of the card under a point, -1 for none; card gets its rectangle.
    int cardAt(Vector2 point, Rectangle& card) const {
        if (feed == nullptr || !CheckCollisionPointRec(point, bounds)) return -1;
        float y = bounds.y - scroll.getOffset();
        for (int i = 0; i < shownCount(); i++) {
            float height = (*feed)[i].height(bounds.width);
            if (point.y >= y && point.y < y + height) {
                card = Rectangle{ bounds.x, y, bounds.width, height };
                return i;
            }
            y += height + GAP;
        }
        return -1;
    }

    void startAnimation(int postId, bool burst) {
        animatedId = postId;
        animationStart = GetTime();
        animationBurst = burst;
    }

    // A click inside a card: heart, comment icon, picture (maybe a double-click) or the rest.
    void handleClick(const Post& post, Rectangle card, Vector2 mouse) {
        TextToken link = post.linkAt(card, mouse);
        if (CheckCollisionPointRec(mouse, post.headerArea(card))) {
            authorClicked = post.getAuthorId();
        } else if (link.isLink()) {
            linkClicked = link;
        } else if (CheckCollisionPointRec(mouse, post.likeArea(card))) {
            heartClicked = post.getId();
            startAnimation(post.getId(), false);
        } else if (CheckCollisionPointRec(mouse, post.bodyArea(card))) {
            if (pictureClicks.click(post.getId(), GetTime(), mouse)) {
                doubleClicked = post.getId();
                startAnimation(post.getId(), true);
            }
        } else {
            clicked = post.getId();   // comment icon, likes line, caption: open the post
        }
    }

protected:
    int cursorShape() const override {
        Rectangle card;
        return cardAt(GetMousePosition(), card) >= 0 ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT;
    }

    void drawWidget() const override {
        if (feed == nullptr || names == nullptr) return;
        scroll.begin();
        Time now = Time::now();
        float y = bounds.y - scroll.getOffset();
        for (int i = 0; i < shownCount(); i++) {
            const Post& post = (*feed)[i];
            float height = post.height(bounds.width);
            if (y + height >= bounds.y && y <= bounds.y + bounds.height) {   // only cards that can be seen
                Rectangle card = { bounds.x, y, bounds.width, height };
                float opening = openingCapsules.contains(post.getId()) ? (float)((GetTime() - openingStart) / OPENING_TIME) : 1.0f;
                post.draw(DrawContext(card, viewerId, now, *names, textures, hideLikes).setOpening(opening));
                double since = post.getId() == animatedId ? GetTime() - animationStart : 1000.0;
                PostActions::draw(post, card, viewerId, since, animationBurst);
            }
            y += height + GAP;
        }
        scroll.end();
        scroll.draw();
    }

public:
    FeedView()
        : feed(nullptr), names(nullptr), textures(nullptr), viewerId(0), clicked(0), heartClicked(0), doubleClicked(0),
          authorClicked(0), rightClicked(0),
          animatedId(0), animationStart(0.0), animationBurst(false), openingStart(0.0), limit(PAGE), hideLikes(false),
          travelled(0.0f) {}

    static constexpr float LONG_SCROLL = 6000.0f;   // X9: about eight screens of cards

    FeedView& show(const Feed& postsToShow, const NameSource& nameSource, int viewer, const TextureSource* pictures) {
        feed = &postsToShow;
        names = &nameSource;
        textures = pictures;
        viewerId = viewer;
        return *this;
    }

    FeedView& setHideLikeCounts(bool hidden) {
        hideLikes = hidden;
        return *this;
    }

    // B1: the video of the first card whose picture has its middle on screen ("" = none).
    std::string videoInView() const {
        float y = bounds.y - scroll.getOffset();
        for (int i = 0; i < shownCount(); i++) {
            const Post& post = (*feed)[i];
            float height = post.height(bounds.width);
            Rectangle body = post.bodyArea(Rectangle{ bounds.x, y, bounds.width, height });
            float middle = body.y + body.height / 2.0f;
            if (!post.videoName().empty() && middle > bounds.y && middle < bounds.y + bounds.height) return post.videoName();
            y += height + GAP;
        }
        return "";
    }

    float scrolledDistance() const { return travelled; }
    void resetScrolledDistance() { travelled = 0.0f; }

    void scrollToTop() {
        scroll.scrollToTop();
        limit = PAGE;   // F5: back to the first ten
    }
    int shownCards() const { return shownCount(); }   // for the self-test
    int clickedPostId() const { return clicked; }
    int heartClickedId() const { return heartClicked; }
    int doubleClickedId() const { return doubleClicked; }
    int authorClickedId() const { return authorClicked; }
    const TextToken& clickedLink() const { return linkClicked; }
    int rightClickedId() const { return rightClicked; }

    void update() override {
        Widget::update();
        scroll.setBounds(bounds);
        scroll.setContentHeight(totalHeight());
        float before = scroll.getOffset();
        scroll.update();
        float moved = scroll.getOffset() - before;
        travelled += moved < 0.0f ? -moved : moved;   // X9: up counts as much as down
        if (feed != nullptr && limit < feed->size() && scroll.isAtBottom()) limit += PAGE;   // F5: ten more
        noticeCapsules();
        clicked = pictureClicks.takeSingle(GetTime());   // one click on a picture, no second came: open it
        heartClicked = 0;
        doubleClicked = 0;
        authorClicked = 0;
        linkClicked = TextToken();
        rightClicked = 0;
        if (enabled && IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) {   // I6
            Rectangle card;
            int index = cardAt(GetMousePosition(), card);
            if (index >= 0) rightClicked = (*feed)[index].getId();
        }
        if (enabled && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            Rectangle card;
            int index = cardAt(GetMousePosition(), card);
            if (index >= 0) handleClick((*feed)[index], card, GetMousePosition());
        }
    }
};

#endif
