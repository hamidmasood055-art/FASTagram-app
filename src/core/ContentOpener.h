#ifndef CONTENTOPENER_H
#define CONTENTOPENER_H

// What a notification can ask to be opened when it is clicked (N1): a post,
// a profile, the list of follow requests, or the chat with someone (a story reply, S4). The notification screen implements
// it; models only see this interface, so they never include a ui header.
class ContentOpener {
public:
    virtual ~ContentOpener() {}
    virtual void openPost(int postId) = 0;
    virtual void openProfile(int accountId) = 0;
    virtual void openFollowRequests() = 0;
    virtual void openChatWith(int accountId) = 0;
};

#endif
