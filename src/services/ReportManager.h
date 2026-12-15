#ifndef REPORTMANAGER_H
#define REPORTMANAGER_H

#include <sstream>
#include <string>
#include "core/Event.h"
#include "core/EventBus.h"
#include "core/EventListener.h"
#include "core/FileException.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/Report.h"
#include "services/Feed.h"
#include "services/FileManager.h"
#include "services/PostManager.h"
#include "services/UserManager.h"

// The Admin queue of reports (I5): owns every report and keeps reports.txt, one line
// per report (FileManager writes it). People report through report(); the rules live
// here (not your own post, only a post you may see, once per person and post). The
// Admin screen only reads the list (size, at). It is an EventListener: a post deleted
// for good takes its reports with it, and so does a deleted account (the reports it made).
class ReportManager : public EventListener {
private:
    FileManager& files;
    EventBus& events;
    const UserManager& users;   // not owned
    const PostManager& posts;   // not owned
    Report* items;              // owned array of values, oldest first
    int count;
    int capacity;
    bool changed;
    int version;                // goes up on every change, so the Admin screen knows

    void touch() {
        changed = true;
        version++;
    }

    void add(const Report& report) {
        if (count == capacity) {
            int newCapacity = capacity * 2;
            Report* bigger = new Report[newCapacity];
            for (int i = 0; i < count; i++) bigger[i] = items[i];
            delete[] items;
            items = bigger;
            capacity = newCapacity;
        }
        items[count] = report;
        count++;
    }

    void removeAt(int index) {
        for (int i = index; i < count - 1; i++) items[i] = items[i + 1];
        count--;
    }

    // Removes every report about this post (postId) or made by this account (reporterId); 0 = ignore.
    void removeWhere(int postId, int reporterId) {
        bool any = false;
        for (int i = count - 1; i >= 0; i--) {
            if ((postId != 0 && items[i].getPostId() == postId) || (reporterId != 0 && items[i].getReporterId() == reporterId)) {
                removeAt(i);
                any = true;
            }
        }
        if (any) touch();
    }

public:
    ReportManager(FileManager& fileManager, EventBus& eventBus, const UserManager& userManager, const PostManager& postManager)
        : files(fileManager), events(eventBus), users(userManager), posts(postManager), items(new Report[8]), count(0),
          capacity(8), changed(false), version(0) {}

    ReportManager(const ReportManager&) = delete;
    ReportManager& operator=(const ReportManager&) = delete;

    ~ReportManager() { delete[] items; }

    // ----- the rules (I5) -----

    bool hasReported(int reporterId, int postId) const {
        for (int i = 0; i < count; i++)
            if (items[i].getReporterId() == reporterId && items[i].getPostId() == postId) return true;
        return false;
    }

    // May this person report this post? Not their own, only a post they may see, and only once.
    bool canReport(int reporterId, int postId) const {
        const Post* post = posts.findById(postId);
        if (post == nullptr || post->getAuthorId() == reporterId || hasReported(reporterId, postId)) return false;
        return Feed::canSee(*post, users.findById(post->getAuthorId()), users.findById(reporterId), Time::now());
    }

    // Adds a report to the queue and announces it (activity.log). The author is not told.
    void report(int postId, int reporterId, ReportReason reason) {
        const Post* post = posts.findById(postId);
        if (post == nullptr) throw ValidationException("That post no longer exists");
        if (post->getAuthorId() == reporterId) throw ValidationException("You cannot report your own post");
        if (hasReported(reporterId, postId)) throw ValidationException("You already reported this post");
        if (!canReport(reporterId, postId)) throw ValidationException("You cannot report this post");
        add(Report(postId, reporterId, reason, Time::now()));
        touch();
        events.publish(Event(EVENT_POST_REPORTED, reporterId, post->getAuthorId(), postId));
    }

    // ----- what the Admin screen reads -----
    int size() const { return count; }
    const Report& at(int index) const {
        if (index < 0 || index >= count) throw ValidationException("report index out of range");
        return items[index];
    }
    int getVersion() const { return version; }

    // ----- EventListener: deleted posts and accounts take their reports with them -----
    void onEvent(const Event& event) override {
        if (event.getKind() == EVENT_POST_DELETED) removeWhere(event.getPostId(), 0);
        else if (event.getKind() == EVENT_ACCOUNT_DELETED) removeWhere(0, event.getActorId());
    }

    // ----- reports.txt -----

    // After users.dat and posts.dat. A line that cannot be read makes the file damaged (kept aside);
    // reports about posts or accounts that no longer exist are dropped (the file is written again).
    void load() {
        count = 0;
        changed = false;
        std::istringstream text(files.loadReportsText());
        std::string line;
        int lineNumber = 0;
        while (std::getline(text, line)) {
            lineNumber++;
            if (line.find_first_not_of(" \r") == std::string::npos || line[0] == '#') continue;
            Report report;
            try {
                std::istringstream fields(line);
                fields >> report;
            } catch (const ValidationException& e) {
                count = 0;
                std::string kept = files.keepDamagedCopy("reports.txt");
                throw FileException("reports.txt is damaged (line " + std::to_string(lineNumber) + ": " + e.what() + "). It was kept as "
                                    + kept + " and the program starts without the reports.");
            }
            bool known = posts.findById(report.getPostId()) != nullptr && users.findById(report.getReporterId()) != nullptr;
            if (!known || hasReported(report.getReporterId(), report.getPostId())) {
                changed = true;   // dropped: written again without it
                continue;
            }
            add(report);
        }
        version++;
    }

    void save() {
        std::ostringstream text;
        text << "# FASTagram reports (I5): post reporter reason date time\n";
        for (int i = 0; i < count; i++) text << items[i] << "\n";
        files.saveReportsText(text.str());
        changed = false;
    }

    void saveIfChanged() { if (changed) save(); }
    bool hasChanges() const { return changed; }
    void markChanged() { changed = true; }
};

#endif
