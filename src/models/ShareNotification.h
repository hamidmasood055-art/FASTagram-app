#ifndef SHARENOTIFICATION_H
#define SHARENOTIFICATION_H

#include "models/Notification.h"

// "sent you a post" (N1 with I4): someone shared a post with the recipient in a chat.
// A click opens the post.
class ShareNotification : public Notification {
    friend class NotificationFactory;

private:
    ShareNotification() : Notification() {}

public:
    static const unsigned char TAG = 6;

    ShareNotification(int recipient, int actor, int post) : Notification(recipient, actor, post, 0) {}

    unsigned char typeTag() const override { return TAG; }
    Icon icon() const override { return ICON_SEND; }
    std::string message() const override { return "sent you a post"; }
    void open(ContentOpener& opener) const override { opener.openPost(getPostId()); }
};

#endif
