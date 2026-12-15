#ifndef SEARCHENGINE_H
#define SEARCHENGINE_H

#include <string>
#include "core/IdList.h"
#include "core/PostLookup.h"
#include "core/SearchText.h"
#include "core/Time.h"
#include "models/Account.h"
#include "models/Post.h"
#include "services/Feed.h"
#include "services/PostManager.h"
#include "services/SearchHistory.h"
#include "services/UserManager.h"

// All the search rules of the program (Q1, Q2) in one class: screens only ask and
// show the answers, so no screen has its own matching. Matching is always the
// SearchText comparison "typed <= name / caption / tag".
// Who may be seen is never decided here: people blocked either way are left out
// (R4: Account::isBlockedWith) and posts must pass Feed::canSee (private accounts,
// blocks), the same rule as the feeds. Owned by Application; reads the managers only.
// It also keeps each person's recent searches (Q3, one SearchHistory each, owned here,
// while the program runs) and works out suggested people (Q4), so no screen holds
// either rule. It is also the PostLookup a shared post in a chat asks (I4): the
// same visibility rule decides whether the post can be shown.
class SearchEngine : public PostLookup {
private:
    const UserManager& users;   // not owned
    const PostManager& posts;   // not owned
    SearchHistory** histories;  // owned: one per person who has searched
    int historyCount;
    int historyCapacity;

    SearchHistory* historyOf(int accountId) const {
        for (int i = 0; i < historyCount; i++)
            if (histories[i]->getOwnerId() == accountId) return histories[i];
        return nullptr;
    }

    bool canSee(const Post& post, const Account* viewer, const Time& now) const {
        return Feed::canSee(post, users.findById(post.getAuthorId()), viewer, now);
    }

public:
    static const int MAX_TAGS = 8;   // tag chips shown at most

    static const int MAX_SUGGESTIONS = 10;

    SearchEngine(const UserManager& userManager, const PostManager& postManager)
        : users(userManager), posts(postManager), histories(new SearchHistory*[4]), historyCount(0), historyCapacity(4) {}

    SearchEngine(const SearchEngine&) = delete;
    SearchEngine& operator=(const SearchEngine&) = delete;

    ~SearchEngine() {
        for (int i = 0; i < historyCount; i++) delete histories[i];
        delete[] histories;
    }

    // ----- PostLookup (I4): what a shared post may show this viewer -----
    bool lookUpPost(int postId, int viewerId, int& authorId, std::string& caption, std::string& image) const override {
        const Post* post = posts.findById(postId);
        if (post == nullptr || !canSee(*post, users.findById(viewerId), Time::now())) return false;
        authorId = post->getAuthorId();
        caption = post->getCaption();
        image = post->imageCount() > 0 ? post->imageAt(0) : std::string("");
        return true;
    }

    // ----- recent searches (Q3) -----

    // Remembers what this person searched for (when they press Enter or open a result).
    void remember(int accountId, const std::string& typed) {
        if (accountId < 1 || SearchText(typed).isEmpty()) return;
        SearchHistory* history = historyOf(accountId);
        if (history == nullptr) {
            if (historyCount == historyCapacity) {
                historyCapacity *= 2;
                SearchHistory** bigger = new SearchHistory*[historyCapacity];
                for (int i = 0; i < historyCount; i++) bigger[i] = histories[i];
                delete[] histories;
                histories = bigger;
            }
            history = new SearchHistory(accountId);
            histories[historyCount] = history;
            historyCount++;
        }
        history->remember(typed);
    }

    int recentCount(int accountId) const {
        const SearchHistory* history = historyOf(accountId);
        return history == nullptr ? 0 : history->size();
    }

    // The index-th recent search, newest first.
    const std::string& recentAt(int accountId, int index) const {
        const SearchHistory* history = historyOf(accountId);
        if (history == nullptr) throw ValidationException("No recent searches");
        return history->at(index);
    }

    // Q3: clears one item.
    bool forgetRecent(int accountId, int index) {
        SearchHistory* history = historyOf(accountId);
        return history != nullptr && history->forget(index);
    }

    // A6: a deleted account's history goes.
    void removeAllOf(int accountId) {
        for (int i = 0; i < historyCount; i++) {
            if (histories[i]->getOwnerId() != accountId) continue;
            delete histories[i];
            for (int j = i; j < historyCount - 1; j++) histories[j] = histories[j + 1];
            historyCount--;
            return;
        }
    }

    // D4: a restored backup may have other accounts behind the same Ids: every history goes.
    void forgetAll() {
        for (int i = 0; i < historyCount; i++) delete histories[i];
        historyCount = 0;
    }

    // ----- suggested people (Q4) -----

    // People followed by the people this person follows: not the person, not someone they
    // already follow or asked to follow, nobody blocked either way, and only accounts that
    // can log in (not the bot). In the order they were found, each once, at most MAX_SUGGESTIONS.
    IdList suggestPeople(int viewerId) const {
        IdList found;
        const Account* viewer = users.findById(viewerId);
        if (viewer == nullptr) return found;
        const IdList& following = viewer->getFollowing();
        for (int i = 0; i < following.size() && found.size() < MAX_SUGGESTIONS; i++) {
            const Account* friendAccount = users.findById(following[i]);
            if (friendAccount == nullptr || friendAccount->isBlockedWith(*viewer)) continue;
            const IdList& theirs = friendAccount->getFollowing();
            for (int k = 0; k < theirs.size() && found.size() < MAX_SUGGESTIONS; k++) {
                const Account* person = users.findById(theirs[k]);
                if (person == nullptr || person->getId() == viewerId || !person->canLogIn()) continue;
                if (viewer->isFollowing(person->getId()) || person->isBlockedWith(*viewer)) continue;
                if (users.hasPendingRequest(viewerId, person->getId())) continue;
                found.add(person->getId());   // IdList keeps each Id once
            }
        }
        return found;
    }

    // Q1, R3: the typed text is part of the username or the display name (any case).
    // Empty text matches everyone (a people list with an empty search box shows all).
    bool matches(const SearchText& query, const Account& person) const {
        return query <= SearchText(person.getUsername()) || query <= SearchText(person.getDisplayName());
    }

    // Q1: the accounts that match, as the person types. Empty text finds nobody.
    // Private accounts are found (a follow request needs them); blocked either way are not.
    IdList findPeople(const SearchText& query, int viewerId) const {
        IdList found;
        if (query.isEmpty()) return found;
        const Account* viewer = users.findById(viewerId);
        for (int i = 0; i < users.size(); i++) {
            const Account& person = users.at(i);
            if (viewer != nullptr && person.isBlockedWith(*viewer)) continue;
            if (matches(query, person)) found.add(person.getId());
        }
        return found;
    }

    // Q2: the posts whose caption holds the typed text and that this viewer may see.
    IdList findPosts(const SearchText& query, int viewerId) const {
        IdList found;
        if (query.isEmpty()) return found;
        const Account* viewer = users.findById(viewerId);
        Time now = Time::now();
        for (int i = 0; i < posts.size(); i++) {
            const Post& post = posts.at(i);
            if (query <= SearchText(post.getCaption()) && canSee(post, viewer, now)) found.add(post.getId());
        }
        return found;
    }

    // Q2: the tag page. The tag index (tags.txt) answers which posts use the tag;
    // only those this viewer may see are kept. tag: lower case, without '#'.
    IdList postsWithTag(const std::string& tag, int viewerId) const {
        IdList found;
        const IdList* tagged = posts.postsWithTag(tag);
        if (tagged == nullptr) return found;
        const Account* viewer = users.findById(viewerId);
        Time now = Time::now();
        for (int i = 0; i < tagged->size(); i++) {
            const Post* post = posts.findById((*tagged)[i]);
            if (post != nullptr && canSee(*post, viewer, now)) found.add(post->getId());
        }
        return found;
    }

    // Q2: tags that hold the typed text (every tag when it is empty) and have at
    // least one post this viewer may see, in tag-index order, at most MAX_TAGS.
    // Fills found[] and returns how many.
    int findTags(const SearchText& query, int viewerId, std::string found[MAX_TAGS]) const {
        int total = 0;
        const TagIndex& index = posts.getTagIndex();
        for (int i = 0; i < index.size() && total < MAX_TAGS; i++) {
            if (query <= SearchText(index.tagAt(i)) && postsWithTag(index.tagAt(i), viewerId).size() > 0) {
                found[total] = index.tagAt(i);
                total++;
            }
        }
        return total;
    }
};

#endif
