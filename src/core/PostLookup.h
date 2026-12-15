#ifndef POSTLOOKUP_H
#define POSTLOOKUP_H

#include <string>

// What a shared post in a chat (I4) may ask about the post it points to, without a
// model including a manager: is it still there and may this viewer see it, and if so
// who wrote it, its caption and its first picture. SearchEngine answers with the same
// visibility rule as the feeds (Feed::canSee). Like NameSource, it is handed to the
// model inside the DrawContext.
class PostLookup {
public:
    virtual ~PostLookup() {}
    // False when the post is gone or this viewer may not see it; otherwise fills the three answers.
    virtual bool lookUpPost(int postId, int viewerId, int& authorId, std::string& caption, std::string& image) const = 0;
};

#endif
