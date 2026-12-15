#ifndef MEMBERROLE_H
#define MEMBERROLE_H

#include "models/GroupRole.h"

// An ordinary member of a study group (X6): reads and writes in its feed, may leave.
class MemberRole : public GroupRole {
public:
    std::string name() const override { return "Member"; }
    int rank() const override { return 1; }
    bool canSeeFeed() const override { return true; }
    bool canPost() const override { return true; }
    bool canAddMember() const override { return false; }
    bool canRemoveMember() const override { return false; }
    bool canPromote() const override { return false; }
    bool canLeave() const override { return true; }
};

#endif
