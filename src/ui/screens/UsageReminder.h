#ifndef USAGEREMINDER_H
#define USAGEREMINDER_H

#include <string>
#include "core/ClockListener.h"
#include "core/Config.h"
#include "core/Time.h"
#include "ui/screens/ScreenManager.h"

// T5: after the time chosen in Settings ("Usage reminder", in minutes) a reminder
// appears, and again after each further stretch of that length. It is a
// ClockListener: the clock announces each second and the reminder decides for
// itself whether it is time, so no screen has to keep checking.
// It reads the setting at every tick, so a change in Settings counts at once.
class UsageReminder : public ClockListener {
private:
    ScreenManager& screens;
    const Config& config;
    double lastShown;   // program seconds when the last reminder appeared (0 = the program start)
    int shownCount;

public:
    UsageReminder(ScreenManager& screenManager, const Config& settings)
        : screens(screenManager), config(settings), lastShown(0.0), shownCount(0) {}

    UsageReminder(const UsageReminder&) = delete;
    UsageReminder& operator=(const UsageReminder&) = delete;

    void onTick(const Time& now, double runSeconds) override {
        (void)now;
        int minutes = config.getUsageLimitMinutes();
        if (runSeconds - lastShown < minutes * 60.0) return;
        if (screens.isModalOpen()) return;   // never replaces a question being asked; tried again next tick
        lastShown = runSeconds;
        shownCount++;
        int total = (int)(runSeconds / 60.0 + 0.5);
        screens.showMessage("Time for a break?", "You have been using FASTagram for " + std::to_string(total)
                            + (total == 1 ? " minute." : " minutes.") + " You can change this reminder in Settings.");
    }

    int timesShown() const { return shownCount; }
};

#endif
