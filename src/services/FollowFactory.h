#ifndef FOLLOWFACTORY_H
#define FOLLOWFACTORY_H

#include "core/RecordFactory.h"
#include "models/FollowLink.h"
#include "models/FollowRequest.h"

// Creates empty records while follows.dat is loaded (D1): tag 1 = a link
// (follow, block, mute, restrict), tag 2 = a follow request.
class FollowFactory : public RecordFactory {
public:
    Record* create(unsigned char tag) const override {
        if (tag == FollowLink::TAG) return new FollowLink();
        if (tag == FollowRequest::TAG) return new FollowRequest();
        return nullptr;
    }
};

#endif
