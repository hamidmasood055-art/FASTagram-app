#ifndef POSTFACTORY_H
#define POSTFACTORY_H

#include "core/RecordFactory.h"
#include "models/CarouselPost.h"
#include "models/EventPost.h"
#include "models/LostFoundPost.h"
#include "models/NoticePost.h"
#include "models/PhotoPost.h"
#include "models/PollPost.h"
#include "models/PostDraft.h"
#include "models/TextPost.h"
#include "models/VideoPost.h"

// The one place that decides which class a post is (C1, D1):
// from a type tag when loading posts.dat, or from a PostDraft when publishing.
// Adding a post kind changes this class, never a screen.
class PostFactory : public RecordFactory {
public:
    // An empty post for loading; the caller owns it. nullptr for an unknown tag.
    Post* createPost(unsigned char tag) const {
        switch (tag) {
            case PhotoPost::TAG:     return new PhotoPost();
            case TextPost::TAG:      return new TextPost();
            case CarouselPost::TAG:  return new CarouselPost();
            case PollPost::TAG:      return new PollPost();
            case NoticePost::TAG:    return new NoticePost();
            case LostFoundPost::TAG: return new LostFoundPost();
            case EventPost::TAG:     return new EventPost();
            case VideoPost::TAG:     return new VideoPost();
            default:                 return nullptr;
        }
    }

    Record* create(unsigned char tag) const override { return createPost(tag); }

    // A new post from the form. The constructors check every rule and throw
    // ValidationException with a message for the form. The caller owns it.
    Post* build(const PostDraft& draft, int authorId) const {
        switch (draft.getKind()) {
            case POST_PHOTO:
                if (draft.getImageCount() < 1) throw ValidationException("Choose a picture first");
                return new PhotoPost(authorId, draft.getImages()[0], draft.getCaption());
            case POST_TEXT:
                return new TextPost(authorId, draft.getCaption());
            case POST_CAROUSEL:
                return new CarouselPost(authorId, draft.getImages(), draft.getImageCount(), draft.getCaption());
            case POST_POLL:
                return new PollPost(authorId, draft.getCaption(), draft.getOptions(), draft.getOptionCount());
            case POST_NOTICE:
                return new NoticePost(authorId, draft.getCaption());
            case POST_LOST_FOUND:
                return new LostFoundPost(authorId, draft.getItem(), draft.getPlace(), draft.isFound(), draft.getCaption());
            case POST_EVENT:
                return new EventPost(authorId, draft.getTitle(), draft.getEventDate(), draft.getVenue(), draft.getCaption());
            case POST_VIDEO:
                if (draft.getVideo().empty() || draft.getImageCount() < 1) throw ValidationException("Choose a video first");
                return new VideoPost(authorId, draft.getVideo(), draft.getImages()[0], draft.getCaption());
            default:
                throw ValidationException("Unknown kind of post");
        }
    }
};

#endif
