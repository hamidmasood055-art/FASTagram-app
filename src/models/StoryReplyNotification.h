#ifndef STORYREPLYNOTIFICATION_H
#define STORYREPLYNOTIFICATION_H

#include "models/Notification.h"

// "replied to your story" (N1 with S4): someone answered one of the recipient's stories
// in chat. A click opens the chat with them, where the reply is.
class StoryReplyNotification : public Notification {
    friend class NotificationFactory;

private:
    StoryReplyNotification() : Notification() {}

public:
    static const unsigned char TAG = 7;

    StoryReplyNotification(int recipient, int actor) : Notification(recipient, actor, 0, 0) {}

    unsigned char typeTag() const override { return TAG; }
    Icon icon() const override { return ICON_COMMENT; }
    std::string message() const override { return "replied to your story"; }
    void open(ContentOpener& opener) const override { opener.openChatWith(getActorId()); }
};

#endif
