#ifndef EVENT_H
#define EVENT_H

// Something that happened which other parts want to hear about: the notification
// list (N1) and the activity log (N3) listen. A small value class.
// actor = who did it; receiver = whose post/comment it was, or the other account;
// postId, commentId and groupId are 0 when the event is not about one.
enum EventKind {
    EVENT_ACCOUNT_CREATED, EVENT_LOGGED_IN, EVENT_ACCOUNT_DELETED,                 // actor only
    EVENT_POST_PUBLISHED, EVENT_NOTICE_POSTED, EVENT_POST_DELETED,                 // actor, receiver = author, post
    EVENT_POST_LIKED, EVENT_COMMENT_ADDED, EVENT_REPLY_ADDED, EVENT_COMMENT_LIKED,  // actor, receiver, post, comment
    EVENT_COMMENT_DELETED,
    EVENT_FOLLOWED, EVENT_UNFOLLOWED, EVENT_FOLLOW_REQUESTED,                      // actor, receiver = the other account
    EVENT_REQUEST_ACCEPTED, EVENT_REQUEST_DECLINED, EVENT_BLOCKED,
    EVENT_MESSAGE_SENT,                                                            // actor = sender, receiver = the other person
    EVENT_SOCIETY_JOINED, EVENT_SOCIETY_LEFT,                                      // actor = the person, receiver = the society
    EVENT_GROUP_CREATED,                                                           // actor = owner, group
    EVENT_GROUP_MEMBER_ADDED, EVENT_GROUP_MEMBER_REMOVED, EVENT_GROUP_MODERATOR_ADDED, // actor, receiver = the member, group
    EVENT_POST_SCHEDULED,          // actor, receiver = author, post: it appears later (P10, X7); published when it appears
    EVENT_NOTIFICATIONS_CHANGED,   // the notification list changed (F6: the bell's badge counts again); actor 0
    EVENT_POST_SHARED,             // actor = sender, receiver = the other person, post (I4)
    EVENT_MESSAGE_UNSENT,          // actor = sender, receiver = the other person (M4; when the unsend is final)
    EVENT_MESSAGE_REACTED,         // actor = who reacted, receiver = the message's sender (M4)
    EVENT_POST_REPORTED,           // actor = reporter, receiver = the post's author, post (I5; the author is not told)
    EVENT_STORY_POSTED,            // actor = the story's owner (S1)
    EVENT_STORY_REPLIED            // actor = who replied, receiver = the story's owner (S4; the reply is a chat message)
};

class Event {
private:
    EventKind kind;
    int actorId;       // who did it
    int receiverId;    // whose post or comment it was done to, or the other account (0 = nobody)
    int postId;
    int commentId;     // 0 when the event is about the post itself
    int groupId;       // a study group (X6), 0 otherwise

public:
    Event(EventKind what, int actor, int receiver = 0, int post = 0, int comment = 0, int group = 0)
        : kind(what), actorId(actor), receiverId(receiver), postId(post), commentId(comment), groupId(group) {}

    EventKind getKind() const { return kind; }
    int getActorId() const { return actorId; }
    int getReceiverId() const { return receiverId; }
    int getPostId() const { return postId; }
    int getCommentId() const { return commentId; }
    int getGroupId() const { return groupId; }
};

#endif
