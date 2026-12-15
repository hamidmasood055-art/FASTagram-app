#ifndef LIKENOTIFICATION_H
#define LIKENOTIFICATION_H

#include <istream>
#include <ostream>
#include <string>
#include "models/Notification.h"

// "liked your post" / "liked your comment" (I1, I3). A click opens the post.
class LikeNotification : public Notification {
    friend class NotificationFactory;

private:
    LikeNotification() : Notification() {}

public:
    static const unsigned char TAG = 1;

    LikeNotification(int recipient, int actor, int post, int comment)
        : Notification(recipient, actor, post, comment) {
        require(post >= 1, "a like notification needs a post");
    }

    unsigned char typeTag() const override { return TAG; }
    Icon icon() const override { return ICON_HEART; }
    std::string message() const override { return getCommentId() != 0 ? "liked your comment" : "liked your post"; }
    void open(ContentOpener& opener) const override { opener.openPost(getPostId()); }

    void read(std::istream& in) override {
        Notification::read(in);
        require(getPostId() >= 1, "a like notification needs a post");
    }
};

#endif
