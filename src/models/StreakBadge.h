#ifndef STREAKBADGE_H
#define STREAKBADGE_H

#include "models/Badge.h"

// X8: Posted on 3 days in a row (the streak counts days, not posts).
class StreakBadge : public Badge {
public:
    std::string name() const override { return "On a roll"; }
    std::string description() const override { return "Posted 3 days in a row"; }
    bool isEarned(const BadgeStats& stats) const override { return stats.getStreak() >= 3; }
};

#endif
