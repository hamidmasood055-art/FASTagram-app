#ifndef FACULTYACCOUNT_H
#define FACULTYACCOUNT_H

#include "models/Account.h"

// A teacher: belongs to a department and may post notices (X2).
class FacultyAccount : public Account {
    friend class AccountFactory;

private:
    std::string department;

    FacultyAccount() : Account() {}

public:
    static const unsigned char TAG = 2;
    static const int MAX_DEPARTMENT = 40;

    FacultyAccount(const std::string& user, const std::string& display, const std::string& password,
                   const std::string& dept)
        : Account(user, display, password) {
        setDepartment(dept);
    }

    const std::string& getDepartment() const { return department; }

    void setDepartment(const std::string& text) {
        require(!text.empty(), "Department cannot be empty");
        require((int)text.length() <= MAX_DEPARTMENT, "Department must be at most 40 characters");
        department = text;
    }

    unsigned char typeTag() const override { return TAG; }
    std::string badgeLabel() const override { return "Faculty"; }
    bool canPostNotice() const override { return true; }

    void write(std::ostream& out) const override {
        Account::write(out);
        BinaryIO::writeString(out, department);
    }

    void read(std::istream& in) override {
        Account::read(in);
        setDepartment(BinaryIO::readString(in));
    }
};

#endif
