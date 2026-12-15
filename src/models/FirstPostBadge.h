#ifndef FIRSTPOSTBADGE_H
#define FIRSTPOSTBADGE_H

#include "models/Badge.h"

// X8: The handbook's example achievement: published at least one post.
class FirstPostBadge : public Badge {
public:
    std::string name() const override { return "First post"; }
    std::string description() const override { return "Published a first post"; }
    bool isEarned(const BadgeStats& stats) const override { return stats.getPosts() >= 1; }
};

#endif
