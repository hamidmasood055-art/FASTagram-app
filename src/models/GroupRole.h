#ifndef GROUPROLE_H
#define GROUPROLE_H

#include <string>

// What a person may do in a study group (X6). Each role is its own class and
// answers for itself, so the group, the feed and the screens ask the role and
// never ask who the user is ("permissions travel with the role").
// Roles hold no data; StudyGroup::roleOf hands out the one object of each kind.
class GroupRole {
public:
    virtual ~GroupRole() {}

    virtual std::string name() const = 0;
    // Higher ranks may remove lower ones (owner 3 > moderator 2 > member 1 > outsider 0).
    virtual int rank() const = 0;
    virtual bool canSeeFeed() const = 0;
    virtual bool canPost() const = 0;
    virtual bool canAddMember() const = 0;
    virtual bool canRemoveMember() const = 0;
    virtual bool canPromote() const = 0;   // make a member a moderator
    virtual bool canLeave() const = 0;
};

#endif
