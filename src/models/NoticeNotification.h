#ifndef NOTICENOTIFICATION_H
#define NOTICENOTIFICATION_H

#include <istream>
#include <ostream>
#include <string>
#include "models/Notification.h"

// "posted a notice" (X2: a notice raises one notification for each account). A click opens the notice.
class NoticeNotification : public Notification {
    friend class NotificationFactory;

private:
    NoticeNotification() : Notification() {}

public:
    static const unsigned char TAG = 5;

    NoticeNotification(int recipient, int actor, int post)
        : Notification(recipient, actor, post, 0) {
        require(post >= 1, "a notice notification needs a post");
    }

    unsigned char typeTag() const override { return TAG; }
    Icon icon() const override { return ICON_MEGAPHONE; }
    std::string message() const override { return "posted a notice"; }
    void open(ContentOpener& opener) const override { opener.openPost(getPostId()); }

    void read(std::istream& in) override {
        Notification::read(in);
        require(getPostId() >= 1, "a notice notification needs a post");
    }
};

#endif
