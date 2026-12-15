#ifndef SETTINGSSCREEN_H
#define SETTINGSSCREEN_H

#include "core/AppException.h"
#include "ui/screens/ChangePasswordScreen.h"
#include "ui/screens/DeleteAccountAction.h"
#include "ui/screens/LogOutAction.h"
#include "ui/screens/ReportsScreen.h"
#include "ui/screens/RestoreBackupAction.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/SwitchAccountScreen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Slider.h"
#include "ui/widgets/Toggle.h"

// Screen 11: theme switch (T1), usage-reminder time (T5 setting), calm mode (X9: hide
// like counts, quiet hours from/until with a daily digest, a reminder after long scrolling),
// data (D4: back up now, restore the backup), account actions (change password, switch
// account A7, log out A2, export summary D5, delete account A6) and help.
// Settings are kept in config.txt (Config), so they are the same for every account.
class SettingsScreen : public Screen {
private:
    ScrollView scroll;
    Toggle darkMode;
    Slider usageLimit;
    Button passwordButton;
    Button switchButton;
    Button logOutButton;
    Button exportButton;
    Button deleteButton;
    Button reportsButton;     // I5: only for accounts that canReadReports() (Admin)
    Button shortcutsButton;
    Button aboutButton;
    Toggle hideLikes;          // X9
    Toggle quietHours;
    Slider quietFrom;
    Slider quietUntil;
    Toggle scrollReminder;
    Button backupButton;       // D4
    Button restoreButton;
    float appearanceY;   // where the section headings go, worked out in update()
    float usageY;
    float calmY;
    float dataY;
    float backupLineY;
    float accountY;
    float helpY;

    static const int ROW = 44;

    void heading(const char* text, Rectangle area, float y) const {
        DrawText(text, (int)area.x + 20, (int)y, Theme::FONT_SMALL, Theme::get().getMutedText());
    }

    std::string signedInText() const {
        const Account* me = context.users().findById(context.session().currentUserId());
        return me != nullptr ? "ACCOUNT  -  @" + me->getUsername() : std::string("ACCOUNT");
    }

public:
    explicit SettingsScreen(AppContext& appContext)
        : Screen(appContext), darkMode("Dark mode"), usageLimit("Usage reminder", "min", 5, 240, 5, 60),
          passwordButton("Change password", BUTTON_SECONDARY), switchButton("Switch account", BUTTON_SECONDARY),
          logOutButton("Log out", BUTTON_DANGER), exportButton("Export profile summary", BUTTON_SECONDARY),
          deleteButton("Delete account", BUTTON_DANGER), reportsButton("Reports", BUTTON_SECONDARY),
          shortcutsButton("Keyboard shortcuts", BUTTON_SECONDARY), aboutButton("About FASTagram", BUTTON_SECONDARY),
          hideLikes("Hide like counts"), quietHours("Quiet hours"), quietFrom("Quiet from", "h", 0, 23, 1, 22),
          quietUntil("Quiet until", "h", 0, 23, 1, 7), scrollReminder("Remind me after long scrolling"),
          backupButton("Back up now", BUTTON_SECONDARY), restoreButton("Restore backup", BUTTON_SECONDARY),
          appearanceY(0.0f), usageY(0.0f), calmY(0.0f), dataY(0.0f), backupLineY(0.0f), accountY(0.0f), helpY(0.0f) {
        hideLikes.setTooltip("Posts and comments show no like numbers");
        quietHours.setTooltip("The bell shows no number in these hours; a digest comes after them");
        scrollReminder.setTooltip("A short message after a long scroll through the home feed");
        backupButton.setTooltip("Copy the data and the post pictures to the data_backup folder");
        restoreButton.setTooltip("Put the backup back (everything since then is replaced)");
        darkMode.setTooltip("Switch between the light and dark theme");
        usageLimit.setTooltip("Show a reminder after this much time in the app");
        exportButton.setTooltip("Write data/export_<username>.txt");
        deleteButton.setTooltip("Remove this account and everything it owns");
    }

    std::string title() const override { return "Settings"; }

    // I5: the Reports button is for accounts allowed to read the queue (Admin).
    bool isAdmin() const {
        const Account* me = context.users().findById(context.session().currentUserId());
        return me != nullptr && me->canReadReports();
    }

    // Show the current values every time the screen opens.
    void onShow() override {
        darkMode.setOn(Theme::get().isDark());
        usageLimit.setValue(context.config().getUsageLimitMinutes());
        hideLikes.setOn(context.config().hidesLikeCounts());
        quietHours.setOn(context.config().isQuietHoursOn());
        quietFrom.setValue(context.config().quietHours().getStartHour());
        quietUntil.setValue(context.config().quietHours().getEndHour());
        scrollReminder.setOn(context.config().isScrollReminderOn());
    }

    // A calm-mode switch changed: written to config.txt this frame.
    void saved() {
        context.markSettingsChanged();
        context.screens().showToast("Saved");
    }

    std::string backupLine() const {
        return context.getBackupTime().empty() ? std::string("No backup yet.") : "Last backup: " + context.getBackupTime();
    }

    void update(Rectangle area) override {
        scroll.setBounds(area);
        scroll.update();

        float x = area.x + 20.0f;
        float width = area.width - 40.0f;
        float y = area.y + 16.0f - scroll.getOffset();
        Button* buttons[7] = { &passwordButton, &switchButton, &exportButton, &logOutButton, &deleteButton,
                               &shortcutsButton, &aboutButton };

        appearanceY = y;  y += 30.0f;
        darkMode.setBounds(Rectangle{ x, y, width, (float)ROW });        y += ROW + 16.0f;
        usageY = y;       y += 30.0f;
        usageLimit.setBounds(Rectangle{ x, y, width, 50.0f });          y += 50.0f + 26.0f;
        calmY = y;        y += 30.0f;
        hideLikes.setBounds(Rectangle{ x, y, width, (float)ROW });       y += ROW + 6.0f;
        quietHours.setBounds(Rectangle{ x, y, width, (float)ROW });      y += ROW + 6.0f;
        quietFrom.setBounds(Rectangle{ x, y, width, 50.0f });           y += 50.0f + 6.0f;
        quietUntil.setBounds(Rectangle{ x, y, width, 50.0f });          y += 50.0f + 6.0f;
        scrollReminder.setBounds(Rectangle{ x, y, width, (float)ROW });  y += ROW + 16.0f;
        dataY = y;        y += 30.0f;
        backupLineY = y;  y += 26.0f;
        float half = (width - 12.0f) / 2.0f;
        backupButton.setBounds(Rectangle{ x, y, half, (float)ROW });
        restoreButton.setBounds(Rectangle{ x + half + 12.0f, y, half, (float)ROW });
        y += ROW + 26.0f;
        accountY = y;     y += 30.0f;
        for (int i = 0; i < 5; i++) {
            buttons[i]->setBounds(Rectangle{ x, y, width, (float)ROW });
            y += ROW + 12.0f;
        }
        if (isAdmin()) {   // I5: the Admin queue
            reportsButton.setLabel("Reports (" + std::to_string(context.reports().size()) + ")");
            reportsButton.setBounds(Rectangle{ x, y, width, (float)ROW });
            y += ROW + 12.0f;
        }
        y += 4.0f;
        helpY = y;        y += 30.0f;
        for (int i = 5; i < 7; i++) {
            buttons[i]->setBounds(Rectangle{ x, y, width, (float)ROW });
            y += ROW + 12.0f;
        }
        y += 8.0f;
        scroll.setContentHeight(y - (area.y - scroll.getOffset()));   // total height of everything above

        darkMode.setClip(area);
        usageLimit.setClip(area);
        darkMode.update();
        usageLimit.update();
        Toggle* toggles[3] = { &hideLikes, &quietHours, &scrollReminder };
        for (int i = 0; i < 3; i++) toggles[i]->setClip(area);
        quietFrom.setClip(area);
        quietUntil.setClip(area);
        backupButton.setClip(area);
        restoreButton.setClip(area);
        restoreButton.setEnabled(!context.getBackupTime().empty());
        for (int i = 0; i < 3; i++) toggles[i]->update();
        quietFrom.update();
        quietUntil.update();
        backupButton.update();
        restoreButton.update();
        for (int i = 0; i < 7; i++) {
            buttons[i]->setClip(area);
            buttons[i]->update();
        }
        if (isAdmin()) {
            reportsButton.setClip(area);
            reportsButton.update();
            if (reportsButton.wasClicked()) context.screens().push(new ReportsScreen(context));
        }

        if (darkMode.wasChanged()) {
            Theme::get().setDark(darkMode.isOn());
            context.config().setDarkTheme(darkMode.isOn());
            context.markSettingsChanged();
            context.screens().showToast("Saved");
        }
        if (usageLimit.wasReleased() && usageLimit.getValue() != context.config().getUsageLimitMinutes()) {
            context.config().setUsageLimitMinutes(usageLimit.getValue());
            context.markSettingsChanged();
            context.screens().showToast("Saved");
        }
        // ----- calm mode (X9) -----
        if (hideLikes.wasChanged()) {
            context.config().setHideLikeCounts(hideLikes.isOn());
            saved();
        }
        if (quietHours.wasChanged()) {
            context.config().setQuietHoursOn(quietHours.isOn());
            saved();
        }
        if (quietFrom.wasReleased() || quietUntil.wasReleased()) {
            context.config().setQuietHours(quietFrom.getValue(), quietUntil.getValue());
            saved();
        }
        if (scrollReminder.wasChanged()) {
            context.config().setScrollReminderOn(scrollReminder.isOn());
            saved();
        }
        // ----- data (D4): only asked for here; Application and FileManager do the copying -----
        if (backupButton.wasClicked()) context.requestBackup();
        if (restoreButton.wasClicked())
            context.screens().ask("Restore backup?", "The data goes back to how it was on " + context.getBackupTime()
                                  + ". Everything since then is replaced, and everyone is logged out.", "Restore",
                                  new RestoreBackupAction(context));
        if (passwordButton.wasClicked()) context.screens().push(new ChangePasswordScreen(context));
        if (switchButton.wasClicked()) context.screens().push(new SwitchAccountScreen(context));
        if (logOutButton.wasClicked()) {
            const Account* me = context.users().findById(context.session().currentUserId());
            std::string who = me != nullptr ? "@" + me->getUsername() : std::string("this account");
            context.screens().ask("Log out?", "You will be logged out of " + who + ".", "Log out", new LogOutAction(context));
        }
        if (exportButton.wasClicked()) {
            try {
                std::string path = context.users().exportProfile(context.session().currentUserId(), context.posts());
                context.screens().showMessage("Summary exported", "Your profile summary was written to " + path + ".");
            } catch (const AppException& e) {
                context.screens().showToast(e.what());
            }
        }
        if (deleteButton.wasClicked()) {
            const Account* me = context.users().findById(context.session().currentUserId());
            std::string who = me != nullptr ? "@" + me->getUsername() : std::string("this account");
            context.screens().ask("Delete account?",
                                  "This deletes " + who + " for good: its posts, comments, likes and follows. "
                                  "It cannot be undone.", "Delete", new DeleteAccountAction(context));
        }
        if (shortcutsButton.wasClicked())
            context.screens().showMessage("Keyboard shortcuts",
                "Esc - back\nCtrl+N - new post\nF11 - full screen\nF1 - layout overlay\nTab - next text box");
        if (aboutButton.wasClicked())
            context.screens().showMessage("About FASTagram",
                "A desktop social app for campus life. OOP semester project, C++17 and raylib.");
    }

    void draw(Rectangle area) const override {
        scroll.begin();
        heading("APPEARANCE", area, appearanceY);
        darkMode.draw();
        heading("USAGE", area, usageY);
        usageLimit.draw();
        heading("CALM MODE", area, calmY);
        hideLikes.draw();
        quietHours.draw();
        quietFrom.draw();
        quietUntil.draw();
        scrollReminder.draw();
        heading("DATA", area, dataY);
        DrawText(backupLine().c_str(), (int)area.x + 20, (int)backupLineY, Theme::FONT_SMALL, Theme::get().getText());
        backupButton.draw();
        restoreButton.draw();
        heading(signedInText().c_str(), area, accountY);
        passwordButton.draw();
        switchButton.draw();
        exportButton.draw();
        logOutButton.draw();
        deleteButton.draw();
        if (isAdmin()) reportsButton.draw();
        heading("HELP", area, helpY);
        shortcutsButton.draw();
        aboutButton.draw();
        scroll.end();
        scroll.draw();
    }
};

#endif
