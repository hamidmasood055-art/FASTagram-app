#ifndef ADMINACCOUNT_H
#define ADMINACCOUNT_H

#include "models/Account.h"

// Moderator of the app: may delete any post (P5) and reads the report queue (I5).
class AdminAccount : public Account {
    friend class AccountFactory;

private:
    AdminAccount() : Account() {}

public:
    static const unsigned char TAG = 4;

    AdminAccount(const std::string& user, const std::string& display, const std::string& password)
        : Account(user, display, password) {}

    unsigned char typeTag() const override { return TAG; }
    bool canBeDeleted() const override { return false; }   // built in: always exists (A6)
    std::string badgeLabel() const override { return "Admin"; }
    bool canPostNotice() const override { return true; }
    bool canDeleteAnyPost() const override { return true; }
    bool canReadReports() const override { return true; }
};

#endif
