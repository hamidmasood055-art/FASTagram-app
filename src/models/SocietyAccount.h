#ifndef SOCIETYACCOUNT_H
#define SOCIETYACCOUNT_H

#include "models/Account.h"

// A campus society: posts as the society and may post notices (X2, X5).
// People join and leave it; GroupManager keeps its member Ids in groups.dat.
class SocietyAccount : public Account {
    friend class AccountFactory;

private:
    SocietyAccount() : Account() {}

public:
    static const unsigned char TAG = 3;

    SocietyAccount(const std::string& user, const std::string& display, const std::string& password)
        : Account(user, display, password) {}

    unsigned char typeTag() const override { return TAG; }
    std::string badgeLabel() const override { return "Society"; }
    bool canPostNotice() const override { return true; }
    bool hasMembers() const override { return true; }
};

#endif
