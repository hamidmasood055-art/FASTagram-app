#ifndef COMMENTNOTIFICATION_H
#define COMMENTNOTIFICATION_H

#include <istream>
#include <ostream>
#include <string>
#include "core/BinaryIO.h"
#include "models/Notification.h"

// "commented on your post" or, for a reply, "replied to your comment" (I2). A click opens the post.
class CommentNotification : public Notification {
    friend class NotificationFactory;

private:
    bool reply;   // a reply to the recipient's comment

    CommentNotification() : Notification(), reply(false) {}

public:
    static const unsigned char TAG = 2;

    CommentNotification(int recipient, int actor, int post, int comment, bool isReply)
        : Notification(recipient, actor, post, comment), reply(isReply) {
        require(post >= 1 && comment >= 1, "a comment notification needs a post and a comment");
    }

    unsigned char typeTag() const override { return TAG; }
    Icon icon() const override { return ICON_COMMENT; }
    std::string message() const override { return reply ? "replied to your comment" : "commented on your post"; }
    void open(ContentOpener& opener) const override { opener.openPost(getPostId()); }

    bool isReply() const { return reply; }

    void write(std::ostream& out) const override {
        Notification::write(out);
        BinaryIO::writeBool(out, reply);
    }

    void read(std::istream& in) override {
        Notification::read(in);
        require(getPostId() >= 1 && getCommentId() >= 1, "a comment notification needs a post and a comment");
        reply = BinaryIO::readBool(in);
    }
};

#endif
