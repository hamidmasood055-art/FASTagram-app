#ifndef SOCIETYSCREEN_H
#define SOCIETYSCREEN_H

#include <string>
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/ValidationException.h"
#include "models/Post.h"
#include "services/Feed.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/PeopleList.h"

// Screen 12, a society page (X5): the society, "Society account - N members", a
// Join or Leave button, a button to its profile (its posts, Follow, Message), the
// society's next event (X3: its soonest event from today on that this viewer may see,
// drawn by the post itself as a compact card; a click opens it), and the list of
// members (Ids kept by GroupManager; people blocked either way with the viewer are
// left out, R4). Opened from Explore (a society found by search) and from the
// society's profile. (The drawing's Committee part belongs to no feature.)
class SocietyScreen : public Screen {
private:
    int societyId;
    Button joinButton;
    Button profileButton;
    PeopleList members;
    int memberCount;
    bool canJoin;   // the viewer is not the society itself
    int nextEventId;   // 0 = no event coming
    Rectangle eventCard;

    static const int HEADER = 96;
    static const int BUTTONS = 52;
    static const int EVENT = 118;   // the "Next event" heading and card

    const Account* society() const { return context.users().findById(societyId); }
    const Account* me() const { return context.users().findById(context.session().currentUserId()); }

    // The members this viewer may see listed.
    IdList shownMembers(const Account& viewer) const {
        IdList all = context.groups().membersOf(societyId);
        IdList result;
        for (int i = 0; i < all.size(); i++) {
            const Account* person = context.users().findById(all[i]);
            if (person != nullptr && !person->isBlockedWith(viewer)) result.add(person->getId());
        }
        return result;
    }

public:
    SocietyScreen(AppContext& appContext, int society)
        : Screen(appContext), societyId(society), joinButton("Join society"), profileButton("Posts and profile", BUTTON_SECONDARY),
          memberCount(0), canJoin(false), nextEventId(0), eventCard{ 0, 0, 0, 0 } {
        profileButton.setTooltip("The society's posts, Follow and Message");
    }

    std::string title() const override { return "Society"; }

    void update(Rectangle area) override {
        const Account* account = society();
        const Account* viewer = me();
        if (account == nullptr || viewer == nullptr || !account->hasMembers() || account->isBlockedWith(*viewer)) {
            context.screens().pop();   // deleted, not a society, or a block between the two
            return;
        }
        memberCount = context.groups().memberCount(societyId);
        canJoin = viewer->getId() != societyId;
        bool member = context.groups().isMember(societyId, viewer->getId());
        joinButton.setLabel(member ? "Leave society" : "Join society").setStyle(member ? BUTTON_SECONDARY : BUTTON_PRIMARY);

        float y = area.y + HEADER;
        float half = (area.width - 48.0f) / 2.0f;
        if (canJoin) {
            joinButton.setBounds(Rectangle{ area.x + 20.0f, y, half, 36.0f });
            profileButton.setBounds(Rectangle{ area.x + 28.0f + half, y, half, 36.0f });
            joinButton.update();
        } else {
            profileButton.setBounds(Rectangle{ area.x + 20.0f, y, area.width - 40.0f, 36.0f });
        }
        profileButton.update();
        y += BUTTONS;
        const Post* next = Feed::nextEventBy(societyId, context.posts(), context.users(), viewer->getId());
        nextEventId = next == nullptr ? 0 : next->getId();
        if (next != nullptr) {
            eventCard = Rectangle{ area.x + 20.0f, y + 22.0f, area.width - 40.0f, 86.0f };
            y += EVENT;
        }
        y += 28.0f;   // room for the "Members" heading
        members.setBounds(Rectangle{ area.x, y, area.width, area.y + area.height - y });
        members.show(shownMembers(*viewer), context.users(), &context.images(), false).update();

        try {
            if (canJoin && joinButton.wasClicked()) {
                if (member) context.groups().leave(societyId, viewer->getId());
                else context.groups().join(societyId, viewer->getId());
                context.screens().showToast(member ? "You left " + account->getDisplayName()
                                                   : "You joined " + account->getDisplayName());
            }
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
        if (profileButton.wasClicked()) context.requestProfile(societyId);
        if (nextEventId != 0 && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), eventCard))
            context.screens().push(new PostDetailScreen(context, nextEventId));
        if (members.clickedId() != 0) context.requestProfile(members.clickedId());
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        const Account* account = society();
        if (account == nullptr) return;
        const Texture2D* picture = account->getAvatar().empty() ? nullptr : context.images().find(account->getAvatar());
        DrawContext::drawAvatarCircle(account->getUsername(), picture, Vector2{ area.x + 56.0f, area.y + 48.0f }, 36.0f);
        DrawText(account->getDisplayName().c_str(), (int)area.x + 108, (int)area.y + 22, Theme::FONT_NORMAL, theme.getText());
        std::string line = "Society account  -  " + std::to_string(memberCount) + (memberCount == 1 ? " member" : " members");
        DrawText(line.c_str(), (int)area.x + 108, (int)area.y + 50, Theme::FONT_SMALL, theme.getMutedText());
        if (canJoin) joinButton.draw();
        profileButton.draw();
        float y = area.y + HEADER + BUTTONS;
        const Post* next = context.posts().findById(nextEventId);
        if (next != nullptr) {
            DrawText("NEXT EVENT", (int)area.x + 20, (int)y, Theme::FONT_SMALL - 2, theme.getMutedText());
            next->draw(DrawContext(eventCard, context.session().currentUserId(), Time::now(), context.users(), &context.images(),
                                   false, true));
            DrawRectangleRoundedLinesEx(eventCard, 0.1f, 8, 1.0f, theme.getBorder());
            y += EVENT;
        }
        DrawText("MEMBERS", (int)area.x + 20, (int)y, Theme::FONT_SMALL - 2, theme.getMutedText());
        if (members.size() == 0)
            Label::drawWrapped("No members yet.", (int)area.x + 20, (int)y + 34, (int)area.width - 40, Theme::FONT_SMALL,
                               theme.getMutedText());
        members.draw();
    }
};

#endif
