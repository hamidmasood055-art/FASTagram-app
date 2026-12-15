#ifndef REPORT_H
#define REPORT_H

#include <istream>
#include <ostream>
#include <string>
#include "core/Time.h"
#include "core/ValidationException.h"

// The reasons a person can choose when reporting a post (I5).
enum ReportReason { REPORT_SPAM, REPORT_HARASSMENT, REPORT_FALSE_INFO, REPORT_INAPPROPRIATE, REPORT_OTHER, REPORT_REASON_COUNT };

// One report (I5): which post, who reported it, why, and when. A small value class;
// ReportManager keeps the list. In reports.txt (handbook section 5: "reported post,
// reporter and reason") each report is one line a person can read:
//     4 7 spam 2026-11-29 22:15        (post Id, reporter Id, reason, date and time)
// written by operator<< and read back by operator>>, like config.txt.
class Report {
private:
    int postId;
    int reporterId;
    ReportReason reason;
    Time when;

    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

public:
    Report() : postId(0), reporterId(0), reason(REPORT_OTHER) {}

    Report(int post, int reporter, ReportReason why, const Time& at) : postId(post), reporterId(reporter), reason(why), when(at) {
        require(post >= 1 && reporter >= 1, "A report needs a post and a reporter");
        require(why >= 0 && why < REPORT_REASON_COUNT, "Choose a reason");
    }

    int getPostId() const { return postId; }
    int getReporterId() const { return reporterId; }
    ReportReason getReason() const { return reason; }
    const Time& getTime() const { return when; }

    // The words shown on screen, and the one word written in reports.txt.
    static std::string reasonLabel(ReportReason why) {
        static const char* labels[REPORT_REASON_COUNT] = { "Spam", "Harassment", "False information", "Inappropriate", "Other" };
        return why >= 0 && why < REPORT_REASON_COUNT ? labels[why] : "Other";
    }
    static std::string reasonWord(ReportReason why) {
        static const char* words[REPORT_REASON_COUNT] = { "spam", "harassment", "false_information", "inappropriate", "other" };
        return why >= 0 && why < REPORT_REASON_COUNT ? words[why] : "other";
    }
    // The reason a word stands for; REPORT_REASON_COUNT if it is not one of them.
    static ReportReason reasonFromWord(const std::string& word) {
        for (int i = 0; i < REPORT_REASON_COUNT; i++)
            if (reasonWord((ReportReason)i) == word) return (ReportReason)i;
        return REPORT_REASON_COUNT;
    }
};

// "4 7 spam 2026-11-29 22:15"
inline std::ostream& operator<<(std::ostream& out, const Report& report) {
    return out << report.getPostId() << " " << report.getReporterId() << " " << Report::reasonWord(report.getReason()) << " "
               << report.getTime().dateText();
}

// Reads one report; a wrong line throws ValidationException (the file is then damaged).
inline std::istream& operator>>(std::istream& in, Report& report) {
    int post = 0;
    int reporter = 0;
    std::string word;
    std::string date;
    std::string clock;
    if (!(in >> post >> reporter >> word >> date >> clock)) throw ValidationException("a report line is not complete");
    ReportReason why = Report::reasonFromWord(word);
    if (why == REPORT_REASON_COUNT) throw ValidationException("a report has an unknown reason: " + word);
    report = Report(post, reporter, why, Time::parse(date + " " + clock));
    return in;
}

#endif
