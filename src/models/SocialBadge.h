#ifndef SOCIALBADGE_H
#define SOCIALBADGE_H

#include "models/Badge.h"

// X8: At least 5 followers.
class SocialBadge : public Badge {
public:
    std::string name() const override { return "Social"; }
    std::string description() const override { return "Has 5 followers"; }
    bool isEarned(const BadgeStats& stats) const override { return stats.getFollowers() >= 5; }
};

#endif
