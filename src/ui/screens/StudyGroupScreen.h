#ifndef STUDYGROUPSCREEN_H
#define STUDYGROUPSCREEN_H

#include <string>
#include "core/IdList.h"
#include "core/ValidationException.h"
#include "models/GroupRole.h"
#include "models/StudyGroup.h"
#include "services/Feed.h"
#include "services/NewestFirst.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/PostMenu.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/FeedView.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/PeopleList.h"
#include "ui/widgets/TextBox.h"

// One study group (X6): its own feed (Feed scope FEED_GROUP) with a box to write
// into it, and its members. Every control is shown or hidden by asking the viewer's
// GroupRole (canPost, canAddMember, canRemoveMember, canPromote, canLeave), never by
// asking who the viewer is. The screen closes itself when the viewer is no longer a
// member (removed, left, or the group is gone).
class StudyGroupScreen : public Screen {
private:
    int groupId;
    bool showingMembers;
    Button postsTab;
    Button membersTab;
    TextBox postBox;
    Button postButton;
    NewestFirst newest;
    Feed feed;
    FeedView view;
    TextBox addBox;
    Button addButton;
    PeopleList members;
    Button leaveButton;

    static const int HEADER = 64;
    static const int TABS = 48;
    static const int ROW = 56;

    int me() const { return context.session().currentUserId(); }

    // Members, leaving out people blocked either way with the viewer (R4).
    IdList shownMembers(const StudyGroup& group) const {
        const Account* viewer = context.users().findById(me());
        IdList result;
        for (int i = 0; i < group.getMembers().size(); i++) {
            const Account* person = context.users().findById(group.getMembers()[i]);
            if (person != nullptr && (viewer == nullptr || !person->isBlockedWith(*viewer))) result.add(person->getId());
        }
        return result;
    }

    void updatePosts(Rectangle area, float y, const GroupRole& role) {
        if (role.canPost()) {
            postBox.setBounds(Rectangle{ area.x + 16.0f, y, area.width - 32.0f - 88.0f, 44.0f });
            postButton.setBounds(Rectangle{ area.x + area.width - 16.0f - 80.0f, y, 80.0f, 44.0f });
            postBox.update();
            postButton.update();
            y += ROW;
            if (postButton.wasClicked() || postBox.wasSubmitted()) {
                const Account* account = context.users().findById(me());
                try {
                    if (account != nullptr) context.groups().postText(groupId, *account, postBox.getText(), context.posts());
                    postBox.clear();
                } catch (const ValidationException& e) {
                    context.screens().showToast(e.what());
                }
            }
        }
        if (feed.needsRebuild(context.posts(), context.users(), me()))
            feed.rebuild(context.posts(), context.users(), me(), FEED_GROUP, groupId);
        view.show(feed, context.users(), me(), &context.images()).setHideLikeCounts(context.config().hidesLikeCounts());
        view.setBounds(Rectangle{ area.x, y, area.width, area.y + area.height - y });
        view.update();
        if (view.rightClickedId() != 0) PostMenu::open(context, view.rightClickedId(), GetMousePosition());   // I6
        try {
            if (view.heartClickedId() != 0) context.posts().toggleLike(view.heartClickedId(), me());
            if (view.doubleClickedId() != 0) context.posts().like(view.doubleClickedId(), me());
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
        if (view.clickedPostId() != 0) context.screens().push(new PostDetailScreen(context, view.clickedPostId()));
        if (view.authorClickedId() != 0) context.requestProfile(view.authorClickedId());
        if (view.clickedLink().isLink()) context.requestLink(view.clickedLink());
    }

    void updateMembers(Rectangle area, float y, const StudyGroup& group, const GroupRole& role) {
        if (role.canAddMember()) {
            addBox.setBounds(Rectangle{ area.x + 16.0f, y, area.width - 32.0f - 88.0f, 44.0f });
            addButton.setBounds(Rectangle{ area.x + area.width - 16.0f - 80.0f, y, 80.0f, 44.0f });
            addBox.update();
            addButton.update();
            y += ROW;
        }
        float bottom = area.y + area.height - (role.canLeave() ? ROW : 0);
        members.setAnswerLabels(role.canPromote() ? "Moderator" : "", role.canRemoveMember() ? "Remove" : "");
        members.setBounds(Rectangle{ area.x, y + 24.0f, area.width, bottom - y - 24.0f });
        members.show(shownMembers(group), context.users(), &context.images(), role.canPromote() || role.canRemoveMember()).update();
        if (role.canLeave()) {
            leaveButton.setBounds(Rectangle{ area.x + 16.0f, bottom + 6.0f, area.width - 32.0f, 40.0f });
            leaveButton.update();
        }
        try {
            if (role.canAddMember() && (addButton.wasClicked() || addBox.wasSubmitted())) {
                context.groups().addMemberByName(groupId, me(), addBox.getText());
                context.screens().showToast("Added @" + Account::normaliseUsername(addBox.getText()));
                addBox.clear();
            }
            if (members.acceptedId() != 0) {
                context.groups().promote(groupId, me(), members.acceptedId());
                context.screens().showToast("@" + context.users().nameOf(members.acceptedId()) + " is now a moderator");
            }
            if (members.declinedId() != 0) {
                context.groups().removeMember(groupId, me(), members.declinedId());
                context.screens().showToast("Removed @" + context.users().nameOf(members.declinedId()));
            }
            if (role.canLeave() && leaveButton.wasClicked()) {
                context.groups().removeMember(groupId, me(), me());   // the screen closes on the next frame
                context.screens().showToast("You left " + group.getName());
            }
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
        if (members.clickedId() != 0) context.requestProfile(members.clickedId());
    }

public:
    StudyGroupScreen(AppContext& appContext, int group)
        : Screen(appContext), groupId(group), showingMembers(false), postsTab("Posts"), membersTab("Members", BUTTON_SECONDARY),
          postBox("Write to the group...", 200), postButton("Post"), addBox("Username to add", 20), addButton("Add"),
          leaveButton("Leave group", BUTTON_DANGER) {
        feed.setOrder(newest);
        postButton.setTooltip("Only the group's members see it");
    }

    std::string title() const override {
        const StudyGroup* group = context.groups().findStudyGroup(groupId);
        return group != nullptr ? group->getName() : std::string("Study group");
    }

    void update(Rectangle area) override {
        const StudyGroup* group = context.groups().findStudyGroup(groupId);
        if (group == nullptr || !group->roleOf(me()).canSeeFeed()) {   // gone, or no longer a member
            context.screens().pop();
            return;
        }
        const GroupRole& role = group->roleOf(me());
        float half = (area.width - 40.0f) / 2.0f;
        postsTab.setBounds(Rectangle{ area.x + 16.0f, area.y + HEADER, half, 32.0f });
        membersTab.setBounds(Rectangle{ area.x + 24.0f + half, area.y + HEADER, half, 32.0f });
        postsTab.update();
        membersTab.update();
        if (postsTab.wasClicked()) showingMembers = false;
        if (membersTab.wasClicked()) showingMembers = true;
        postsTab.setStyle(showingMembers ? BUTTON_SECONDARY : BUTTON_PRIMARY);
        membersTab.setStyle(showingMembers ? BUTTON_PRIMARY : BUTTON_SECONDARY);

        float y = area.y + HEADER + TABS;
        if (showingMembers) updateMembers(area, y, *group, role);
        else updatePosts(area, y, role);
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        const StudyGroup* group = context.groups().findStudyGroup(groupId);
        if (group == nullptr) return;
        const GroupRole& role = group->roleOf(me());
        DrawText(group->getName().c_str(), (int)area.x + 20, (int)area.y + 12, Theme::FONT_NORMAL, theme.getText());
        std::string line = "Private group  -  " + std::to_string(group->memberCount())
                         + (group->memberCount() == 1 ? " member" : " members") + "  -  You: " + role.name();
        DrawText(line.c_str(), (int)area.x + 20, (int)area.y + 38, Theme::FONT_SMALL - 2, theme.getMutedText());
        postsTab.draw();
        membersTab.draw();
        float y = area.y + HEADER + TABS;
        if (!showingMembers) {
            if (role.canPost()) {
                postBox.draw();
                postButton.draw();
                y += ROW;
            }
            if (feed.size() == 0)
                Label::drawWrapped("No posts yet. Only the members of this group see what is written here.", (int)area.x + 24,
                                   (int)y + 16, (int)area.width - 48, Theme::FONT_SMALL, theme.getMutedText());
            view.draw();
            return;
        }
        if (role.canAddMember()) {
            addBox.draw();
            addButton.draw();
            y += ROW;
        }
        std::string owner = "Owner: @" + context.users().nameOf(group->getOwnerId());
        for (int i = 0; i < group->getModerators().size(); i++)
            owner += (i == 0 ? "   Moderators: @" : ", @") + context.users().nameOf(group->getModerators()[i]);
        DrawText(owner.c_str(), (int)area.x + 20, (int)y + 4, Theme::FONT_SMALL - 2, theme.getMutedText());
        members.draw();
        if (role.canLeave()) leaveButton.draw();
    }
};

#endif
