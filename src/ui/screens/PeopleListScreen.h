#ifndef PEOPLELISTSCREEN_H
#define PEOPLELISTSCREEN_H

#include <string>
#include "core/IdList.h"
#include "core/SearchText.h"
#include "core/ValidationException.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/PeopleList.h"
#include "ui/widgets/TextBox.h"

// The followers or following list of an account, with a search box (R3), and the
// list of follow requests waiting for the signed-in account (R6). One class: the
// profile opens it with a different kind each time ("one class, two instances").
// People blocked either way with the viewer are left out (R4). A row opens that profile.
// The search box asks SearchEngine::matches, the same rule as Explore (Q1).
class PeopleListScreen : public Screen {
public:
    enum Kind { PEOPLE_FOLLOWERS, PEOPLE_FOLLOWING, PEOPLE_REQUESTS };

private:
    int accountId;
    Kind kind;
    TextBox searchBox;
    PeopleList list;

    static const int TOP = 76;

    // The Ids to show now: the right list, then the search text and the block rule.
    IdList shown(const Account& owner, const Account* viewer) const {
        IdList source;
        if (kind == PEOPLE_FOLLOWERS) source = owner.getFollowers();
        else if (kind == PEOPLE_FOLLOWING) source = owner.getFollowing();
        else source = context.users().pendingRequestsTo(owner.getId());
        IdList result;
        SearchText query(searchBox.getText());
        for (int i = 0; i < source.size(); i++) {
            const Account* person = context.users().findById(source[i]);
            if (person == nullptr || !context.search().matches(query, *person)) continue;
            if (viewer != nullptr && person->isBlockedWith(*viewer)) continue;
            result.add(person->getId());
        }
        return result;
    }

public:
    PeopleListScreen(AppContext& appContext, int account, Kind listKind)
        : Screen(appContext), accountId(account), kind(listKind), searchBox("Search", Account::MAX_USERNAME) {
        searchBox.setTooltip("Type part of a name");
    }

    std::string title() const override {
        if (kind == PEOPLE_REQUESTS) return "Follow requests";
        return kind == PEOPLE_FOLLOWERS ? "Followers" : "Following";
    }

    void update(Rectangle area) override {
        const Account* owner = context.users().findById(accountId);
        const Account* viewer = context.users().findById(context.session().currentUserId());
        // the account is gone, or its lists are no longer for this viewer (blocked, private)
        if (owner == nullptr || !owner->canViewContent(viewer) || (kind == PEOPLE_REQUESTS && viewer != owner)) {
            context.screens().pop();
            return;
        }
        searchBox.setBounds(Rectangle{ area.x + 16.0f, area.y + 16.0f, area.width - 32.0f, 44.0f });
        searchBox.update();
        list.setBounds(Rectangle{ area.x, area.y + TOP, area.width, area.height - TOP });
        list.show(shown(*owner, viewer), context.users(), &context.images(), kind == PEOPLE_REQUESTS).update();

        if (list.clickedId() != 0) context.requestProfile(list.clickedId());
        try {
            if (list.acceptedId() != 0) {
                context.users().acceptRequest(list.acceptedId(), accountId);
                context.screens().showToast("@" + context.users().nameOf(list.acceptedId()) + " now follows you");
            }
            if (list.declinedId() != 0) {
                context.users().declineRequest(list.declinedId(), accountId);
                context.screens().showToast("Request declined");
            }
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    void draw(Rectangle area) const override {
        searchBox.draw();
        if (list.size() == 0) {
            const char* empty = kind == PEOPLE_REQUESTS ? "No requests waiting."
                              : !searchBox.getText().empty() ? "Nobody matches that name."
                              : kind == PEOPLE_FOLLOWERS ? "No followers yet." : "Not following anyone yet.";
            Label::drawWrapped(empty, (int)area.x + 24, (int)area.y + TOP + 20, (int)area.width - 48, Theme::FONT_NORMAL,
                               Theme::get().getMutedText());
        }
        list.draw();
    }
};

#endif
