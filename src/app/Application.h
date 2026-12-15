#ifndef APPLICATION_H
#define APPLICATION_H

#include <string>
#include "raylib.h"
#include "core/AppException.h"
#include "core/Clock.h"
#include "core/Config.h"
#include "core/EmojiSheet.h"
#include "core/EventBus.h"
#include "core/Session.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "core/UrduFont.h"
#include "models/Account.h"
#include "models/Chat.h"
#include "models/Group.h"
#include "models/Message.h"
#include "models/Comment.h"
#include "models/FollowRequest.h"
#include "models/Highlight.h"
#include "models/Notification.h"
#include "models/Story.h"
#include "services/ActivityLogger.h"
#include "services/BadgeService.h"
#include "services/ChatManager.h"
#include "services/NotificationManager.h"
#include "services/FileManager.h"
#include "services/GroupManager.h"
#include "services/ImageStore.h"
#include "models/Post.h"
#include "services/PostManager.h"
#include "services/ReportManager.h"
#include "services/SearchEngine.h"
#include "services/StoryManager.h"
#include "services/UserManager.h"
#include "services/VideoPlayer.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/DailyDigest.h"
#include "ui/screens/ExploreScreen.h"
#include "ui/screens/HomeScreen.h"
#include "ui/screens/LoginScreen.h"
#include "ui/screens/NewPostScreen.h"
#include "ui/screens/NotificationScreen.h"
#include "ui/screens/OpenWebLinkAction.h"
#include "ui/screens/ProfileScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/TagScreen.h"
#include "ui/screens/UsageReminder.h"
#include "ui/widgets/Widget.h"

// Creates the managers and the first screens, then runs the main loop.
class Application {
private:
    // Declaration order matters: each member may use the ones above it.
    FileManager files;
    Config config;
    Session session;
    EventBus events;        // every important action is announced here; the listeners below hear it
    Clock clock;            // ticks once a second: scheduled posts (P10, X7) and the usage reminder (T5) hear it
    UserManager users;
    PostManager posts;
    NotificationManager notifications;   // listener: the notification list (N1, N2)
    ActivityLogger logger;               // listener: activity.log (N3)
    ChatManager chats;                   // chats and messages (M1-M3, M6); listens for log-ins (delivered)
    GroupManager groups;                 // society members, study groups (X5, X6), saved collections (P8): groups.dat; listener
    BadgeService badges;                 // streaks and badges (X8), worked out from the posts
    ReportManager reports;               // the Admin queue of reports (I5): reports.txt; listener
    StoryManager stories;                // stories, their viewers and highlights (S1-S4, R5): stories.dat
    SearchEngine search;    // people, captions and tags (Q1, Q2); reads users and posts
    ImageStore images;      // pictures in graphics memory: unloaded before the window closes
    VideoPlayer videos;     // the video on screen (B1); its frames are textures of `images`
    ScreenManager screens;   // its bottom bar hears the EventBus too (F6 unread badge)
    UsageReminder reminder;  // clock listener (T5)
    DailyDigest digest;      // clock listener (X9: what arrived during quiet hours)
    AppContext context;
    std::string problems;       // errors waiting to be shown in a dialog
    std::string lastProblem;    // a save that keeps failing is reported once

    // The one place where errors are reported (D3): written to the console,
    // then shown in a dialog by the main loop.
    void report(const AppException& error) {
        std::string text = error.what();
        if (text == lastProblem) return;
        lastProblem = text;
        TraceLog(LOG_WARNING, "FASTagram: %s", text.c_str());
        if (!problems.empty()) problems += "\n\n";
        problems += text;
    }

    // The exe may run from the project root or from bin/Debug; move to the
    // folder that holds resources/ and data/ so relative paths work.
    void findProjectFolder() const {
        const char* places[4] = { ".", "..", "../..", "../../.." };
        for (int i = 0; i < 4; i++) {
            if (DirectoryExists(TextFormat("%s/resources", places[i]))) {
                ChangeDirectory(places[i]);
                return;
            }
        }
        TraceLog(LOG_WARNING, "FASTagram: resources folder not found, running from %s", GetWorkingDirectory());
    }

    // config.txt is read before anything else; the first run writes the defaults.
    void loadSettings() {
        try {
            files.ensureFolder();
            if (files.hasConfig()) config = files.loadConfig();
            else files.saveConfig(config);
        } catch (const AppException& e) {
            report(e);
            config = Config();
        }
        Theme::get().setDark(config.isDarkTheme());
    }

    void saveSettings() {
        try {
            files.saveConfig(config);
        } catch (const AppException& e) {
            report(e);
        }
    }

    // The Urdu font (B3) and the list of emoji (B4), before the posts: captions are split into
    // runs when they are loaded. Without them the program still works, in plain letters.
    void loadTextResources() {
        try {
            UrduFont::get().load(files.loadResource("resources/fonts/NotoNastaliqUrdu-Regular.ttf"));
        } catch (const AppException& e) {
            report(e);
        }
        try {
            EmojiSheet::get().loadIndex(files.loadResource("resources/emoji/emoji.txt"));
        } catch (const AppException& e) {
            report(e);
        }
    }

    // The emoji pictures go to graphics memory, so this needs the window.
    void loadEmojiPicture() {
        try {
            EmojiSheet::get().loadPicture(files.loadPicture("resources/emoji/twemoji_32.png"));
        } catch (const AppException& e) {
            report(e);
        }
    }

    // Each data file is loaded on its own, so one damaged file does not stop the others.
    void loadData() {
        Account::setNextId(config.getNextId(ID_ACCOUNT));
        Post::setNextId(config.getNextId(ID_POST));
        Comment::setNextId(config.getNextId(ID_COMMENT));
        FollowRequest::setNextId(config.getNextId(ID_REQUEST));
        Notification::setNextId(config.getNextId(ID_NOTIFICATION));
        Chat::setNextId(config.getNextId(ID_CHAT));
        Message::setNextId(config.getNextId(ID_MESSAGE));
        Group::setNextId(config.getNextId(ID_GROUP));
        Story::setNextId(config.getNextId(ID_STORY));
        Highlight::setNextId(config.getNextId(ID_HIGHLIGHT));
        try {
            users.load();
        } catch (const AppException& e) {
            report(e);
        }
        users.ensureBuiltInAccounts();
        try {
            posts.load();
        } catch (const AppException& e) {
            report(e);
        }
        try {
            notifications.load();   // after the accounts and posts it refers to
        } catch (const AppException& e) {
            report(e);
        }
        try {
            chats.load();   // after the accounts it refers to
        } catch (const AppException& e) {
            report(e);
        }
        try {
            groups.load();   // after the accounts it refers to
        } catch (const AppException& e) {
            report(e);
        }
        try {
            reports.load();   // after the accounts and posts it refers to
        } catch (const AppException& e) {
            report(e);
        }
        try {
            stories.load();   // after the accounts it refers to
        } catch (const AppException& e) {
            report(e);
        }
        saveData();
    }

    // Keeps one next-Id counter of config.txt in step; true if it changed.
    bool syncId(IdKind kind, int nextId) {
        if (config.getNextId(kind) == nextId) return false;
        config.setNextId(kind, nextId);
        return true;
    }

    // Writes every manager that changed, then the Id counters in config.txt.
    void saveData() {
        try {
            users.saveIfChanged();
        } catch (const AppException& e) {
            report(e);
        }
        try {
            posts.saveIfChanged();
        } catch (const AppException& e) {
            report(e);
        }
        try {
            notifications.saveIfChanged();
        } catch (const AppException& e) {
            report(e);
        }
        try {
            chats.saveIfChanged();
        } catch (const AppException& e) {
            report(e);
        }
        try {
            groups.saveIfChanged();
        } catch (const AppException& e) {
            report(e);
        }
        try {
            reports.saveIfChanged();
        } catch (const AppException& e) {
            report(e);
        }
        try {
            stories.saveIfChanged();
        } catch (const AppException& e) {
            report(e);
        }
        bool idsChanged = syncId(ID_ACCOUNT, Account::peekNextId());
        idsChanged = syncId(ID_POST, Post::peekNextId()) || idsChanged;
        idsChanged = syncId(ID_COMMENT, Comment::peekNextId()) || idsChanged;
        idsChanged = syncId(ID_REQUEST, FollowRequest::peekNextId()) || idsChanged;
        idsChanged = syncId(ID_NOTIFICATION, Notification::peekNextId()) || idsChanged;
        idsChanged = syncId(ID_CHAT, Chat::peekNextId()) || idsChanged;
        idsChanged = syncId(ID_MESSAGE, Message::peekNextId()) || idsChanged;
        idsChanged = syncId(ID_GROUP, Group::peekNextId()) || idsChanged;
        idsChanged = syncId(ID_STORY, Story::peekNextId()) || idsChanged;
        idsChanged = syncId(ID_HIGHLIGHT, Highlight::peekNextId()) || idsChanged;
        if (idsChanged) saveSettings();
    }

    void log(const std::string& kind, const std::string& text) {
        try {
            files.appendLog(kind, text);
        } catch (const AppException& e) {
            report(e);
        }
    }

    // The five tabs, built fresh for whoever is signed in now.
    void showMainWindow() {
        screens.showMainWindow(new HomeScreen(context), new ExploreScreen(context), new NewPostScreen(context),
                               new NotificationScreen(context), new ProfileScreen(context));
    }

    void showLogin() { screens.showOnly(new LoginScreen(context, false)); }

    // D4: the data files as they are now go to the backup folder (FileManager does the copying).
    void backupData() {
        saveData();   // whatever changed this frame is on disk first
        try {
            files.makeBackup(Time::now());
            context.setBackupTime(files.backupTime());
            log("BACKUP", "data backed up to " + files.backupFolder());
            screens.showToast("Backup saved");
        } catch (const AppException& e) {
            report(e);
        }
    }

    // D4: the backup is put back and every manager loads again, as at the start of the program.
    // Accounts may be different afterwards, so everyone is logged out and the login screen shows.
    void restoreData() {
        screens.closeAll();   // a waiting undo is made final first (the files are replaced next)
        saveData();
        try {
            files.restoreBackup();
        } catch (const AppException& e) {
            report(e);
            showLogin();
            return;
        }
        while (session.isLoggedIn()) session.forget(session.currentUserId());
        search.forgetAll();
        loadSettings();   // config.txt came back too (theme, calm mode, the next Ids)
        loadData();
        log("RESTORE", "data restored from the backup of " + files.backupTime());
        showLogin();
        // a toast, not a dialog: a dialog would cover the new login screen before it was ever laid out
        screens.showToast("Backup of " + files.backupTime() + " restored. Log in again.");
    }

    // Screens ask for the screen set to change after log in / switch / log out.
    void applyScreenRequest() {
        AppContext::ScreenRequest request = context.takeScreenRequest();
        if (request == AppContext::REQUEST_MAIN_WINDOW) {
            if (session.isLoggedIn()) showMainWindow();
            else showLogin();
        } else if (request == AppContext::REQUEST_LOGIN) {
            showLogin();
        } else if (request == AppContext::REQUEST_PROFILE && session.isLoggedIn()) {
            screens.push(new ProfileScreen(context, context.getRequestedProfile()));
        } else if (request == AppContext::REQUEST_LINK && session.isLoggedIn()) {
            openLink(context.getRequestedLink());
        } else if (request == AppContext::REQUEST_BACKUP) {
            backupData();
        } else if (request == AppContext::REQUEST_RESTORE) {
            restoreData();
        }
    }

    // P6: a #tag opens its tag page, an @name the profile of that account (if there is one).
    // B8: a web address opens in the browser, after asking.
    void openLink(const TextToken& link) {
        if (link.getKind() == TOKEN_WEB) {
            std::string address = link.value();
            if (address.length() > 60) address = address.substr(0, 57) + "...";
            screens.ask("Open this link?", "It opens in your browser:\n" + address, "Open", new OpenWebLinkAction(link.value()));
            return;
        }
        if (link.getKind() == TOKEN_TAG) {
            screens.push(new TagScreen(context, link.value()));
            return;
        }
        const Account* person = users.findByUsername(link.value());
        if (person != nullptr) screens.push(new ProfileScreen(context, person->getId()));
        else screens.showToast("No account called " + link.getText());
    }

    void frame() {
        Widget::beginFrame();
        screens.update();
        Widget::endFrame();
        applyScreenRequest();
        clock.update(Time::now(), GetTime());   // a new second: the clock listeners hear it
        chats.update(GetTime());   // the practice partner answers when its delay is over (M6)

        if (context.takeSettingsChanged()) saveSettings();   // written when something changes
        saveData();
        videos.update(GetFrameTime());   // B1: the next frame of the video on screen
        images.syncWith(posts);   // load the pictures of new posts
        images.syncAvatars(users);  // and new avatars
        images.syncChats(chats);    // and new chat photos
        images.syncStories(stories);  // and new story pictures
        if (!problems.empty() && !screens.isModalOpen()) {
            screens.showMessage("Something went wrong", problems);
            problems = "";
        }

        BeginDrawing();
        ClearBackground(Theme::get().getWindow());
        screens.draw();
        Widget::drawTooltip();
        EndDrawing();
    }

public:
    // The listeners are subscribed here; they live as long as the bus (members of the same object).
    Application()
        : files("data"), users(files, events), posts(files, events), notifications(files, events, users, posts),
          logger(files, users), chats(files, events, users), groups(files, events, users), badges(users, posts),
          reports(files, events, users, posts), stories(files, events, users), search(users, posts), images(files),
          videos(files, images),
          reminder(screens, config), digest(screens, config, session, notifications),
          context(session, users, posts, notifications, chats, groups, badges, search, reports, stories, images, videos,
                  config, screens) {
        events.subscribe(notifications);
        events.subscribe(logger);
        events.subscribe(chats);
        events.subscribe(groups);                     // P8: a deleted post leaves every collection
        events.subscribe(reports);                    // I5: deleted posts and accounts take their reports
        events.subscribe(screens.unreadListener());   // F6: the bell hears that the list changed
        screens.watchUnread(notifications, session, &config);   // X9: quiet hours hide the number
        clock.subscribe(posts);
        clock.subscribe(reminder);
        clock.subscribe(digest);
    }

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void run() {
        findProjectFolder();
        loadSettings();
        loadTextResources();
        loadData();
        context.setBackupTime(files.backupTime());   // D4: Settings shows when the backup was made
        log("START", "program started");

        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
        InitWindow(config.getWindowWidth(), config.getWindowHeight(), "FASTagram");
        SetWindowMinSize(Config::MIN_WIDTH, Config::MIN_HEIGHT);
        loadEmojiPicture();
        SetExitKey(KEY_NULL);   // Esc means "back" (F3), not "quit"
        showLogin();            // the program opens on the login screen

        while (!WindowShouldClose()) frame();

        // Written once more when the program closes.
        if (!IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) && !IsWindowFullscreen() && !IsWindowMaximized())
            config.setWindowSize(GetScreenWidth(), GetScreenHeight());
        screens.closeAll();      // first: a waiting undo is made final here, and that change must be saved below
        users.markChanged();
        posts.markChanged();
        notifications.markChanged();
        chats.markChanged();
        groups.markChanged();
        reports.markChanged();
        stories.markChanged();
        saveData();
        saveSettings();
        log("EXIT", "program closed");
        EmojiSheet::get().unload();
        UrduFont::get().unload();
        videos.stop();
        images.unloadAll();      // pictures use the window, so they go before it closes
        CloseWindow();
    }
};

#endif
