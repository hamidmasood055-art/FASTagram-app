#ifndef NOTIFICATIONFACTORY_H
#define NOTIFICATIONFACTORY_H

#include "core/Event.h"
#include "core/RecordFactory.h"
#include "models/CommentNotification.h"
#include "models/FollowNotification.h"
#include "models/FollowRequestNotification.h"
#include "models/LikeNotification.h"
#include "models/NoticeNotification.h"
#include "models/Notification.h"
#include "models/ShareNotification.h"
#include "models/StoryReplyNotification.h"

// The only place that decides which notification class to make (N1):
// from a type tag while notifications.dat is loaded (D1), or from an event
// for one recipient. Adding a kind changes this class, never the list or a screen.
class NotificationFactory : public RecordFactory {
public:
    Record* create(unsigned char tag) const override {
        switch (tag) {
            case LikeNotification::TAG:          return new LikeNotification();
            case CommentNotification::TAG:       return new CommentNotification();
            case FollowNotification::TAG:        return new FollowNotification();
            case FollowRequestNotification::TAG: return new FollowRequestNotification();
            case NoticeNotification::TAG:        return new NoticeNotification();
            case ShareNotification::TAG:         return new ShareNotification();
            case StoryReplyNotification::TAG:    return new StoryReplyNotification();
            default:                             return nullptr;
        }
    }

    // A new notification for this recipient, or nullptr if the event raises none.
    // The caller owns it.
    Notification* fromEvent(const Event& event, int recipient) const {
        int actor = event.getActorId();
        switch (event.getKind()) {
            case EVENT_POST_LIKED:       return new LikeNotification(recipient, actor, event.getPostId(), 0);
            case EVENT_COMMENT_LIKED:    return new LikeNotification(recipient, actor, event.getPostId(), event.getCommentId());
            case EVENT_COMMENT_ADDED:    return new CommentNotification(recipient, actor, event.getPostId(), event.getCommentId(), false);
            case EVENT_REPLY_ADDED:      return new CommentNotification(recipient, actor, event.getPostId(), event.getCommentId(), true);
            case EVENT_FOLLOWED:         return new FollowNotification(recipient, actor, false);
            case EVENT_REQUEST_ACCEPTED: return new FollowNotification(recipient, actor, true);
            case EVENT_FOLLOW_REQUESTED: return new FollowRequestNotification(recipient, actor);
            case EVENT_NOTICE_POSTED:    return new NoticeNotification(recipient, actor, event.getPostId());
            case EVENT_POST_SHARED:      return new ShareNotification(recipient, actor, event.getPostId());
            case EVENT_STORY_REPLIED:    return new StoryReplyNotification(recipient, actor);
            default:                     return nullptr;
        }
    }
};

#endif
