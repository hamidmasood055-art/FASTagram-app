#ifndef TAGINDEX_H
#define TAGINDEX_H

#include <ostream>
#include <string>
#include "core/IdList.h"
#include "core/ValidationException.h"

// Which posts use each hashtag (Q2): written to tags.txt as
// "#tag id id id". Rebuilt from the posts on every change, so a damaged
// tags.txt is always repaired.
class TagIndex {
private:
    std::string* tags;   // owned
    IdList* ids;         // owned: ids[i] are the posts with tags[i]
    int count;
    int capacity;

    void grow() {
        int newCapacity = capacity * 2;
        std::string* biggerTags = new std::string[newCapacity];
        IdList* biggerIds = new IdList[newCapacity];
        for (int i = 0; i < count; i++) {
            biggerTags[i] = tags[i];
            biggerIds[i] = ids[i];   // IdList copy assignment makes a deep copy
        }
        delete[] tags;
        delete[] ids;
        tags = biggerTags;
        ids = biggerIds;
        capacity = newCapacity;
    }

    int indexOf(const std::string& tag) const {
        for (int i = 0; i < count; i++)
            if (tags[i] == tag) return i;
        return -1;
    }

public:
    TagIndex() : tags(new std::string[8]), ids(new IdList[8]), count(0), capacity(8) {}

    TagIndex(const TagIndex&) = delete;
    TagIndex& operator=(const TagIndex&) = delete;

    ~TagIndex() {
        delete[] tags;
        delete[] ids;
    }

    void clear() {
        for (int i = 0; i < count; i++) ids[i].clear();
        count = 0;
    }

    // tag: lower case, without '#'.
    void add(const std::string& tag, int postId) {
        int index = indexOf(tag);
        if (index < 0) {
            if (count == capacity) grow();
            index = count;
            tags[index] = tag;
            ids[index].clear();
            count++;
        }
        ids[index].add(postId);
    }

    // nullptr when no post uses the tag.
    const IdList* find(const std::string& tag) const {
        int index = indexOf(tag);
        return index < 0 ? nullptr : &ids[index];
    }

    int size() const { return count; }

    const std::string& tagAt(int index) const {
        if (index < 0 || index >= count) throw ValidationException("tag index out of range");
        return tags[index];
    }

    const IdList& idsAt(int index) const {
        if (index < 0 || index >= count) throw ValidationException("tag index out of range");
        return ids[index];
    }
};

// tags.txt: one line per tag.
inline std::ostream& operator<<(std::ostream& out, const TagIndex& index) {
    for (int i = 0; i < index.size(); i++) {
        out << "#" << index.tagAt(i);
        for (int j = 0; j < index.idsAt(i).size(); j++) out << " " << index.idsAt(i)[j];
        out << "\n";
    }
    return out;
}

#endif
