#ifndef FOLLOWINGONLY_H
#define FOLLOWINGONLY_H

#include "services/FeedOrder.h"

// F4 "Following only": just the posts of accounts the viewer follows (not the
// viewer's own), newest first. Pinned notices stay pinned whatever the order.
class FollowingOnly : public FeedOrder {
public:
    bool operator()(const Post& a, const Post& b) const override { return b < a; }
    std::string label() const override { return "Following"; }
    bool keeps(const Post& post, const Account* viewer) const override {
        return viewer != nullptr && viewer->isFollowing(post.getAuthorId());
    }
};

#endif
