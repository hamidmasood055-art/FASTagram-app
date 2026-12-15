#ifndef PROFILE_H
#define PROFILE_H

#include <ostream>
#include <string>
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/Account.h"
#include "models/Post.h"
#include "services/PostManager.h"

// A profile (R1) = an account together with its posts. It is built from the
// objects that already exist (it holds a reference to the account and pointers
// to its posts; it owns neither), and every count is a const member function
// that only reads. operator<< writes it as a text summary (D5, export_<name>.txt).
// Build one, use it at once, and let it go: it must not outlive a change to the posts.
class Profile {
private:
    const Account& account;
    const Post** posts;   // the array is owned; the posts are not (PostManager owns them)
    int count;

    // The account's published posts outside study groups (group posts stay inside the group, X6)
    // that are not archived and have already appeared (a scheduled post or time capsule counts from its time, P10/X7).
    static bool counts(const Post& post, const Account& who) {
        return post.getAuthorId() == who.getId() && post.getState() == POST_PUBLISHED && post.getGroupId() == 0
            && !post.isArchived()                    // archived posts leave the profile (P9)
            && !(Time::now() < post.getVisibleFrom());   // a scheduled post counts once it appears (P10)
    }

public:
    // The account's published posts, oldest first (the order PostManager keeps them in).
    Profile(const Account& who, const PostManager& manager) : account(who), posts(nullptr), count(0) {
        int total = 0;
        for (int i = 0; i < manager.size(); i++)
            if (counts(manager.at(i), who)) total++;
        posts = new const Post*[total > 0 ? total : 1];
        for (int i = 0; i < manager.size(); i++) {
            const Post& post = manager.at(i);
            if (counts(post, who)) {
                posts[count] = &post;
                count++;
            }
        }
    }

    Profile(const Profile&) = delete;
    Profile& operator=(const Profile&) = delete;
    ~Profile() { delete[] posts; }

    const Account& getAccount() const { return account; }

    // ----- counts (const: they only read) -----
    int postCount() const { return count; }
    int followerCount() const { return account.followerCount(); }
    int followingCount() const { return account.followingCount(); }

    int likesReceived() const {
        int total = 0;
        for (int i = 0; i < count; i++) total += posts[i]->likeCount();
        return total;
    }

    int commentsReceived() const {
        int total = 0;
        for (int i = 0; i < count; i++) total += posts[i]->totalComments();
        return total;
    }

    const Post& operator[](int index) const {
        if (index < 0 || index >= count) throw ValidationException("profile post index out of range");
        return *posts[index];
    }
};

// D5: the summary people open in a text editor.
inline std::ostream& operator<<(std::ostream& out, const Profile& profile) {
    const Account& account = profile.getAccount();
    out << "FASTagram profile summary\n";
    out << "=========================\n";
    out << "Name:      " << account.getDisplayName() << " (@" << account.getUsername() << ")\n";
    out << "Account:   " << account.badgeLabel() << (account.isPrivate() ? ", private" : ", public") << "\n";
    if (!account.getRollNumber().isEmpty()) out << "Roll no.:  " << account.getRollNumber() << "\n";
    if (!account.getBio().empty()) out << "Bio:       " << account.getBio() << "\n";
    out << "Joined:    " << account.getCreated() << "\n";
    out << "Exported:  " << Time::now() << "\n\n";
    out << "Posts: " << profile.postCount() << "   Followers: " << profile.followerCount()
        << "   Following: " << profile.followingCount() << "\n";
    out << "Likes received: " << profile.likesReceived() << "   Comments received: " << profile.commentsReceived() << "\n\n";
    out << "Posts (oldest first)\n";
    if (profile.postCount() == 0) out << "  (none yet)\n";
    for (int i = 0; i < profile.postCount(); i++) {
        const Post& post = profile[i];
        std::string caption = post.getCaption();
        for (int k = 0; k < (int)caption.length(); k++)
            if (caption[k] == '\n') caption[k] = ' ';
        if ((int)caption.length() > 60) {
            int cut = 57;
            while (cut > 0 && ((unsigned char)caption[cut] & 0xC0) == 0x80) cut--;   // never inside one (Urdu, emoji) character
            caption = caption.substr(0, cut) + "...";
        }
        out << "  " << post.getCreated() << "  " << post.kindLabel() << "  \"" << caption << "\"  "
            << post.likeCount() << (post.likeCount() == 1 ? " like, " : " likes, ")
            << post.totalComments() << (post.totalComments() == 1 ? " comment" : " comments") << "\n";
    }
    return out;
}

#endif
