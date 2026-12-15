#ifndef FEED_H
#define FEED_H

#include "core/IdList.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/Post.h"
#include "services/FeedOrder.h"
#include "services/PostManager.h"
#include "services/UserManager.h"

// Which posts a feed collects: the home feed (F1: your own posts and the accounts
// you follow, notices pinned on top), everyone (F2 explore), one author (R1 profile),
// or one study group (X6: its own feed; only members are shown it, which the screen
// asks of their GroupRole, so the feed itself never asks who the user is).
// FEED_DRAFTS (C5) and FEED_ARCHIVE (P9): the viewer's own drafts / archived posts,
// which no other feed shows; only their author ever gets them.
enum FeedScope { FEED_HOME, FEED_EVERYONE, FEED_AUTHOR, FEED_GROUP, FEED_DRAFTS, FEED_ARCHIVE };

// The posts one person sees, in order (F1, F2, F4, R1). It does not own the
// posts (PostManager does): it keeps pointers to them and is rebuilt whenever
// PostManager's or UserManager's version changes (a new post, a follow, a block),
// so it never holds a deleted post. Notices are pinned in front on Home (X2), and a
// profile's pinned posts in front on that profile (P9).
// The order is a functor. Who may see what is decided by ONE rule, canSee.
class Feed {
private:
    const Post** items;        // the array is owned; the posts are not
    int count;
    int capacity;
    int pinnedCount;           // the first pinnedCount items are pinned (notices on Home, a profile's pins)
    const FeedOrder* order;    // not owned: the screen owns its order objects
    int builtVersion;          // PostManager version this feed was built from (-1 = never)
    int builtUsersVersion;     // UserManager version (follows, blocks, mutes, privacy)
    int builtViewer;

    void add(const Post* post) {
        if (count == capacity) {
            int newCapacity = capacity * 2;
            const Post** bigger = new const Post*[newCapacity];
            for (int i = 0; i < count; i++) bigger[i] = items[i];
            delete[] items;
            items = bigger;
            capacity = newCapacity;
        }
        items[count] = post;
        count++;
    }

    // The one sort of the program: insertion sort of items[from..to), asking
    // the order object which of two posts comes first.
    void sortRange(int from, int to) {
        for (int i = from + 1; i < to; i++) {
            const Post* key = items[i];
            int j = i - 1;
            while (j >= from && (*order)(*key, *items[j])) {
                items[j + 1] = items[j];
                j--;
            }
            items[j + 1] = key;
        }
    }

    // Does this visible post belong in a feed of this scope? Mute hides posts from home
    // and explore, but never from the author's profile page, and never a notice pinned on
    // Home (X2: notices appear in every account's feed).
    static bool belongs(const Post& post, const Account& author, const Account* viewer, FeedScope scope, int authorId) {
        if (scope == FEED_AUTHOR) return author.getId() == authorId;
        if (scope == FEED_HOME && post.isPinnedToFeed()) return true;
        if (viewer != nullptr && viewer->isMuting(author.getId())) return false;
        if (scope == FEED_EVERYONE) return true;
        bool own = viewer != nullptr && viewer->getId() == author.getId();
        bool followed = viewer != nullptr && viewer->isFollowing(author.getId());
        return own || followed || post.isPinnedToFeed();
    }

    // What is pinned in front in this scope: notices on Home (X2), the author's pins on a profile (P9).
    static bool pinnedIn(const Post& post, FeedScope scope) {
        if (scope == FEED_HOME) return post.isPinnedToFeed();
        if (scope == FEED_AUTHOR) return post.isPinned();
        return false;
    }

    // C5 / P9: one of the viewer's own drafts, or archived posts (outside study groups).
    static bool isOwnHidden(const Post& post, const Account* viewer, FeedScope scope) {
        if (viewer == nullptr || post.getAuthorId() != viewer->getId() || post.getGroupId() != 0) return false;
        if (scope == FEED_DRAFTS) return post.isDraft();
        return !post.isDraft() && post.isArchived();
    }

public:
    Feed() : items(new const Post*[16]), count(0), capacity(16), pinnedCount(0), order(nullptr),
             builtVersion(-1), builtUsersVersion(-1), builtViewer(-1) {}

    Feed(const Feed&) = delete;
    Feed& operator=(const Feed&) = delete;
    ~Feed() { delete[] items; }

    // Is the post itself showable right now (published, not archived, not scheduled for later)?
    static bool isShowable(const Post& post, const Time& now) {
        if (post.getState() != POST_PUBLISHED || post.isArchived()) return false;
        return post.getVisibleFrom().getSeconds() == 0 || !(now < post.getVisibleFrom());
    }

    // Showable and public: group posts (X6) never appear outside their group.
    static bool isVisible(const Post& post, const Time& now) { return isShowable(post, now) && post.getGroupId() == 0; }

    // A post of study group `groupId` for a member of it: showable, and no block between the two (R4).
    static bool inGroup(const Post& post, const Account* author, const Account* viewer, int groupId, const Time& now) {
        if (author == nullptr || groupId == 0 || post.getGroupId() != groupId || !isShowable(post, now)) return false;
        return viewer == nullptr || !author->isBlockedWith(*viewer);
    }

    // THE rule for one post and one viewer: the post is showable and its author lets the
    // viewer see their content (private accounts A5, blocks R4: Account::canViewContent).
    static bool canSee(const Post& post, const Account* author, const Account* viewer, const Time& now) {
        return author != nullptr && isVisible(post, now) && author->canViewContent(viewer);
    }

    void setOrder(const FeedOrder& newOrder) {
        order = &newOrder;
        builtVersion = -1;   // re-sort on the next rebuild check
    }

    const FeedOrder* getOrder() const { return order; }

    bool needsRebuild(const PostManager& posts, const UserManager& users, int viewerId) const {
        return builtVersion != posts.getVersion() || builtUsersVersion != users.getVersion() || builtViewer != viewerId;
    }

    // Collects the posts this viewer may see in this scope (on Home, pinned notices
    // first), lets the order leave some out, and sorts them. scopeId: the author for
    // FEED_AUTHOR, the study group for FEED_GROUP.
    void rebuild(const PostManager& posts, const UserManager& users, int viewerId, FeedScope scope, int scopeId = 0) {
        count = 0;
        pinnedCount = 0;
        Time now = Time::now();
        const Account* viewer = users.findById(viewerId);
        bool pins = scope == FEED_HOME || scope == FEED_AUTHOR;
        for (int pass = 0; pass < 2; pass++) {   // pass 0: the pinned posts (Home and profiles), pass 1: the rest
            if (pass == 0 && !pins) continue;
            for (int i = 0; i < posts.size(); i++) {
                const Post& post = posts.at(i);
                bool pinned = pinnedIn(post, scope);
                if (pinned != (pass == 0)) continue;
                const Account* author = users.findById(post.getAuthorId());
                if (scope == FEED_DRAFTS || scope == FEED_ARCHIVE) {
                    if (!isOwnHidden(post, viewer, scope)) continue;
                } else if (scope == FEED_GROUP) {
                    if (!inGroup(post, author, viewer, scopeId, now)) continue;
                } else if (!canSee(post, author, viewer, now) || !belongs(post, *author, viewer, scope, scopeId)) {
                    continue;
                }
                if (!pinned && order != nullptr && !order->keeps(post, viewer)) continue;
                add(&post);
            }
            if (pass == 0) pinnedCount = count;
        }
        if (order != nullptr) {
            sortRange(0, pinnedCount);
            sortRange(pinnedCount, count);
        }
        builtVersion = posts.getVersion();
        builtUsersVersion = users.getVersion();
        builtViewer = viewerId;
    }

    // A feed of just these posts (search results and tag pages, Q2), in this feed's
    // order. Each one still passes canSee, so a feed never holds a post the viewer may not see.
    void rebuildFrom(const IdList& postIds, const PostManager& posts, const UserManager& users, int viewerId) {
        count = 0;
        pinnedCount = 0;
        Time now = Time::now();
        const Account* viewer = users.findById(viewerId);
        for (int i = 0; i < postIds.size(); i++) {
            const Post* post = posts.findById(postIds[i]);
            if (post != nullptr && canSee(*post, users.findById(post->getAuthorId()), viewer, now)) add(post);
        }
        if (order != nullptr) sortRange(0, count);
        builtVersion = posts.getVersion();
        builtUsersVersion = users.getVersion();
        builtViewer = viewerId;
    }

    // X3, screen 12: the author's soonest event that is today or later, among the posts the
    // viewer may see (canSee); nullptr if there is none. A search for the smallest date, not a sort.
    static const Post* nextEventBy(int authorId, const PostManager& posts, const UserManager& users, int viewerId) {
        Time now = Time::now();
        const Account* author = users.findById(authorId);
        const Account* viewer = users.findById(viewerId);
        IdList events = posts.campusPosts(CAMPUS_EVENTS);
        const Post* soonest = nullptr;
        for (int i = 0; i < events.size(); i++) {
            const Post* post = posts.findById(events[i]);
            if (post == nullptr || post->getAuthorId() != authorId || !canSee(*post, author, viewer, now)) continue;
            if (post->eventDate().dayNumber() < now.dayNumber()) continue;   // already over
            if (soonest == nullptr || post->eventDate() < soonest->eventDate()) soonest = post;
        }
        return soonest;
    }

    int size() const { return count; }
    int getPinnedCount() const { return pinnedCount; }

    const Post& operator[](int index) const {
        if (index < 0 || index >= count) throw ValidationException("feed index out of range");
        return *items[index];
    }
};

#endif
