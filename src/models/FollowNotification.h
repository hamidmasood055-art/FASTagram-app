#ifndef FOLLOWNOTIFICATION_H
#define FOLLOWNOTIFICATION_H

#include <istream>
#include <ostream>
#include <string>
#include "core/BinaryIO.h"
#include "models/Notification.h"

// "started following you" (R2), or "accepted your follow request" for the requester when a private
// account says yes (R6). A click opens the actor's profile.
class FollowNotification : public Notification {
    friend class NotificationFactory;

private:
    bool accepted;   // the actor accepted the recipient's request

    FollowNotification() : Notification(), accepted(false) {}

public:
    static const unsigned char TAG = 3;

    FollowNotification(int recipient, int actor, bool wasAccepted)
        : Notification(recipient, actor, 0, 0), accepted(wasAccepted) {
    }

    unsigned char typeTag() const override { return TAG; }
    Icon icon() const override { return ICON_USER; }
    std::string message() const override { return accepted ? "accepted your follow request" : "started following you"; }
    void open(ContentOpener& opener) const override { opener.openProfile(getActorId()); }

    bool wasAccepted() const { return accepted; }

    void write(std::ostream& out) const override {
        Notification::write(out);
        BinaryIO::writeBool(out, accepted);
    }

    void read(std::istream& in) override {
        Notification::read(in);
        accepted = BinaryIO::readBool(in);
    }
};

#endif
