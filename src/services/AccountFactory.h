#ifndef ACCOUNTFACTORY_H
#define ACCOUNTFACTORY_H

#include "core/RecordFactory.h"
#include "models/Account.h"
#include "models/AdminAccount.h"
#include "models/BotAccount.h"
#include "models/FacultyAccount.h"
#include "models/SocietyAccount.h"
#include "models/StudentAccount.h"

// Turns the type tag stored in users.dat into an empty account of the right
// class, which then reads the rest of its record itself (D1).
// This is the only place that maps tags to account classes.
class AccountFactory : public RecordFactory {
public:
    // The caller owns the new account. nullptr for an unknown tag.
    Account* createAccount(unsigned char tag) const {
        switch (tag) {
            case StudentAccount::TAG: return new StudentAccount();
            case FacultyAccount::TAG: return new FacultyAccount();
            case SocietyAccount::TAG: return new SocietyAccount();
            case AdminAccount::TAG:   return new AdminAccount();
            case BotAccount::TAG:     return new BotAccount();
            default:                  return nullptr;
        }
    }

    Record* create(unsigned char tag) const override { return createAccount(tag); }
};

#endif
