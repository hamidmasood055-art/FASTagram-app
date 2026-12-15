#ifndef MODERATORROLE_H
#define MODERATORROLE_H

#include "models/GroupRole.h"

// Helps the owner run the study group (X6): adds and removes members, but cannot
// make moderators.
class ModeratorRole : public GroupRole {
public:
    std::string name() const override { return "Moderator"; }
    int rank() const override { return 2; }
    bool canSeeFeed() const override { return true; }
    bool canPost() const override { return true; }
    bool canAddMember() const override { return true; }
    bool canRemoveMember() const override { return true; }
    bool canPromote() const override { return false; }
    bool canLeave() const override { return true; }
};

#endif
