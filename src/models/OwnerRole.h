#ifndef OWNERROLE_H
#define OWNERROLE_H

#include "models/GroupRole.h"

// The person who made the study group (X6): may do everything, but cannot leave
// (the group would have nobody in charge).
class OwnerRole : public GroupRole {
public:
    std::string name() const override { return "Owner"; }
    int rank() const override { return 3; }
    bool canSeeFeed() const override { return true; }
    bool canPost() const override { return true; }
    bool canAddMember() const override { return true; }
    bool canRemoveMember() const override { return true; }
    bool canPromote() const override { return true; }
    bool canLeave() const override { return false; }
};

#endif
