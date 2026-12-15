#ifndef OUTSIDERROLE_H
#define OUTSIDERROLE_H

#include "models/GroupRole.h"

// Someone who is not in the study group: the group is private (X6), so they may
// do nothing, not even see its feed.
class OutsiderRole : public GroupRole {
public:
    std::string name() const override { return "Not a member"; }
    int rank() const override { return 0; }
    bool canSeeFeed() const override { return false; }
    bool canPost() const override { return false; }
    bool canAddMember() const override { return false; }
    bool canRemoveMember() const override { return false; }
    bool canPromote() const override { return false; }
    bool canLeave() const override { return false; }
};

#endif
