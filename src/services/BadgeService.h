#ifndef BADGESERVICE_H
#define BADGESERVICE_H

#include "core/IdList.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/Account.h"
#include "models/Badge.h"
#include "models/BadgeStats.h"
#include "models/FirstPostBadge.h"
#include "models/PopularBadge.h"
#include "models/SocialBadge.h"
#include "models/StreakBadge.h"
#include "services/PostManager.h"
#include "services/Profile.h"
#include "services/UserManager.h"

// Streaks and badges (X8). Works out each account's numbers (BadgeStats) from its
// posts and followers, and owns one object of every Badge kind; whether a badge is
// earned is decided by the badge itself. Nothing is saved: the numbers come from
// posts.dat and follows.dat every time, so they can never disagree with them.
class BadgeService {
private:
    const UserManager& users;   // not owned
    const PostManager& posts;   // not owned

public:
    static const int BADGE_COUNT = 4;

private:
    Badge* badges[BADGE_COUNT];   // owned: one of each kind

public:
    BadgeService(const UserManager& userManager, const PostManager& postManager) : users(userManager), posts(postManager) {
        badges[0] = new FirstPostBadge();
        badges[1] = new StreakBadge();
        badges[2] = new PopularBadge();
        badges[3] = new SocialBadge();
    }

    BadgeService(const BadgeService&) = delete;
    BadgeService& operator=(const BadgeService&) = delete;

    ~BadgeService() {
        for (int i = 0; i < BADGE_COUNT; i++) delete badges[i];
    }

    // "One post a day builds a streak": the days in a row, ending today (or yesterday,
    // so the streak is not lost before today's post), with at least one published post.
    // Uses the same clock as the time labels (Time).
    int streakOf(int accountId, const Time& now) const {
        IdList days;   // the day numbers with a post (an IdList keeps each one once)
        for (int i = 0; i < posts.size(); i++) {
            const Post& post = posts.at(i);
            if (post.getAuthorId() == accountId && post.getState() == POST_PUBLISHED) days.add(post.getCreated().dayNumber());
        }
        int today = now.dayNumber();
        int day = days.contains(today) ? today : today - 1;
        int streak = 0;
        while (days.contains(day - streak)) streak++;
        return streak;
    }

    BadgeStats statsFor(int accountId, const Time& now) const {
        const Account* account = users.findById(accountId);
        if (account == nullptr) return BadgeStats();
        Profile profile(*account, posts);
        return BadgeStats(profile.postCount(), streakOf(accountId, now), profile.likesReceived(), profile.followerCount());
    }

    int badgeCount() const { return BADGE_COUNT; }

    const Badge& badgeAt(int index) const {
        if (index < 0 || index >= BADGE_COUNT) throw ValidationException("badge index out of range");
        return *badges[index];
    }
};

#endif
