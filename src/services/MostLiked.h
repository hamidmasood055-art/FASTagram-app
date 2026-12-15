#ifndef MOSTLIKED_H
#define MOSTLIKED_H

#include "services/FeedOrder.h"

// Most liked first; posts with equal likes stay newest first.
class MostLiked : public FeedOrder {
public:
    bool operator()(const Post& a, const Post& b) const override {
        if (a.likeCount() != b.likeCount()) return a.likeCount() > b.likeCount();
        return b < a;
    }
    std::string label() const override { return "Most liked"; }
};

#endif
