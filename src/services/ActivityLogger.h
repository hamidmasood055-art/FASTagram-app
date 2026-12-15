#ifndef ACTIVITYLOGGER_H
#define ACTIVITYLOGGER_H

#include <string>
#include "raylib.h"
#include "core/AppException.h"
#include "core/Event.h"
#include "core/EventListener.h"
#include "core/NameSource.h"
#include "services/FileManager.h"

// The activity log (N3): one line in activity.log for every important action,
// e.g. "2026-11-28 18:20 | LIKE | @ayesha liked post 4 by @sir.ali".
// It is an EventListener: it hears about events on the EventBus, and no screen
// ever tells it anything directly. FileManager writes the file (appended, never rewritten).
class ActivityLogger : public EventListener {
private:
    FileManager& files;
    const NameSource& names;

    std::string at(int accountId) const { return "@" + names.nameOf(accountId); }

    // The short word in the middle column of the line.
    static std::string kindLabel(EventKind kind) {
        switch (kind) {
            case EVENT_ACCOUNT_CREATED:  return "SIGN_UP";
            case EVENT_LOGGED_IN:        return "LOG_IN";
            case EVENT_ACCOUNT_DELETED:  return "DELETE_ACCOUNT";
            case EVENT_POST_PUBLISHED:   return "POST";
            case EVENT_NOTICE_POSTED:    return "NOTICE";
            case EVENT_POST_DELETED:     return "DELETE_POST";
            case EVENT_POST_LIKED:       return "LIKE";
            case EVENT_COMMENT_ADDED:    return "COMMENT";
            case EVENT_REPLY_ADDED:      return "REPLY";
            case EVENT_COMMENT_LIKED:    return "COMMENT_LIKE";
            case EVENT_COMMENT_DELETED:  return "DELETE_COMMENT";
            case EVENT_FOLLOWED:         return "FOLLOW";
            case EVENT_UNFOLLOWED:       return "UNFOLLOW";
            case EVENT_FOLLOW_REQUESTED: return "REQUEST";
            case EVENT_REQUEST_ACCEPTED: return "ACCEPT";
            case EVENT_REQUEST_DECLINED: return "DECLINE";
            case EVENT_MESSAGE_SENT:     return "MESSAGE";
            case EVENT_SOCIETY_JOINED:   return "JOIN";
            case EVENT_SOCIETY_LEFT:     return "LEAVE";
            case EVENT_GROUP_CREATED:    return "GROUP";
            case EVENT_GROUP_MEMBER_ADDED:     return "GROUP_ADD";
            case EVENT_GROUP_MEMBER_REMOVED:   return "GROUP_REMOVE";
            case EVENT_GROUP_MODERATOR_ADDED:  return "GROUP_MODERATOR";
            case EVENT_POST_SCHEDULED:   return "SCHEDULE";
            case EVENT_POST_SHARED:      return "SHARE";
            case EVENT_MESSAGE_UNSENT:   return "UNSEND";
            case EVENT_MESSAGE_REACTED:  return "REACT";
            case EVENT_POST_REPORTED:    return "REPORT";
            case EVENT_STORY_POSTED:     return "STORY";
            case EVENT_STORY_REPLIED:    return "STORY_REPLY";
            default:                     return "BLOCK";
        }
    }

public:
    ActivityLogger(FileManager& fileManager, const NameSource& nameSource) : files(fileManager), names(nameSource) {}

    // The sentence for one event (public so the self-test can check it).
    std::string describe(const Event& event) const {
        std::string actor = at(event.getActorId());
        std::string other = at(event.getReceiverId());
        std::string post = "post " + std::to_string(event.getPostId());
        std::string comment = "comment " + std::to_string(event.getCommentId());
        std::string group = "study group " + std::to_string(event.getGroupId());
        switch (event.getKind()) {
            case EVENT_ACCOUNT_CREATED:  return actor + " signed up";
            case EVENT_LOGGED_IN:        return actor + " logged in";
            case EVENT_ACCOUNT_DELETED:  return actor + " deleted their account";
            case EVENT_POST_PUBLISHED:   return actor + " published " + post;
            case EVENT_NOTICE_POSTED:    return actor + " posted a notice (" + post + ")";
            case EVENT_POST_DELETED:     return actor + " deleted " + post + " by " + other;
            case EVENT_POST_LIKED:       return actor + " liked " + post + " by " + other;
            case EVENT_COMMENT_ADDED:    return actor + " commented on " + post + " by " + other + " (" + comment + ")";
            case EVENT_REPLY_ADDED:      return actor + " replied to " + other + " on " + post + " (" + comment + ")";
            case EVENT_COMMENT_LIKED:    return actor + " liked " + comment + " by " + other + " on " + post;
            case EVENT_COMMENT_DELETED:  return actor + " deleted " + comment + " on " + post;
            case EVENT_FOLLOWED:         return actor + " followed " + other;
            case EVENT_UNFOLLOWED:       return actor + " unfollowed " + other;
            case EVENT_FOLLOW_REQUESTED: return actor + " asked to follow " + other;
            case EVENT_REQUEST_ACCEPTED: return actor + " accepted the follow request of " + other;
            case EVENT_REQUEST_DECLINED: return actor + " declined the follow request of " + other;
            case EVENT_MESSAGE_SENT:     return actor + " sent a message to " + other;
            case EVENT_SOCIETY_JOINED:   return actor + " joined the society " + other;
            case EVENT_SOCIETY_LEFT:     return actor + " left the society " + other;
            case EVENT_GROUP_CREATED:    return actor + " created " + group;
            case EVENT_GROUP_MEMBER_ADDED:    return actor + " added " + other + " to " + group;
            case EVENT_GROUP_MEMBER_REMOVED:
                return event.getActorId() == event.getReceiverId() ? actor + " left " + group
                                                                   : actor + " removed " + other + " from " + group;
            case EVENT_GROUP_MODERATOR_ADDED: return actor + " made " + other + " a moderator of " + group;
            case EVENT_POST_SCHEDULED:   return actor + " scheduled " + post + " to appear later";
            case EVENT_POST_SHARED:      return actor + " sent " + post + " to " + other;
            case EVENT_MESSAGE_UNSENT:   return actor + " unsent a message to " + other;
            case EVENT_MESSAGE_REACTED:  return actor + " reacted to a message from " + other;
            case EVENT_POST_REPORTED:    return actor + " reported " + post + " by " + other;
            case EVENT_STORY_POSTED:     return actor + " posted a story";
            case EVENT_STORY_REPLIED:    return actor + " replied to a story by " + other;
            default:                     return actor + " blocked " + other;
        }
    }

    void onEvent(const Event& event) override {
        if (event.getKind() == EVENT_NOTIFICATIONS_CHANGED) return;   // not an action of a person: nothing to log
        try {
            files.appendLog(kindLabel(event.getKind()), describe(event));
        } catch (const AppException& e) {
            TraceLog(LOG_WARNING, "FASTagram: %s", e.what());   // a missing log line must not stop what the user did
        }
    }
};

#endif
