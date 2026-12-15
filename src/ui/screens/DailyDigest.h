#ifndef DAILYDIGEST_H
#define DAILYDIGEST_H

#include <string>
#include "core/ClockListener.h"
#include "core/Config.h"
#include "core/IdList.h"
#include "core/QuietHours.h"
#include "core/Session.h"
#include "core/Time.h"
#include "services/NotificationManager.h"
#include "ui/screens/ScreenManager.h"

// The daily digest of calm mode (X9), a small piece of its own: a ClockListener. While quiet
// hours are on, the bell shows no number (BottomBar asks the QuietHours rule); once they are
// over, the first tick with someone signed in shows one summary of the notifications that
// arrived meanwhile and are still unread. Once a day for each account (a switched-to account
// gets its own); nothing is shown when nothing arrived. It waits while another dialog is open.
class DailyDigest : public ClockListener {
private:
    ScreenManager& screens;
    const Config& config;
    const Session& session;
    const NotificationManager& notifications;
    int digestDay;     // the day (Time::dayNumber) of the quiet stretch the digests below are for
    IdList shownFor;   // accounts that have had that day's digest
    int shownCount;

public:
    DailyDigest(ScreenManager& screenManager, const Config& settings, const Session& who, const NotificationManager& list)
        : screens(screenManager), config(settings), session(who), notifications(list), digestDay(-1), shownCount(0) {}

    DailyDigest(const DailyDigest&) = delete;
    DailyDigest& operator=(const DailyDigest&) = delete;

    void onTick(const Time& now, double runSeconds) override {
        (void)runSeconds;
        int me = session.currentUserId();
        QuietHours quiet = config.quietHours();
        if (!config.isQuietHoursOn() || me == 0 || quiet.isEmpty() || quiet.contains(now)) return;
        Time end = quiet.lastEnd(now);
        if (end.dayNumber() != digestDay) {   // a new day's quiet stretch: nobody has had its digest yet
            digestDay = end.dayNumber();
            shownFor.clear();
        }
        if (shownFor.contains(me) || screens.isModalOpen()) return;   // a dialog is open: tried again next tick
        shownFor.add(me);
        int count = notifications.unreadBetween(me, quiet.startBefore(end), end);
        if (count == 0) return;
        shownCount++;
        screens.showMessage("Your daily digest", std::to_string(count) + (count == 1 ? " notification" : " notifications")
                            + " arrived during your quiet hours (" + quiet.text()
                            + "). Open the bell to see " + (count == 1 ? "it." : "them."));
    }

    int timesShown() const { return shownCount; }
};

#endif
