#ifndef BADGESTATS_H
#define BADGESTATS_H

// The numbers a badge looks at (X8), worked out by BadgeService from the posts and
// the account: a small value class, so each badge can judge without reading files.
class BadgeStats {
private:
    int posts;           // published posts
    int streak;          // days in a row with at least one post, up to today (or yesterday)
    int likesReceived;
    int followers;

public:
    BadgeStats() : posts(0), streak(0), likesReceived(0), followers(0) {}
    BadgeStats(int postCount, int dayStreak, int likes, int followerCount)
        : posts(postCount), streak(dayStreak), likesReceived(likes), followers(followerCount) {}

    int getPosts() const { return posts; }
    int getStreak() const { return streak; }
    int getLikesReceived() const { return likesReceived; }
    int getFollowers() const { return followers; }
};

#endif
