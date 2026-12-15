#ifndef BOTACCOUNT_H
#define BOTACCOUNT_H

#include "models/Account.h"

// The built-in practice partner (M6): an account like any other that cannot
// log in and answers chat messages by itself.
class BotAccount : public Account {
    friend class AccountFactory;

private:
    BotAccount() : Account() {}

public:
    static const unsigned char TAG = 5;

    // A random password nobody knows; canLogIn() is false anyway.
    BotAccount(const std::string& user, const std::string& display)
        : Account(user, display, PasswordHasher::makeSalt()) {}

    unsigned char typeTag() const override { return TAG; }
    bool canBeDeleted() const override { return false; }   // built in: always exists (A6)
    std::string badgeLabel() const override { return "Bot"; }
    bool canLogIn() const override { return false; }

    // The same message always gets the same reply; a photo arrives as "" (no text).
    std::string autoReply(const std::string& incoming) const override {
        static const char* replies[5] = {
            "Nice! Tell me more.",
            "Haha, that's a good one.",
            "I'm just a practice bot, but I'm listening!",
            "Sounds like a busy day on campus.",
            "Got it. Try sending me a photo next!"
        };
        if (incoming.empty()) return "Nice picture! Thanks for sharing.";
        int sum = 0;
        for (int i = 0; i < (int)incoming.length(); i++) sum += (unsigned char)incoming[i];
        return replies[sum % 5];
    }
};

#endif
