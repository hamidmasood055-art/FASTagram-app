#ifndef FOLLOWREQUESTNOTIFICATION_H
#define FOLLOWREQUESTNOTIFICATION_H

#include <istream>
#include <ostream>
#include <string>
#include "models/Notification.h"

// "asked to follow you" for a private account (R6). A click opens the follow requests.
class FollowRequestNotification : public Notification {
    friend class NotificationFactory;

private:
    FollowRequestNotification() : Notification() {}

public:
    static const unsigned char TAG = 4;

    FollowRequestNotification(int recipient, int actor)
        : Notification(recipient, actor, 0, 0) {
    }

    unsigned char typeTag() const override { return TAG; }
    Icon icon() const override { return ICON_USERS; }
    std::string message() const override { return "asked to follow you"; }
    void open(ContentOpener& opener) const override { opener.openFollowRequests(); }
};

#endif
