#ifndef TIME_H
#define TIME_H

#include <cstdio>
#include <ctime>
#include <ostream>
#include <string>
#include "core/ValidationException.h"

// A moment in time: seconds since 1 Jan 1970. A small value class (P7).
// Compares and subtracts through the non-member operators below the class.
class Time {
private:
    long long seconds;

    static std::tm toLocal(long long value) {
        std::time_t t = (std::time_t)value;
        std::tm result = *std::localtime(&t);   // copy at once: localtime reuses one buffer
        return result;
    }

    static std::string twoDigits(int n) { return (n < 10 ? "0" : "") + std::to_string(n); }

    static const char* monthName(int month) {
        static const char* months[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                          "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
        return months[month];
    }

public:
    Time() : seconds(0) {}
    explicit Time(long long value) : seconds(value) {}

    static Time now() { return Time((long long)std::time(nullptr)); }

    long long getSeconds() const { return seconds; }
    Time plusSeconds(long long amount) const { return Time(seconds + amount); }

    // "just now", "5 min ago", "3 h ago", "Yesterday", "12 Mar", "12 Mar 2025"
    std::string label(const Time& current) const {
        long long diff = current.seconds - seconds;
        if (diff < 60) return "just now";
        if (diff < 3600) return std::to_string(diff / 60) + " min ago";

        std::tm then = toLocal(seconds);
        std::tm today = toLocal(current.seconds);
        if (then.tm_year == today.tm_year && then.tm_yday == today.tm_yday)
            return std::to_string(diff / 3600) + " h ago";

        std::tm midnight = today;
        midnight.tm_hour = 0;
        midnight.tm_min = 0;
        midnight.tm_sec = 0;
        long long startOfToday = (long long)std::mktime(&midnight);
        if (seconds >= startOfToday - 86400) return "Yesterday";

        std::string text = std::to_string(then.tm_mday) + " " + monthName(then.tm_mon);
        if (then.tm_year != today.tm_year) text += " " + std::to_string(1900 + then.tm_year);
        return text;
    }

    // The local calendar day as one number (days since 1970), so "one post a day" (X8)
    // can count days: two times on the same date give the same number. Noon is used,
    // so a summer-time change cannot move the day.
    int dayNumber() const {
        std::tm t = toLocal(seconds);
        t.tm_hour = 12;
        t.tm_min = 0;
        t.tm_sec = 0;
        return (int)((long long)std::mktime(&t) / 86400);
    }

    // A moment typed by a person (P10, X7): "2026-12-01 09:30", or a date alone
    // "2027-01-15" (= the start of that day). Throws ValidationException for anything
    // else, including dates that do not exist such as 2026-02-30.
    static Time parse(const std::string& text) {
        int year = 0, month = 0, day = 0, hour = 0, minute = 0;
        char extra = 0;
        int found = std::sscanf(text.c_str(), "%d-%d-%d %d:%d %c", &year, &month, &day, &hour, &minute, &extra);
        if (found != 3 && found != 5)
            throw ValidationException("Write the time as 2026-12-01 09:30, or a date as 2026-12-01");
        if (year < 1970 || year > 2100 || hour < 0 || hour > 23 || minute < 0 || minute > 59)
            throw ValidationException("That date or time does not exist");
        std::tm t = {};
        t.tm_year = year - 1900;
        t.tm_mon = month - 1;
        t.tm_mday = day;
        t.tm_hour = hour;
        t.tm_min = minute;
        t.tm_isdst = -1;   // let the computer decide about summer time
        std::time_t seconds = std::mktime(&t);
        // mktime quietly moves an impossible date (30 Feb becomes 2 Mar): refuse it instead
        if (seconds == (std::time_t)-1 || t.tm_mday != day || t.tm_mon != month - 1 || t.tm_year != year - 1900)
            throw ValidationException("That date or time does not exist");
        return Time((long long)seconds);
    }

    // The local hour (0-23), and the same local day at a whole hour (X9 quiet hours: "today at 07:00").
    int hourOfDay() const { return toLocal(seconds).tm_hour; }
    Time atHour(int hour) const {
        std::tm t = toLocal(seconds);
        t.tm_hour = hour;
        t.tm_min = 0;
        t.tm_sec = 0;
        t.tm_isdst = -1;   // let the computer decide about summer time
        return Time((long long)std::mktime(&t));
    }

    // The local day of the month (1-31) and its month ("Mar"), for a calendar block (X3).
    int dayOfMonth() const { return toLocal(seconds).tm_mday; }
    std::string monthText() const { return monthName(toLocal(seconds).tm_mon); }

    // "2026-11-26 21:30", used by activity.log and exports.
    std::string dateText() const {
        std::tm t = toLocal(seconds);
        return std::to_string(1900 + t.tm_year) + "-" + twoDigits(t.tm_mon + 1) + "-" + twoDigits(t.tm_mday)
             + " " + twoDigits(t.tm_hour) + ":" + twoDigits(t.tm_min);
    }
};

inline bool operator<(const Time& a, const Time& b) { return a.getSeconds() < b.getSeconds(); }
inline bool operator>(const Time& a, const Time& b) { return b < a; }
inline bool operator==(const Time& a, const Time& b) { return a.getSeconds() == b.getSeconds(); }
inline bool operator!=(const Time& a, const Time& b) { return !(a == b); }

// Difference in seconds.
inline long long operator-(const Time& a, const Time& b) { return a.getSeconds() - b.getSeconds(); }

inline std::ostream& operator<<(std::ostream& out, const Time& t) { return out << t.dateText(); }

#endif
