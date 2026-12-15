#ifndef APPCONTEXT_H
#define APPCONTEXT_H

#include "core/Config.h"
#include "core/Session.h"
#include "core/TextToken.h"
#include "services/BadgeService.h"
#include "services/ChatManager.h"
#include "services/GroupManager.h"
#include "services/ImageStore.h"
#include "services/NotificationManager.h"
#include "services/PostManager.h"
#include "services/ReportManager.h"
#include "services/SearchEngine.h"
#include "services/StoryManager.h"
#include "services/UserManager.h"
#include "services/VideoPlayer.h"

class ScreenManager;   // full definition in ScreenManager.h (it includes Screen.h, which includes this)

// What every screen may use, handed to each screen by reference.
// Application owns all of these objects; nothing here is a global variable.
class AppContext {
public:
    // Screens cannot build the whole screen set themselves (that would make
    // their headers include each other), so they ask Application to do it.
    // The same goes for opening a profile: ProfileScreen includes the screens that
    // open profiles (posts, people lists), so they ask instead of including it.
    // A clicked #tag or @name (P6) is asked for the same way: the tag page shows posts,
    // and the post screen would otherwise include the tag page and the other way round.
    // D4: making and restoring the backup is asked for the same way: only Application owns the
    // FileManager and can load every manager again ("no screen ever touches the files directly").
    enum ScreenRequest { REQUEST_NONE, REQUEST_MAIN_WINDOW, REQUEST_LOGIN, REQUEST_PROFILE, REQUEST_LINK,
                         REQUEST_BACKUP, REQUEST_RESTORE };

private:
    Session& sessionRef;
    UserManager& usersRef;
    PostManager& postsRef;
    NotificationManager& notificationsRef;
    ChatManager& chatsRef;
    GroupManager& groupsRef;
    BadgeService& badgesRef;
    SearchEngine& searchRef;
    ReportManager& reportsRef;
    StoryManager& storiesRef;
    ImageStore& imagesRef;
    VideoPlayer& videosRef;
    Config& configRef;
    ScreenManager& screensRef;
    bool settingsChanged;
    ScreenRequest screenRequest;
    int requestedProfile;   // the account whose profile to open (REQUEST_PROFILE)
    TextToken requestedLink;  // the #tag or @name that was clicked (REQUEST_LINK)
    std::string backupTime;   // D4: when the backup was made, "" = none (Application keeps it up to date)

public:
    AppContext(Session& session, UserManager& users, PostManager& posts, NotificationManager& notifications,
               ChatManager& chats, GroupManager& groups, BadgeService& badges, SearchEngine& search, ReportManager& reports,
               StoryManager& stories, ImageStore& images, VideoPlayer& videos,
               Config& config, ScreenManager& screens)
        : sessionRef(session), usersRef(users), postsRef(posts), notificationsRef(notifications), chatsRef(chats),
          groupsRef(groups), badgesRef(badges), searchRef(search), reportsRef(reports), storiesRef(stories), imagesRef(images), videosRef(videos),
          configRef(config), screensRef(screens),
          settingsChanged(false), screenRequest(REQUEST_NONE), requestedProfile(0) {}

    // After a log in, switch or log out: rebuild the tabs for the current user.
    void requestMainWindow() { screenRequest = REQUEST_MAIN_WINDOW; }
    // Nobody is signed in any more: show the login screen.
    void requestLogin() { screenRequest = REQUEST_LOGIN; }

    // Open this account's profile page on top of the current screen (R1).
    void requestProfile(int accountId) {
        screenRequest = REQUEST_PROFILE;
        requestedProfile = accountId;
    }
    int getRequestedProfile() const { return requestedProfile; }

    // A #tag or @name in a caption or comment was clicked (P6): open the tag page or the profile.
    void requestLink(const TextToken& link) {
        screenRequest = REQUEST_LINK;
        requestedLink = link;
    }
    const TextToken& getRequestedLink() const { return requestedLink; }

    // D4: copy the data to the backup folder, or put the backup back (everyone is then logged out).
    void requestBackup() { screenRequest = REQUEST_BACKUP; }
    void requestRestore() { screenRequest = REQUEST_RESTORE; }
    const std::string& getBackupTime() const { return backupTime; }
    void setBackupTime(const std::string& when) { backupTime = when; }

    // Returns the pending request once and clears it.
    ScreenRequest takeScreenRequest() {
        ScreenRequest request = screenRequest;
        screenRequest = REQUEST_NONE;
        return request;
    }

    AppContext(const AppContext&) = delete;
    AppContext& operator=(const AppContext&) = delete;

    Session& session() { return sessionRef; }
    UserManager& users() { return usersRef; }
    PostManager& posts() { return postsRef; }
    NotificationManager& notifications() { return notificationsRef; }
    ChatManager& chats() { return chatsRef; }
    GroupManager& groups() { return groupsRef; }
    BadgeService& badges() { return badgesRef; }
    SearchEngine& search() { return searchRef; }
    ReportManager& reports() { return reportsRef; }   // I5
    StoryManager& stories() { return storiesRef; }    // S1-S4, R5
    ImageStore& images() { return imagesRef; }
    VideoPlayer& videos() { return videosRef; }       // B1
    Config& config() { return configRef; }
    ScreenManager& screens() { return screensRef; }

    // A screen changed a setting: Application writes config.txt this frame.
    void markSettingsChanged() { settingsChanged = true; }

    // Returns true once per change and resets the flag.
    bool takeSettingsChanged() {
        bool was = settingsChanged;
        settingsChanged = false;
        return was;
    }
};

#endif
