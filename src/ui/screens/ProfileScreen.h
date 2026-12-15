#ifndef PROFILESCREEN_H
#define PROFILESCREEN_H

#include <string>
#include "core/ValidationException.h"
#include "services/Feed.h"
#include "services/NewestFirst.h"
#include "services/BadgeService.h"
#include "services/GroupManager.h"
#include "services/Profile.h"
#include "ui/screens/BlockAction.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/EditProfileScreen.h"
#include "ui/screens/HighlightScreen.h"
#include "ui/screens/PeopleListScreen.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/PostMenu.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/SettingsScreen.h"
#include "ui/screens/SocietyScreen.h"
#include "ui/screens/StoryScreen.h"
#include "ui/screens/StudyGroupsScreen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/ImageGrid.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/StoryRow.h"

// Screen 06, a profile page (R1): avatar, name, badge, bio, the counts (a Profile:
// the account together with its posts) and the photo grid of its posts.
// One class for two uses: the Profile tab (accountId 0 = whoever is signed in:
// gear, Edit profile, follow requests) and anyone's page opened from a post, a
// comment or a people list (Follow, Message, Mute, Restrict, Block). What may be seen is
// asked of the account (canViewContent: private accounts A5, blocks R4); the
// follower counts open the people lists (R3). It also shows the streak and the
// badges earned (X8), Study groups on your own page (X6), and a Society page
// button on a society's profile (X5).
// Your own page has tabs above the grid: Posts (pinned ones first, P9), Saved (P8:
// "All saved" and your named collections), Drafts (C5) and Archived (P9). Everyone
// else's page shows only Posts. Every tab is the same grid fed by a different Feed scope.
// Step 21: the highlight circles (R5) above the grid, for anyone who may see the account's
// content (the same rule, canViewContent); a click plays the highlight in the story viewer.
// Your own page always shows the row, with a "New" circle that makes a highlight.
class ProfileScreen : public Screen {
public:
    enum Tab { TAB_POSTS, TAB_SAVED, TAB_DRAFTS, TAB_ARCHIVED, TAB_TOTAL };

private:
    int accountId;            // 0 = the signed-in person (the tab)
    IconButton gearButton;
    Avatar avatar;
    Button followersButton;
    Button followingButton;
    Button editButton;
    Button requestsButton;
    Button followButton;
    Button messageButton;
    Button muteButton;
    Button restrictButton;
    Button blockButton;
    Button groupsButton;
    Button societyButton;
    Button badgeChips[BadgeService::BADGE_COUNT];
    bool badgeEarned[BadgeService::BADGE_COUNT];
    std::string streakText;
    StoryRow highlightRow;          // R5
    bool showsHighlights;
    bool showsBadges;
    float badgeY;
    NewestFirst newest;
    Feed feed;
    ImageGrid grid;
    Button tabButtons[TAB_TOTAL];   // your own page only
    int tab;
    Button collectionChips[GroupManager::MAX_COLLECTIONS + 1];   // P8: "All saved" + the named ones
    IdList chipIds;                 // the collection behind each chip (0 = All saved)
    int chosenCollection;           // 0 = All saved
    int builtTab;                   // what the feed was last built for
    int builtCollection;
    int builtGroupsVersion;
    // worked out in update(), read by draw()
    bool mine;
    bool canView;
    bool blockedByMe;
    int postCount;
    float bioY;
    float gridY;

    static const int AVATAR = 84;

    int shownId() const { return accountId != 0 ? accountId : context.session().currentUserId(); }
    const Account* shown() const { return context.users().findById(shownId()); }
    const Account* me() const { return context.users().findById(context.session().currentUserId()); }

    static int textY(Rectangle box) { return (int)(box.y + (box.height - Theme::FONT_SMALL) / 2.0f); }

    static std::string count(int value, const char* one, const char* many) {
        return std::to_string(value) + " " + (value == 1 ? one : many);
    }

    // The tabs of your own page, and on the Saved tab a chip for each collection (rows that wrap).
    float updateTabs(float x, float width, float y) {
        float each = (width - 8.0f * (TAB_TOTAL - 1)) / TAB_TOTAL;
        for (int i = 0; i < TAB_TOTAL; i++) {
            tabButtons[i].setStyle(i == tab ? BUTTON_PRIMARY : BUTTON_SECONDARY);
            tabButtons[i].setBounds(Rectangle{ x + i * (each + 8.0f), y, each, 34.0f });
            tabButtons[i].update();
            if (tabButtons[i].wasClicked()) tab = i;
        }
        y += 44.0f;
        if (tab != TAB_SAVED) return y;
        chipIds = context.groups().collectionsOf(context.session().currentUserId());
        IdList all;
        all.add(0);
        for (int i = 0; i < chipIds.size(); i++) all.add(chipIds[i]);
        chipIds = all;
        float chipX = x;
        for (int i = 0; i < chipIds.size() && i <= GroupManager::MAX_COLLECTIONS; i++) {
            const Collection* collection = context.groups().findCollection(chipIds[i]);
            std::string name = collection != nullptr ? collection->getName() : std::string("All saved");
            float chipWidth = (float)MeasureText(name.c_str(), Theme::FONT_NORMAL) + 24.0f;
            if (chipX + chipWidth > x + width) {   // next row
                chipX = x;
                y += 36.0f;
            }
            collectionChips[i].setLabel(name).setStyle(chipIds[i] == chosenCollection ? BUTTON_PRIMARY : BUTTON_SECONDARY);
            collectionChips[i].setBounds(Rectangle{ chipX, y, chipWidth, 30.0f });
            collectionChips[i].update();
            if (collectionChips[i].wasClicked()) chosenCollection = chipIds[i];
            chipX += chipWidth + 6.0f;
        }
        return y + 40.0f;
    }

    // Builds the grid's feed for the tab shown, when something it depends on changed.
    void rebuildFeed(const Account& account, int viewerId) {
        bool stale = feed.needsRebuild(context.posts(), context.users(), viewerId) || builtTab != tab
                  || builtCollection != chosenCollection || builtGroupsVersion != context.groups().getVersion();
        if (!stale) return;
        if (tab == TAB_SAVED)
            feed.rebuildFrom(context.groups().savedPosts(viewerId, chosenCollection), context.posts(), context.users(), viewerId);
        else if (tab == TAB_DRAFTS)
            feed.rebuild(context.posts(), context.users(), viewerId, FEED_DRAFTS);
        else if (tab == TAB_ARCHIVED)
            feed.rebuild(context.posts(), context.users(), viewerId, FEED_ARCHIVE);
        else
            feed.rebuild(context.posts(), context.users(), viewerId, FEED_AUTHOR, account.getId());
        builtTab = tab;
        builtCollection = chosenCollection;
        builtGroupsVersion = context.groups().getVersion();
    }

    void placeRow(Button** row, const float* widths, int total, float x, float y) {
        for (int i = 0; i < total; i++) {
            row[i]->setBounds(Rectangle{ x, y, widths[i], 36.0f });
            x += widths[i] + 8.0f;
        }
    }

    // Follow / Following / Requested / Follow back, and what a click on it does.
    void updateFollowButton(const Account& account, const Account& viewer) {
        bool following = viewer.isFollowing(account.getId());
        bool requested = context.users().hasPendingRequest(viewer.getId(), account.getId());
        if (following) followButton.setLabel("Following").setStyle(BUTTON_SECONDARY);
        else if (requested) followButton.setLabel("Requested").setStyle(BUTTON_SECONDARY);
        else followButton.setLabel(account.isFollowing(viewer.getId()) ? "Follow back" : "Follow").setStyle(BUTTON_PRIMARY);
        followButton.setTooltip(following ? "Unfollow" : requested ? "Take the request back" : "");
        followButton.update();
        if (!followButton.wasClicked()) return;
        try {
            if (following || requested) {
                context.users().unfollow(viewer.getId(), account.getId());
                context.screens().showToast(following ? "Unfollowed @" + account.getUsername() : "Request taken back");
            } else if (context.users().follow(viewer.getId(), account.getId()) == UserManager::FOLLOW_REQUESTED) {
                context.screens().showToast("Request sent to @" + account.getUsername());
            } else {
                context.screens().showToast("Following @" + account.getUsername());
            }
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    // Message: the chat with this person (made if new), then the chat screen (M1, M2).
    void openChat(const Account& account, const Account& viewer) {
        try {
            int chat = context.chats().openChat(viewer.getId(), account.getId());
            context.screens().push(new ChatScreen(context, chat));
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    // Mute, Restrict and Block for someone else's page (R4).
    void updateSafetyButtons(const Account& account, const Account& viewer) {
        int target = account.getId();
        bool muting = viewer.isMuting(target);
        bool restricting = viewer.isRestricting(target);
        muteButton.setLabel(muting ? "Unmute" : "Mute").setTooltip("Hide their posts from your feeds");
        restrictButton.setLabel(restricting ? "Unrestrict" : "Restrict")
            .setTooltip("Their comments on your posts are seen only by the two of you");
        blockButton.setLabel(blockedByMe ? "Unblock" : "Block").setTooltip("You vanish from each other everywhere");
        if (!blockedByMe) {
            muteButton.update();
            restrictButton.update();
        }
        blockButton.update();
        try {
            if (!blockedByMe && muteButton.wasClicked()) {
                context.users().setMuted(viewer.getId(), target, !muting);
                context.screens().showToast(muting ? "Unmuted" : "Muted: their posts are hidden from your feeds");
            }
            if (!blockedByMe && restrictButton.wasClicked()) {
                context.users().setRestricted(viewer.getId(), target, !restricting);
                context.screens().showToast(restricting ? "Unrestricted" : "Restricted");
            }
            if (blockButton.wasClicked()) {
                if (blockedByMe) {
                    context.users().unblock(viewer.getId(), target);
                    context.screens().showToast("Unblocked @" + account.getUsername());
                } else {
                    context.screens().ask("Block @" + account.getUsername() + "?",
                                          "You will stop following each other and vanish from each other's feeds, "
                                          "profiles and comments.", "Block", new BlockAction(context, target));
                }
            }
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

public:
    explicit ProfileScreen(AppContext& appContext, int account = 0)
        : Screen(appContext), accountId(account), gearButton(ICON_GEAR), followersButton("", BUTTON_TEXT),
          followingButton("", BUTTON_TEXT), editButton("Edit profile", BUTTON_SECONDARY),
          requestsButton("Requests", BUTTON_SECONDARY), followButton("Follow"),
          messageButton("Message", BUTTON_SECONDARY), muteButton("Mute", BUTTON_SECONDARY),
          restrictButton("Restrict", BUTTON_SECONDARY), blockButton("Block", BUTTON_DANGER),
          tab(TAB_POSTS), chosenCollection(0), builtTab(-1), builtCollection(-1), builtGroupsVersion(-1), mine(false),
          canView(false), blockedByMe(false), postCount(0), bioY(0.0f), gridY(0.0f) {
        const char* tabNames[TAB_TOTAL] = { "Posts", "Saved", "Drafts", "Archived" };
        const char* tabTips[TAB_TOTAL] = { "Your posts; pinned ones first", "Posts you saved (only you see them)",
                                           "Unfinished posts; open one to publish it", "Posts hidden from your profile" };
        for (int i = 0; i < TAB_TOTAL; i++) tabButtons[i].setLabel(tabNames[i]).setTooltip(tabTips[i]);
        groupsButton.setLabel("Study groups").setStyle(BUTTON_SECONDARY);
        groupsButton.setTooltip("Your private study groups");
        societyButton.setStyle(BUTTON_SECONDARY);
        societyButton.setTooltip("Members, Join and Leave");
        for (int i = 0; i < BadgeService::BADGE_COUNT; i++) {
            badgeChips[i].setStyle(BUTTON_SECONDARY);
            badgeEarned[i] = false;
        }
        showsBadges = false;
        showsHighlights = false;
        badgeY = 0.0f;
        gearButton.setTooltip("Settings");
        followersButton.setTooltip("See the followers");
        followingButton.setTooltip("See who this account follows");
        editButton.setTooltip("Change name, bio, picture and privacy");
        requestsButton.setTooltip("Answer follow requests");
        messageButton.setTooltip("Open your chat (M1)");
        feed.setOrder(newest);
    }

    std::string title() const override {
        if (accountId == 0) return "Profile";
        const Account* account = shown();
        return account != nullptr ? "@" + account->getUsername() : std::string("Profile");
    }

    bool hasBack() const override { return accountId != 0; }

    void update(Rectangle area) override {
        const Account* account = shown();
        const Account* viewer = me();
        if (account == nullptr || viewer == nullptr) {
            if (accountId != 0) context.screens().pop();   // the account was deleted
            return;
        }
        mine = account->getId() == viewer->getId();
        blockedByMe = viewer->isBlocking(account->getId());
        canView = account->canViewContent(viewer);
        {
            Profile profile(*account, context.posts());
            postCount = profile.postCount();
            followersButton.setLabel(count(profile.followerCount(), "follower", "followers"));
            followingButton.setLabel(count(profile.followingCount(), "following", "following"));
        }

        float x = area.x + 20.0f;
        float width = area.width - 40.0f;
        avatar.setBounds(Rectangle{ x, area.y + 16.0f, (float)AVATAR, (float)AVATAR });
        avatar.setName(account->getUsername())
              .setPicture(account->getAvatar().empty() ? nullptr : context.images().find(account->getAvatar()));
        gearButton.setBounds(Rectangle{ area.x + area.width - 52.0f, area.y + 8.0f, 44.0f, 44.0f });
        float statsX = x + AVATAR + 16.0f;
        followersButton.setBounds(Rectangle{ statsX + 74.0f, area.y + 72.0f, 104.0f, 28.0f });
        followingButton.setBounds(Rectangle{ statsX + 184.0f, area.y + 72.0f, 100.0f, 28.0f });
        followersButton.setEnabled(canView);
        followingButton.setEnabled(canView);

        bioY = area.y + 16.0f + AVATAR + 12.0f;
        float y = bioY;
        if (!account->getBio().empty())
            y += (float)Label::measureWrapped(account->getBio(), (int)width, Theme::FONT_SMALL) + 12.0f;

        // the streak and the badges earned (X8): each badge decides for itself
        showsBadges = false;
        badgeY = y;
        if (canView) {
            BadgeStats stats = context.badges().statsFor(account->getId(), Time::now());
            streakText = stats.getStreak() > 0 ? std::to_string(stats.getStreak()) + "-day streak" : std::string("");
            showsBadges = !streakText.empty();
            float chipX = x + (streakText.empty() ? 0.0f : (float)MeasureText(streakText.c_str(), Theme::FONT_SMALL) + 14.0f);
            for (int i = 0; i < context.badges().badgeCount(); i++) {
                const Badge& badge = context.badges().badgeAt(i);
                badgeEarned[i] = badge.isEarned(stats);
                if (!badgeEarned[i]) continue;
                float chipWidth = (float)MeasureText(badge.name().c_str(), Theme::FONT_NORMAL) + 20.0f;
                badgeChips[i].setLabel(badge.name()).setTooltip(badge.description());
                badgeChips[i].setBounds(Rectangle{ chipX, y, chipWidth, 28.0f });
                badgeChips[i].update();
                chipX += chipWidth + 6.0f;
                showsBadges = true;
            }
            if (showsBadges) y += 38.0f;
        }

        if (mine) {
            int waiting = context.users().pendingRequestsTo(account->getId()).size();
            bool requests = account->isPrivate() || waiting > 0;
            requestsButton.setLabel(waiting > 0 ? "Requests (" + std::to_string(waiting) + ")" : std::string("Requests"));
            Button* row[3] = { &editButton, &groupsButton, &requestsButton };
            int shownButtons = requests ? 3 : 2;
            float each = (width - 8.0f * (shownButtons - 1)) / shownButtons;
            float widths[3] = { each, each, each };
            placeRow(row, widths, shownButtons, x, y);
            editButton.update();
            groupsButton.update();
            if (requests) requestsButton.update();
            if (accountId == 0) gearButton.update();
            y += 48.0f;
        } else if (!account->isBlockedWith(*viewer) || blockedByMe) {
            if (blockedByMe) {
                blockButton.setBounds(Rectangle{ x, y, width, 36.0f });
            } else {
                Button* top[2] = { &followButton, &messageButton };
                float halves[2] = { (width - 8.0f) / 2.0f, (width - 8.0f) / 2.0f };
                placeRow(top, halves, 2, x, y);
                y += 44.0f;
                Button* row[3] = { &muteButton, &restrictButton, &blockButton };
                float thirds[3] = { (width - 16.0f) / 3.0f, (width - 16.0f) / 3.0f, (width - 16.0f) / 3.0f };
                placeRow(row, thirds, 3, x, y);
                updateFollowButton(*account, *viewer);
                messageButton.update();
                if (messageButton.wasClicked()) openChat(*account, *viewer);
            }
            updateSafetyButtons(*account, *viewer);
            y += 48.0f;
        }
        if (account->hasMembers() && (mine || !account->isBlockedWith(*viewer))) {   // X5: the society page
            int members = context.groups().memberCount(account->getId());
            societyButton.setLabel("Society page  -  " + std::to_string(members) + (members == 1 ? " member" : " members"));
            societyButton.setBounds(Rectangle{ x, y, width, 36.0f });
            societyButton.update();
            y += 48.0f;
        }
        followersButton.update();
        followingButton.update();

        // R5: the highlight circles, for whoever may see this account's content; "New" on your own page
        showsHighlights = canView && (mine || context.stories().highlightsOf(account->getId()).size() > 0);
        if (showsHighlights) {
            highlightRow.setBounds(Rectangle{ area.x, y - 4.0f, area.width, 92.0f });
            highlightRow.showHighlights(context.stories(), context.users(), account->getId(), mine).update();
            y += 92.0f;
        }

        if (mine) y = updateTabs(x, width, y);
        else tab = TAB_POSTS;
        gridY = y;
        if (canView) {
            rebuildFeed(*account, viewer->getId());
            grid.show(feed, context.users(), viewer->getId(), &context.images());
            grid.setBounds(Rectangle{ area.x, gridY, area.width, area.y + area.height - gridY });
            grid.update();
            if (grid.rightClickedId() != 0) PostMenu::open(context, grid.rightClickedId(), GetMousePosition());   // I6
            if (grid.clickedPostId() != 0) context.screens().push(new PostDetailScreen(context, grid.clickedPostId()));
        }

        // the screens below go on top of this one, so they are opened last
        if (mine && accountId == 0 && gearButton.wasClicked()) context.screens().push(new SettingsScreen(context));
        if (mine && editButton.wasClicked()) context.screens().push(new EditProfileScreen(context));
        if (mine && groupsButton.wasClicked()) context.screens().push(new StudyGroupsScreen(context));
        if (account->hasMembers() && societyButton.wasClicked())
            context.screens().push(new SocietyScreen(context, account->getId()));
        if (mine && requestsButton.wasClicked())
            context.screens().push(new PeopleListScreen(context, account->getId(), PeopleListScreen::PEOPLE_REQUESTS));
        if (canView && followersButton.wasClicked())
            context.screens().push(new PeopleListScreen(context, account->getId(), PeopleListScreen::PEOPLE_FOLLOWERS));
        if (canView && followingButton.wasClicked())
            context.screens().push(new PeopleListScreen(context, account->getId(), PeopleListScreen::PEOPLE_FOLLOWING));
        if (showsHighlights && mine && highlightRow.wasNewClicked()) context.screens().push(new HighlightScreen(context));
        if (showsHighlights && highlightRow.clickedId() != 0) {
            const Highlight* highlight = context.stories().findHighlight(highlightRow.clickedId());
            IdList shownStories = context.stories().highlightStories(highlightRow.clickedId(), viewer->getId(), Time::now());
            if (highlight != nullptr && !shownStories.isEmpty())
                context.screens().push(new StoryScreen(context, shownStories, highlight->getName()));
        }
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        const Account* account = shown();
        const Account* viewer = me();
        if (account == nullptr || viewer == nullptr) {
            Label::drawWrapped("Not signed in.", (int)area.x + 24, (int)area.y + 40, (int)area.width - 100,
                               Theme::FONT_NORMAL, theme.getMutedText());
            return;
        }
        int x = (int)area.x + 20;
        int width = (int)area.width - 40;
        if (!mine && account->isBlockedWith(*viewer) && !blockedByMe) {   // they blocked the viewer: nothing to show
            Label::drawWrapped("This profile is not available.", x, (int)area.y + 40, width, Theme::FONT_NORMAL,
                               theme.getMutedText());
            return;
        }
        avatar.draw();
        if (mine && accountId == 0) gearButton.draw();
        int textX = x + AVATAR + 16;
        DrawText(account->getDisplayName().c_str(), textX, (int)area.y + 24, Theme::FONT_NORMAL, theme.getText());
        std::string handle = "@" + account->getUsername() + "  -  " + account->badgeLabel() + (account->isPrivate() ? "  -  Private" : "");
        DrawText(handle.c_str(), textX, (int)area.y + 50, Theme::FONT_SMALL - 2, theme.getMutedText());
        std::string posts = count(postCount, "post", "posts");
        DrawText(posts.c_str(), textX, (int)area.y + 78, Theme::FONT_SMALL, theme.getText());
        if (canView) {
            followersButton.draw();
            followingButton.draw();
        } else {   // the lists are not for this viewer: the counts are plain text
            Rectangle followers = followersButton.getBounds();
            Rectangle following = followingButton.getBounds();
            DrawText(followersButton.getLabel().c_str(), (int)followers.x + 6, textY(followers), Theme::FONT_SMALL, theme.getText());
            DrawText(followingButton.getLabel().c_str(), (int)following.x + 6, textY(following), Theme::FONT_SMALL, theme.getText());
        }
        if (!account->getBio().empty())
            Label::drawWrapped(account->getBio(), x, (int)bioY, width, Theme::FONT_SMALL, theme.getText());

        if (showsBadges) {
            if (!streakText.empty())
                DrawText(streakText.c_str(), x, (int)badgeY + 7, Theme::FONT_SMALL, theme.getAccent());
            for (int i = 0; i < BadgeService::BADGE_COUNT; i++)
                if (badgeEarned[i]) badgeChips[i].draw();
        }
        if (account->hasMembers() && (mine || !account->isBlockedWith(*viewer))) societyButton.draw();
        if (showsHighlights) highlightRow.draw();

        if (mine) {
            for (int i = 0; i < TAB_TOTAL; i++) tabButtons[i].draw();
            if (tab == TAB_SAVED)
                for (int i = 0; i < chipIds.size() && i <= GroupManager::MAX_COLLECTIONS; i++) collectionChips[i].draw();
            editButton.draw();
            groupsButton.draw();
            if (account->isPrivate() || context.users().pendingRequestsTo(account->getId()).size() > 0) requestsButton.draw();
        } else if (blockedByMe) {
            blockButton.draw();
        } else {
            followButton.draw();
            messageButton.draw();
            muteButton.draw();
            restrictButton.draw();
            blockButton.draw();
        }

        if (blockedByMe) {
            Label::drawWrapped("You blocked @" + account->getUsername() + ". Unblock to see each other again.", x,
                               (int)gridY + 16, width, Theme::FONT_SMALL, theme.getMutedText());
        } else if (!canView) {
            Label::drawWrapped("This account is private. Follow it to see its posts.", x, (int)gridY + 16, width,
                               Theme::FONT_SMALL, theme.getMutedText());
        } else if (feed.size() == 0) {
            const char* empty[TAB_TOTAL] = { "You have not posted yet. Press + to share something.",
                                             "Nothing saved here yet. Press the bookmark under a post to save it.",
                                             "No drafts. Press Save draft on the New post screen to keep one.",
                                             "No archived posts. Archive a post from its page to hide it from your profile." };
            Label::drawWrapped(mine ? empty[tab] : "No posts yet.", x, (int)gridY + 16, width, Theme::FONT_SMALL,
                               theme.getMutedText());
        } else {
            grid.draw();
        }
    }
};

#endif
