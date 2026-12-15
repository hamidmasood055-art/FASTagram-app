#ifndef POSTDRAFT_H
#define POSTDRAFT_H

#include <string>
#include "core/Time.h"
#include "core/ValidationException.h"

enum PostKind { POST_PHOTO, POST_TEXT, POST_CAROUSEL, POST_POLL, POST_NOTICE, POST_LOST_FOUND, POST_EVENT, POST_VIDEO, POST_KIND_COUNT };

// What the New post form collects (C1). It is not a post yet: PostFactory
// reads it and decides which post class to build, and that class checks
// every rule. Setters return *this so a draft can be filled in one line.
class PostDraft {
public:
    static const int MAX_IMAGES = 5;
    static const int MAX_OPTIONS = 4;

private:
    PostKind kind;
    std::string caption;
    std::string images[MAX_IMAGES];
    int imageCount;
    std::string options[MAX_OPTIONS];
    int optionCount;
    std::string item;
    std::string place;
    bool found;
    std::string title;   // X3 events: title, date and venue
    Time eventDate;
    std::string venue;
    std::string video;   // B1: the saved video's file name (its cover is the first image)
    int groupId;   // 0 = public; a study group's Id (X6: only GroupManager sets it)
    Time visibleFrom;   // Time(0) = at once; later = scheduled (P10) or a time capsule (X7)
    bool capsule;

public:
    explicit PostDraft(PostKind postKind = POST_PHOTO)
        : kind(postKind), imageCount(0), optionCount(0), found(false), groupId(0), capsule(false) {}

    PostDraft& setKind(PostKind postKind) { kind = postKind; return *this; }
    PostDraft& setCaption(const std::string& text) { caption = text; return *this; }
    PostDraft& setItem(const std::string& what) { item = what; return *this; }
    PostDraft& setPlace(const std::string& where) { place = where; return *this; }
    PostDraft& setFound(bool isFound) { found = isFound; return *this; }
    PostDraft& setTitle(const std::string& name) { title = name; return *this; }
    PostDraft& setEventDate(const Time& when) { eventDate = when; return *this; }
    PostDraft& setVenue(const std::string& where) { venue = where; return *this; }
    PostDraft& setVideo(const std::string& fileName) { video = fileName; return *this; }
    PostDraft& setGroup(int group) { groupId = group; return *this; }
    // P10 / X7: appear at this time instead of at once (the post checks it is in the future).
    PostDraft& setVisibleFrom(const Time& when, bool asCapsule) {
        visibleFrom = when;
        capsule = asCapsule;
        return *this;
    }

    PostDraft& addImage(const std::string& name) {
        if (imageCount >= MAX_IMAGES) throw ValidationException("At most 5 pictures");
        images[imageCount] = name;
        imageCount++;
        return *this;
    }

    PostDraft& addOption(const std::string& text) {
        if (optionCount >= MAX_OPTIONS) throw ValidationException("At most 4 options");
        options[optionCount] = text;
        optionCount++;
        return *this;
    }

    PostDraft& clearImages() { imageCount = 0; return *this; }
    PostDraft& clearOptions() { optionCount = 0; return *this; }

    PostKind getKind() const { return kind; }
    const std::string& getCaption() const { return caption; }
    int getImageCount() const { return imageCount; }
    const std::string* getImages() const { return images; }
    int getOptionCount() const { return optionCount; }
    const std::string* getOptions() const { return options; }
    const std::string& getItem() const { return item; }
    const std::string& getPlace() const { return place; }
    bool isFound() const { return found; }
    const std::string& getTitle() const { return title; }
    const Time& getEventDate() const { return eventDate; }
    const std::string& getVenue() const { return venue; }
    const std::string& getVideo() const { return video; }
    int getGroupId() const { return groupId; }
    const Time& getVisibleFrom() const { return visibleFrom; }
    bool isCapsule() const { return capsule; }
};

#endif
