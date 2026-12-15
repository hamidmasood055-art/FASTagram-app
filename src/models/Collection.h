#ifndef COLLECTION_H
#define COLLECTION_H

#include <istream>
#include <ostream>
#include <string>
#include "core/BinaryIO.h"
#include "core/IdList.h"
#include "models/Group.h"

// Saved posts of one person (P8). A collection holds post Ids, never copies of the
// posts: aggregation, not duplication. Each person has one default collection (empty
// name, shown as "All saved") holding everything they saved, and may make named ones;
// a post put into a named collection is in the default one too. Stored in groups.dat
// (tag 3) with the other groups; the owner is the person, the member list stays empty.
class Collection : public Group {
    friend class GroupFactory;

private:
    std::string name;   // "" = the default collection
    IdList posts;

    Collection() : Group() {}

    void setName(const std::string& text) {
        require((int)text.length() <= MAX_NAME, "A collection name must be at most 30 characters");
        require(text.empty() || text.find_first_not_of(' ') != std::string::npos, "Give the collection a name");
        name = text;
    }

public:
    static const unsigned char TAG = 3;
    static const int MAX_NAME = 30;

    // name "" makes the person's default collection.
    Collection(int owner, const std::string& collectionName) : Group(owner) {
        setName(collectionName);
        takeId();
    }

    unsigned char typeTag() const override { return TAG; }

    const std::string& getName() const { return name; }
    bool isDefault() const { return name.empty(); }
    std::string displayName() const { return name.empty() ? std::string("All saved") : name; }

    const IdList& getPosts() const { return posts; }
    bool contains(int postId) const { return posts.contains(postId); }
    int postCount() const { return posts.size(); }

    // Each returns false when nothing changed (already in / not in).
    bool add(int postId) {
        require(postId >= 1, "That post does not exist");
        return posts.add(postId);
    }
    bool remove(int postId) { return posts.remove(postId); }

    void write(std::ostream& out) const override {
        Group::write(out);
        BinaryIO::writeString(out, name);
        posts.write(out);
    }

    void read(std::istream& in) override {
        Group::read(in);
        require(memberCount() == 0, "a collection has no members");
        setName(BinaryIO::readString(in));
        posts.read(in);
    }
};

#endif
