#ifndef FEEDORDER_H
#define FEEDORDER_H

#include <string>
#include "models/Account.h"
#include "models/Post.h"

// A feed sort order (F4): a small swappable object called like a function
// (a functor). operator() answers "should a come before b?". The feed holds
// whichever order it was given and calls it; a new order never changes Feed.
// An order may also leave posts out (keeps): "Following only" keeps only the
// posts of followed accounts. The usual orders keep everything.
class FeedOrder {
public:
    virtual ~FeedOrder() {}
    virtual bool operator()(const Post& a, const Post& b) const = 0;
    virtual std::string label() const = 0;
    virtual bool keeps(const Post& post, const Account* viewer) const {
        (void)post;
        (void)viewer;
        return true;
    }
};

#endif
