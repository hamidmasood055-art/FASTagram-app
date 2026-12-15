#ifndef NEWESTFIRST_H
#define NEWESTFIRST_H

#include "services/FeedOrder.h"

// Newest posts first: uses the posts' own operator< (older < newer).
class NewestFirst : public FeedOrder {
public:
    bool operator()(const Post& a, const Post& b) const override { return b < a; }
    std::string label() const override { return "Newest"; }
};

#endif
