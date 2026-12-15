#ifndef QUIETHOURS_H
#define QUIETHOURS_H

#include <string>
#include "core/Time.h"

// The quiet-hours rule of calm mode (X9), one small value class: quiet from the
// start hour until the end hour, every day (22 -> 7 runs past midnight). The same
// start and end hour means "never quiet". The bell asks contains() to hide its count;
// the daily digest asks when the last quiet stretch began and ended.
class QuietHours {
private:
    int startHour;   // 0-23
    int endHour;     // 0-23

    static int legal(int hour) { return hour < 0 ? 0 : (hour > 23 ? 23 : hour); }
    static std::string twoDigits(int n) { return (n < 10 ? "0" : "") + std::to_string(n); }

public:
    QuietHours(int start, int end) : startHour(legal(start)), endHour(legal(end)) {}

    int getStartHour() const { return startHour; }
    int getEndHour() const { return endHour; }
    bool isEmpty() const { return startHour == endHour; }

    // Is this moment inside the quiet hours?
    bool contains(const Time& moment) const {
        if (isEmpty()) return false;
        int hour = moment.hourOfDay();
        if (startHour < endHour) return hour >= startHour && hour < endHour;
        return hour >= startHour || hour < endHour;   // past midnight
    }

    // The latest moment the quiet hours ended at or before `now` (today's end, or yesterday's).
    Time lastEnd(const Time& now) const {
        Time end = now.atHour(endHour);
        if (end > now) end = now.plusSeconds(-86400).atHour(endHour);
        return end;
    }

    // When the quiet stretch that ended at `end` began.
    Time startBefore(const Time& end) const {
        Time start = end.atHour(startHour);
        if (!(start < end)) start = end.plusSeconds(-86400).atHour(startHour);
        return start;
    }

    // "22:00 - 07:00"
    std::string text() const { return twoDigits(startHour) + ":00 - " + twoDigits(endHour) + ":00"; }
};

#endif
