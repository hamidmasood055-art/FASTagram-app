#ifndef COMMENTFACTORY_H
#define COMMENTFACTORY_H

#include "core/RecordFactory.h"
#include "models/Comment.h"

// Creates empty comments while comments.dat is loaded (D1). Comments have one
// kind today (tag 1); a new kind would be added here only.
class CommentFactory : public RecordFactory {
public:
    Record* create(unsigned char tag) const override {
        if (tag == Comment::TAG) return new Comment();
        return nullptr;
    }
};

#endif
