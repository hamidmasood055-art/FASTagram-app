#ifndef SESSION_H
#define SESSION_H

#include "core/IdList.h"

// Answers "who is signed in" for the whole run (A2) and keeps the small list
// of open accounts for Switch account (A7). Owned by Application, passed by
// reference - never a global variable.
class Session {
private:
    int currentId;     // 0 = nobody signed in
    IdList openIds;

public:
    static const int MAX_OPEN = 5;

    Session() : currentId(0) {}

    bool isLoggedIn() const { return currentId != 0; }
    int currentUserId() const { return currentId; }
    const IdList& openAccounts() const { return openIds; }

    // Returns false if the Id is invalid or too many accounts are open.
    bool logIn(int accountId) {
        if (accountId <= 0) return false;
        if (!openIds.contains(accountId)) {
            if (openIds.size() >= MAX_OPEN) return false;
            openIds.add(accountId);
        }
        currentId = accountId;
        return true;
    }

    // Signs out the current account; another open account takes over if there is one.
    void logOut() {
        openIds.remove(currentId);
        currentId = openIds.isEmpty() ? 0 : openIds[0];
    }

    // A7: one call, no password.
    bool switchTo(int accountId) {
        if (!openIds.contains(accountId)) return false;
        currentId = accountId;
        return true;
    }

    // Called when an account is deleted (A6).
    void forget(int accountId) {
        if (accountId == currentId) logOut();
        else openIds.remove(accountId);
    }
};

#endif
