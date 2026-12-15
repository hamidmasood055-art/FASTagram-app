#ifndef BADGE_H
#define BADGE_H

#include <string>
#include "models/BadgeStats.h"

// An achievement shown on a profile (X8). Each kind decides for itself whether it
// is earned (isEarned), so adding a badge is adding a class, not another if.
class Badge {
public:
    virtual ~Badge() {}

    virtual std::string name() const = 0;          // the word on the profile
    virtual std::string description() const = 0;   // how it is earned (its tooltip)
    virtual bool isEarned(const BadgeStats& stats) const = 0;
};

#endif
