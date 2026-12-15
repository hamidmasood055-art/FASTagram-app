#ifndef POPULARBADGE_H
#define POPULARBADGE_H

#include "models/Badge.h"

// X8: At least 10 likes on your posts, all together.
class PopularBadge : public Badge {
public:
    std::string name() const override { return "Popular"; }
    std::string description() const override { return "Got 10 likes on your posts"; }
    bool isEarned(const BadgeStats& stats) const override { return stats.getLikesReceived() >= 10; }
};

#endif
