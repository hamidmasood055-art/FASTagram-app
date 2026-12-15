#ifndef HIGHLIGHT_H
#define HIGHLIGHT_H

#include <istream>
#include <ostream>
#include <string>
#include "core/BinaryIO.h"
#include "core/IdList.h"
#include "core/Record.h"
#include "core/ValidationException.h"

// A named circle on a profile that keeps some of its owner's stories after they expire
// (R5). It holds the stories' Ids only, never the stories or copies of their pictures:
// aggregation, like a society's member Ids (X5). Stored in stories.dat (tag 2), after
// the stories it names. StoryManager checks that every Id is one of the owner's stories.
class Highlight : public Record {
    friend class StoryFactory;

private:
    static inline int nextId = 1;   // next free highlight Id (saved in config.txt)

    int id;
    int ownerId;
    std::string name;
    IdList stories;   // oldest first, the order they are played in

    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

    // An empty highlight for the factory; read() fills it.
    Highlight() : id(0), ownerId(0) {}

    void setName(const std::string& text) {
        require(text.find_first_not_of(' ') != std::string::npos, "Give the highlight a name");
        require((int)text.length() <= MAX_NAME, "A highlight name must be at most 20 characters");
        name = text;
    }

    void setStories(const IdList& storyIds) {
        require(!storyIds.isEmpty(), "Choose at least one story");
        for (int i = 0; i < storyIds.size(); i++) require(storyIds[i] >= 1, "highlight names a bad story");
        stories = storyIds;
    }

public:
    static const unsigned char TAG = 2;
    static const int MAX_NAME = 20;

    // A new highlight; checked before it takes an Id.
    Highlight(int owner, const std::string& highlightName, const IdList& storyIds) : id(0), ownerId(owner) {
        require(owner >= 1, "a highlight needs an owner");
        setName(highlightName);
        setStories(storyIds);
        id = nextId;
        nextId++;
    }

    Highlight(const Highlight&) = delete;
    Highlight& operator=(const Highlight&) = delete;

    // ----- Id counter (D1) -----
    static int peekNextId() { return nextId; }
    static void setNextId(int value) { nextId = value < 1 ? 1 : value; }
    static void raiseNextIdAbove(int usedId) { if (usedId >= nextId) nextId = usedId + 1; }

    unsigned char typeTag() const override { return TAG; }
    int getId() const override { return id; }
    int getOwnerId() const { return ownerId; }
    const std::string& getName() const { return name; }
    const IdList& getStories() const { return stories; }
    bool holds(int storyId) const { return stories.contains(storyId); }

    // ----- binary record (D1) -----
    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, id);
        BinaryIO::writeInt(out, ownerId);
        BinaryIO::writeString(out, name);
        stories.write(out);
    }

    void read(std::istream& in) override {
        id = BinaryIO::readInt(in);
        require(id >= 1, "highlight Id must be 1 or more");
        ownerId = BinaryIO::readInt(in);
        require(ownerId >= 1, "highlight has no owner");
        setName(BinaryIO::readString(in));
        IdList loaded;
        loaded.read(in);
        setStories(loaded);
    }
};

#endif
