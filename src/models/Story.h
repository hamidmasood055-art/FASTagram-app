#ifndef STORY_H
#define STORY_H

#include <istream>
#include <ostream>
#include <string>
#include "raylib.h"
#include "core/BinaryIO.h"
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/Record.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "core/ValidationException.h"

// A short-lived picture (S1-S4): its owner, the picture's file name (kept with the post
// pictures, never copied), when it was posted, and the Ids of the people who have seen it.
// A story is ACTIVE for 24 hours after it was posted and EXPIRED after that (S3): the
// rule is isActive(now), asked with the same Time::now() as every time label (P7).
// Expired stories stay in stories.dat, because a highlight (R5) may keep them.
// The story row never remembers what was seen: each ring asks isSeenBy() (S1).
// The owner reads the viewer list (S4). Stored in stories.dat with tag 1.
class Story : public Record {
    friend class StoryFactory;

private:
    static inline int nextId = 1;   // next free story Id (saved in config.txt)

    int id;
    int ownerId;
    std::string imageName;
    Time posted;
    IdList viewers;   // who has seen it (never the owner)

    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

    // An empty story for the factory; read() fills it.
    Story() : id(0), ownerId(0) {}

    void setImage(const std::string& name) {
        require(!name.empty(), "Choose a picture for your story");
        require(name.find('/') == std::string::npos && name.find('\\') == std::string::npos, "story picture has a bad name");
        imageName = name;
    }

public:
    static const unsigned char TAG = 1;
    static const long long LIFETIME = 24 * 60 * 60;   // seconds a story stays active (S3)

    // A new story, posted now; checked before it takes an Id.
    Story(int owner, const std::string& picture) : id(0), ownerId(owner), posted(Time::now()) {
        require(owner >= 1, "a story needs an owner");
        setImage(picture);
        id = nextId;
        nextId++;
    }

    Story(const Story&) = delete;
    Story& operator=(const Story&) = delete;

    // ----- Id counter (D1) -----
    static int peekNextId() { return nextId; }
    static void setNextId(int value) { nextId = value < 1 ? 1 : value; }
    static void raiseNextIdAbove(int usedId) { if (usedId >= nextId) nextId = usedId + 1; }

    unsigned char typeTag() const override { return TAG; }
    int getId() const override { return id; }
    int getOwnerId() const { return ownerId; }
    const std::string& getImageName() const { return imageName; }
    const Time& getPosted() const { return posted; }

    // ----- active or expired (S2, S3) -----
    Time expiresAt() const { return posted.plusSeconds(LIFETIME); }
    bool isActive(const Time& now) const { return now < expiresAt(); }

    // ----- seen (S1) and viewers (S4) -----
    // The owner has always "seen" their own story; nobody else until they open it.
    bool isSeenBy(int accountId) const { return accountId == ownerId || viewers.contains(accountId); }

    // Returns true if this person is a new viewer.
    bool markSeenBy(int accountId) {
        require(accountId >= 1, "Nobody to mark");
        if (accountId == ownerId) return false;
        return viewers.add(accountId);
    }

    const IdList& getViewers() const { return viewers; }
    // A6: a deleted account leaves the viewer list.
    bool forgetViewer(int accountId) { return viewers.remove(accountId); }

    // ----- drawing (S2) -----
    // The owner's avatar, name and "3 h ago" (the same label as posts, P7) at the top of
    // the area, the picture as a square below it.
    void draw(const DrawContext& context) const {
        Rectangle area = context.getArea();
        context.drawAvatar(ownerId, Vector2{ area.x + 30.0f, area.y + 24.0f }, 18.0f);
        DrawText(context.nameOf(ownerId).c_str(), (int)area.x + 58, (int)area.y + 8, Theme::FONT_NORMAL, WHITE);
        std::string when = posted.label(context.getNow());
        if (!isActive(context.getNow())) when += "  -  expired";
        DrawText(when.c_str(), (int)area.x + 58, (int)area.y + 28, Theme::FONT_SMALL - 2, Fade(WHITE, 0.75f));
        float top = area.y + 52.0f;
        float side = area.width;
        if (area.y + area.height - top < side) side = area.y + area.height - top;
        if (side < 0.0f) return;
        context.drawPicture(imageName, Rectangle{ area.x + (area.width - side) / 2.0f, top, side, side });
    }

    // ----- binary record (D1) -----
    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, id);
        BinaryIO::writeInt(out, ownerId);
        BinaryIO::writeString(out, imageName);
        BinaryIO::writeLong(out, posted.getSeconds());
        viewers.write(out);
    }

    void read(std::istream& in) override {
        id = BinaryIO::readInt(in);
        require(id >= 1, "story Id must be 1 or more");
        ownerId = BinaryIO::readInt(in);
        require(ownerId >= 1, "story has no owner");
        setImage(BinaryIO::readString(in));
        posted = Time(BinaryIO::readLong(in));
        require(posted.getSeconds() > 0, "story has no time");
        viewers.read(in);
        require(!viewers.contains(ownerId), "a story's owner is in its viewer list");
    }
};

#endif
