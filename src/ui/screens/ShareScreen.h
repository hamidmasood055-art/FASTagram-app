#ifndef SHARESCREEN_H
#define SHARESCREEN_H

#include <string>
#include "core/IdList.h"
#include "core/ValidationException.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/PeopleList.h"

// I4: send a post to someone inside a chat. Lists the people you follow and the people
// you already chat with; Send opens (or makes) the chat and shares the post there.
// ChatManager checks every rule (no block, both may see the post).
class ShareScreen : public Screen {
private:
    int postId;
    PeopleList people;
    IdList candidates;

    int me() const { return context.session().currentUserId(); }

    // The people you follow, then the people of your chats, each once.
    IdList findCandidates() const {
        IdList result;
        const Account* account = context.users().findById(me());
        if (account == nullptr) return result;
        const IdList& following = account->getFollowing();
        for (int i = 0; i < following.size(); i++) result.add(following[i]);
        IdList chats = context.chats().chatsFor(me());
        for (int i = 0; i < chats.size(); i++) result.add(context.chats().findChat(chats[i])->otherOf(me()));
        return result;
    }

    void sendTo(int personId) {
        const Post* post = context.posts().findById(postId);
        const Account* person = context.users().findById(personId);
        if (post == nullptr || person == nullptr) return;
        try {
            int chat = context.chats().openChat(me(), personId);
            context.chats().sharePost(chat, me(), *post, GetTime());
            context.screens().showToast("Sent to @" + person->getUsername());
            context.screens().pop();
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

public:
    ShareScreen(AppContext& appContext, int id) : Screen(appContext), postId(id) { people.setAnswerLabels("Send", ""); }

    std::string title() const override { return "Send to"; }

    void update(Rectangle area) override {
        if (context.posts().findById(postId) == nullptr) {   // deleted meanwhile
            context.screens().pop();
            return;
        }
        candidates = findCandidates();
        people.setBounds(Rectangle{ area.x, area.y + 8.0f, area.width, area.height - 8.0f });
        people.show(candidates, context.users(), &context.images(), true).update();
        if (people.acceptedId() != 0) sendTo(people.acceptedId());
        else if (people.clickedId() != 0) sendTo(people.clickedId());
    }

    void draw(Rectangle area) const override {
        if (candidates.size() == 0)
            Label::drawWrapped("Follow someone or start a chat first, then you can send them posts.", (int)area.x + 24,
                               (int)area.y + 24, (int)area.width - 48, Theme::FONT_NORMAL, Theme::get().getMutedText());
        people.draw();
    }
};

#endif
