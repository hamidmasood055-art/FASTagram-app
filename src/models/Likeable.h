#ifndef LIKEABLE_H
#define LIKEABLE_H

#include <istream>
#include <ostream>
#include "core/IdList.h"

// Something people can like: posts (I1) and comments (I3) share this once.
// The list of likers and the count can never disagree: the count IS the list size.
class Likeable {
private:
    IdList likers;

protected:
    void writeLikes(std::ostream& out) const { likers.write(out); }
    void readLikes(std::istream& in) { likers.read(in); }

public:
    virtual ~Likeable() {}

    // Returns true if the user now likes it, false if the like was removed.
    bool toggleLike(int userId) {
        if (likers.remove(userId)) return false;
        likers.add(userId);
        return true;
    }

    int likeCount() const { return likers.size(); }
    bool isLikedBy(int userId) const { return likers.contains(userId); }
    void removeLikesBy(int userId) { likers.remove(userId); }   // used when an account is deleted (A6)
};

#endif
