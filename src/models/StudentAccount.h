#ifndef STUDENTACCOUNT_H
#define STUDENTACCOUNT_H

#include "models/Account.h"

// A student: the only kind with a roll number (X1).
class StudentAccount : public Account {
    friend class AccountFactory;   // only the factory may make an empty one for loading

private:
    RollNumber rollNumber;

    StudentAccount() : Account() {}

public:
    static const unsigned char TAG = 1;

    StudentAccount(const std::string& user, const std::string& display, const std::string& password,
                   const RollNumber& roll)
        : Account(user, display, password), rollNumber(roll) {
        require(!roll.isEmpty(), "Students need a roll number");
    }

    unsigned char typeTag() const override { return TAG; }
    std::string badgeLabel() const override { return "Student"; }
    RollNumber getRollNumber() const override { return rollNumber; }

    void write(std::ostream& out) const override {
        Account::write(out);
        BinaryIO::writeString(out, rollNumber.text());
    }

    void read(std::istream& in) override {
        Account::read(in);
        rollNumber = RollNumber(BinaryIO::readString(in));   // the constructor re-checks the format
    }
};

#endif
