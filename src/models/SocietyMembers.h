#ifndef SOCIETYMEMBERS_H
#define SOCIETYMEMBERS_H

#include "models/Group.h"

// The members of one society (X5): the owner is the SocietyAccount, the members
// are the people who pressed Join. Anyone may join or leave by themselves.
class SocietyMembers : public Group {
    friend class GroupFactory;

private:
    SocietyMembers() : Group() {}

public:
    static const unsigned char TAG = 1;

    explicit SocietyMembers(int societyId) : Group(societyId) { takeId(); }

    unsigned char typeTag() const override { return TAG; }

    void join(int accountId) {
        require(accountId >= 1 && accountId != getOwnerId(), "A society cannot join itself");
        require(!isMember(accountId), "You are already a member");
        addMemberId(accountId);
    }

    void leave(int accountId) { require(removeMemberId(accountId), "You are not a member"); }

    // An account was deleted (A6): it is no longer a member.
    void forget(int accountId) { removeMemberId(accountId); }

    void read(std::istream& in) override {
        Group::read(in);
        require(!isMember(getOwnerId()), "a society cannot be its own member");
    }
};

#endif
