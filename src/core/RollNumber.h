#ifndef ROLLNUMBER_H
#define ROLLNUMBER_H

#include <ostream>
#include <string>
#include "core/ValidationException.h"

// A FAST roll number such as i26-1234 (X1): campus letter (i, l, k, p, f),
// two-digit year, a dash, four digits. It validates itself.
// An empty RollNumber means "this account has none" (Faculty, Society...).
class RollNumber {
private:
    std::string value;

    static bool isDigit(char c) { return c >= '0' && c <= '9'; }

public:
    RollNumber() : value("") {}

    explicit RollNumber(const std::string& text) : value(normalise(text)) {
        if (!isValid(value)) throw ValidationException("Roll number must look like i26-1234");
    }

    // Lower-case, so I26-1234 and i26-1234 are the same number.
    static std::string normalise(const std::string& text) {
        std::string result = text;
        for (int i = 0; i < (int)result.length(); i++)
            if (result[i] >= 'A' && result[i] <= 'Z') result[i] = (char)(result[i] - 'A' + 'a');
        return result;
    }

    static bool isValid(const std::string& text) {
        std::string t = normalise(text);
        if (t.length() != 8) return false;
        if (t[0] != 'i' && t[0] != 'l' && t[0] != 'k' && t[0] != 'p' && t[0] != 'f') return false;
        if (!isDigit(t[1]) || !isDigit(t[2])) return false;
        if (t[3] != '-') return false;
        for (int i = 4; i < 8; i++)
            if (!isDigit(t[i])) return false;
        return true;
    }

    const std::string& text() const { return value; }
    bool isEmpty() const { return value.empty(); }
};

inline bool operator==(const RollNumber& a, const RollNumber& b) { return a.text() == b.text(); }
inline bool operator!=(const RollNumber& a, const RollNumber& b) { return !(a == b); }

// Writes "-" for an empty number, as users_index.txt expects.
inline std::ostream& operator<<(std::ostream& out, const RollNumber& r) {
    return out << (r.isEmpty() ? std::string("-") : r.text());
}

#endif
