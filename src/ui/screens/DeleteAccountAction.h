#ifndef DELETEACCOUNTACTION_H
#define DELETEACCOUNTACTION_H

#include <string>
#include "raylib.h"
#include "core/Action.h"
#include "core/AppException.h"
#include "core/ValidationException.h"
#include "ui/screens/AppContext.h"
#include "ui/screens/ScreenManager.h"

// Runs when the user confirms "Delete account?" (A6). What the account owns goes
// with it: PostManager deletes its posts (each post deletes its own comments) and
// makes every other post forget it (likes, comments, poll votes); UserManager takes
// it out of everyone's follow / block lists and requests, then deletes it; ChatManager
// deletes every chat it was in, with the messages; GroupManager takes it out of every
// society and study group (a group it owned passes to someone else) and deletes its saved collections
// (P8; its own posts leave everyone's collections when they are deleted); SearchEngine forgets its
// recent searches (Q3); StoryManager deletes its stories and highlights and takes it out of every
// story's viewers (S1-S4, R5). Picture files nobody uses any more
// (post pictures and videos, chat photos, story pictures, the avatar) are deleted. Then another open account takes over,
// or the login screen shows.
class DeleteAccountAction : public Action {
private:
    AppContext& context;

    void deletePictureFile(const std::string& fileName) {
        if (fileName.empty() || context.posts().usesPicture(fileName) || context.chats().usesPicture(fileName)
            || context.stories().usesPicture(fileName))
            return;
        try {
            context.images().deletePostPicture(fileName);
        } catch (const AppException& e) {
            TraceLog(LOG_WARNING, "FASTagram: %s", e.what());   // a leftover file does no harm
        }
    }

public:
    explicit DeleteAccountAction(AppContext& appContext) : context(appContext) {}

    void execute() override {
        int me = context.session().currentUserId();
        const Account* account = context.users().findById(me);
        if (account == nullptr) return;
        if (!account->canBeDeleted()) {
            context.screens().showToast("The built-in @" + account->getUsername() + " account cannot be deleted");
            return;
        }
        // the picture files of its posts, of the photos in its chats, of its stories, and its avatar, noted before they go
        int pictureCount = 0;
        for (int i = 0; i < context.posts().size(); i++)
            if (context.posts().at(i).getAuthorId() == me) pictureCount += context.posts().at(i).imageCount();
        for (int i = 0; i < context.chats().size(); i++)
            if (context.chats().at(i).hasMember(me)) pictureCount += context.chats().at(i).messageCount();
        for (int i = 0; i < context.stories().size(); i++)
            if (context.stories().at(i).getOwnerId() == me) pictureCount++;
        std::string* pictures = new std::string[pictureCount > 0 ? pictureCount : 1];
        int next = 0;
        for (int i = 0; i < context.posts().size(); i++) {
            const Post& post = context.posts().at(i);
            if (post.getAuthorId() != me) continue;
            for (int k = 0; k < post.imageCount(); k++) pictures[next++] = post.imageAt(k);
        }
        for (int i = 0; i < context.chats().size(); i++) {
            const Chat& chat = context.chats().at(i);
            if (!chat.hasMember(me)) continue;
            for (int m = 0; m < chat.messageCount(); m++) pictures[next++] = chat.messageAt(m).imageName();   // "" = no picture
        }
        for (int i = 0; i < context.stories().size(); i++)
            if (context.stories().at(i).getOwnerId() == me) pictures[next++] = context.stories().at(i).getImageName();
        std::string* videos = new std::string[context.posts().size() + 1];   // B1: its posts' videos
        int videoCount = 0;
        for (int i = 0; i < context.posts().size(); i++)
            if (context.posts().at(i).getAuthorId() == me && !context.posts().at(i).videoName().empty())
                videos[videoCount++] = context.posts().at(i).videoName();
        std::string avatar = account->getAvatar();
        std::string name = account->getUsername();
        try {
            context.posts().removeAllOf(me);
            context.chats().removeAllOf(me);
            context.groups().removeAllOf(me);
            context.search().removeAllOf(me);   // its recent searches (Q3)
            context.stories().removeAllOf(me);  // its stories and highlights; it leaves other stories' viewers
            context.users().deleteAccount(me);   // `account` points to a deleted object after this line
        } catch (const ValidationException& e) {
            delete[] pictures;
            delete[] videos;
            context.screens().showToast(e.what());
            return;
        }
        for (int i = 0; i < pictureCount; i++) deletePictureFile(pictures[i]);
        delete[] pictures;
        for (int i = 0; i < videoCount; i++) context.videos().deleteVideo(videos[i]);
        delete[] videos;
        deletePictureFile(avatar);

        context.session().forget(me);
        if (context.session().isLoggedIn()) context.requestMainWindow();
        else context.requestLogin();
        context.screens().showToast("@" + name + " was deleted");
    }

    std::string label() const override { return "Delete account"; }
};

#endif
