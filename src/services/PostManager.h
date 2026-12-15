#ifndef POSTMANAGER_H
#define POSTMANAGER_H

#include <string>
#include "core/ClockListener.h"
#include "core/Event.h"
#include "core/EventBus.h"
#include "core/FileException.h"
#include "core/IdList.h"
#include "core/RecordSink.h"
#include "core/TagIndex.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/Account.h"
#include "models/Comment.h"
#include "models/Post.h"
#include "models/PostDraft.h"
#include "services/CommentFactory.h"
#include "services/FileManager.h"
#include "services/PostFactory.h"

// Owns every post (and, through them, every comment). Publishing (through
// PostFactory), editing and deleting with permission checks (P5), poll votes and
// claims, likes and comments (I1-I3), taking a post out for undo (I7), the #tag
// index (tags.txt), and saving posts.dat + comments.dat through FileManager.
// Every change people make (publish, delete, like, comment) is announced on the
// EventBus; the notification list (N1) and the activity log (N3) listen.
// It is also a ClockListener (P10, X7): a scheduled or time-capsule post is
// announced, and the feeds rebuild, on the first clock tick after its time.
// Drafts (C5) are posts in the draft state, published later by their author; the
// limit of three pinned posts per profile and archiving (P9) are enforced here.
class PostManager : public RecordSink, public ClockListener {
public:
    static const int MAX_PINNED = 3;   // P9

private:
    FileManager& files;
    EventBus& events;
    PostFactory factory;
    CommentFactory commentFactory;
    Post** posts;       // owned: every post is deleted by this manager
    int count;
    int capacity;
    bool changed;
    int version;        // goes up on every change, so feeds know when to rebuild (F1)
    TagIndex tags;
    bool loadingComments;         // which file accept() is receiving: posts.dat (false) or comments.dat (true)
    std::string commentProblem;   // while loading comments.dat: the first comment that fits nowhere
    Time revealedUpTo;            // hidden posts up to this time have appeared (the last tick that showed some)
    Time nextReveal;              // the next time a hidden post appears; Time(0) = none is waiting

    void touch() {
        changed = true;
        version++;
    }

    void grow() {
        int newCapacity = capacity * 2;
        Post** bigger = new Post*[newCapacity];
        for (int i = 0; i < count; i++) bigger[i] = posts[i];
        delete[] posts;
        posts = bigger;
        capacity = newCapacity;
    }

    void add(Post* post) {
        if (count == capacity) grow();
        posts[count] = post;
        count++;
        touch();
    }

    void deleteAll() {
        for (int i = 0; i < count; i++) delete posts[i];
        count = 0;
        version++;
    }

    int indexOf(int postId) const {
        for (int i = 0; i < count; i++)
            if (posts[i]->getId() == postId) return i;
        return -1;
    }

    Post& require(int postId) {
        int index = indexOf(postId);
        if (index < 0) throw ValidationException("That post no longer exists");
        return *posts[index];
    }

    static Comment& requireComment(Post& post, int commentId) {
        Comment* comment = post.findComment(commentId);
        if (comment == nullptr) throw ValidationException("That comment no longer exists");
        return *comment;
    }

    bool commentIdUsed(int commentId) const {
        for (int i = 0; i < count; i++)
            if (posts[i]->findComment(commentId) != nullptr) return true;
        return false;
    }

    // A comment read from comments.dat goes under its post, or under its parent if it
    // is a reply. Saving writes each parent before its replies, so the parent is already here.
    void attachLoaded(Comment* comment) {
        std::string problem = "";
        int index = indexOf(comment->getPostId());
        Comment* parent = nullptr;
        if (index < 0) {
            problem = "comment " + std::to_string(comment->getId()) + " is on a post that does not exist";
        } else if (commentIdUsed(comment->getId())) {
            problem = "two comments have Id " + std::to_string(comment->getId());
        } else if (comment->isReply()) {
            parent = posts[index]->findComment(comment->getParentId());
            if (parent == nullptr || parent->isReply())
                problem = "reply " + std::to_string(comment->getId()) + " has no comment to belong to";
        }
        if (!problem.empty()) {
            if (commentProblem.empty()) commentProblem = problem;
            delete comment;
            return;
        }
        if (parent != nullptr) parent->addReply(comment);
        else posts[index]->addComment(comment);
    }

    // posts.dat; two posts with one Id make the file damaged.
    void loadPosts() {
        files.loadRecords("posts.dat", factory, *this);
        for (int i = 0; i < count; i++) {
            for (int j = i + 1; j < count; j++) {
                if (posts[i]->getId() == posts[j]->getId()) {
                    std::string clash = "two posts have Id " + std::to_string(posts[i]->getId());
                    deleteAll();
                    std::string kept = files.keepDamagedCopy("posts.dat");
                    throw FileException("posts.dat is damaged (" + clash + "). It was kept as " + kept
                                        + " and the program starts without it.");
                }
            }
        }
        for (int i = 0; i < count; i++) Post::raiseNextIdAbove(posts[i]->getId());
    }

    // After posts.dat: a damaged comments.dat is kept aside and the posts stay.
    void loadComments() {
        commentProblem = "";
        loadingComments = true;
        try {
            files.loadRecords("comments.dat", commentFactory, *this);
        } catch (...) {
            loadingComments = false;
            throw;
        }
        loadingComments = false;
        if (!commentProblem.empty()) {
            std::string problem = commentProblem;
            commentProblem = "";
            for (int i = 0; i < count; i++) posts[i]->deleteAllComments();
            std::string kept = files.keepDamagedCopy("comments.dat");
            throw FileException("comments.dat is damaged (" + problem + "). It was kept as " + kept
                                + " and the program starts without the comments.");
        }
        for (int i = 0; i < count; i++) {
            for (int c = 0; c < posts[i]->topCommentCount(); c++) {
                const Comment& comment = posts[i]->commentAt(c);
                Comment::raiseNextIdAbove(comment.getId());
                for (int r = 0; r < comment.replyCount(); r++) Comment::raiseNextIdAbove(comment.replyAt(r).getId());
            }
        }
    }

    // P10 / X7: the earliest time after revealedUpTo at which a hidden post appears.
    // Worked out only when posts are loaded, published or restored, and after a reveal,
    // so a clock tick compares one time instead of asking every post.
    void findNextReveal() {
        nextReveal = Time(0);
        for (int i = 0; i < count; i++) {
            const Time& at = posts[i]->getVisibleFrom();
            if (posts[i]->getState() == POST_PUBLISHED && revealedUpTo < at && (nextReveal.getSeconds() == 0 || at < nextReveal))
                nextReveal = at;
        }
    }

    // A new post from the form: PostFactory builds it, then the account's permission, the
    // study group and the scheduled time are applied. A refused post is deleted, then the reason thrown.
    Post* build(const PostDraft& draft, const Account& author) {
        Post* post = factory.build(draft, author.getId());
        try {
            if (post->needsNoticePermission() && !author.canPostNotice())
                throw ValidationException("Only faculty, societies and admins can post notices");
            post->placeInGroup(draft.getGroupId());   // 0 = public
            if (draft.getVisibleFrom().getSeconds() != 0) post->scheduleFor(draft.getVisibleFrom(), draft.isCapsule());
        } catch (...) {
            delete post;
            throw;
        }
        return post;
    }

    // A post has just been published: announced now, or when its time comes (P10, X7).
    void release(const Post& post) {
        if (revealedUpTo < post.getVisibleFrom()) {
            events.publish(Event(EVENT_POST_SCHEDULED, post.getAuthorId(), post.getAuthorId(), post.getId()));
            findNextReveal();
        } else {
            announce(post);
        }
    }

    // The post is out: a notice raises a notification for everyone (X2); other posts are only logged.
    void announce(const Post& post) {
        events.publish(Event(post.isPinnedToFeed() ? EVENT_NOTICE_POSTED : EVENT_POST_PUBLISHED, post.getAuthorId(),
                             post.getAuthorId(), post.getId()));
    }

    // Every #tag of every post, built again from the captions.
    void rebuildTags() {
        tags.clear();
        for (int i = 0; i < count; i++) {
            const TextParser& parsed = posts[i]->getParsedCaption();
            for (int t = 0; t < parsed.size(); t++)
                if (parsed[t].getKind() == TOKEN_TAG) tags.add(parsed[t].value(), posts[i]->getId());
        }
    }

public:
    PostManager(FileManager& fileManager, EventBus& eventBus)
        : files(fileManager), events(eventBus), posts(new Post*[16]), count(0), capacity(16), changed(false), version(0),
          loadingComments(false), revealedUpTo(Time::now()), nextReveal(0) {}

    PostManager(const PostManager&) = delete;
    PostManager& operator=(const PostManager&) = delete;

    ~PostManager() {
        deleteAll();
        delete[] posts;
    }

    // ----- loading and saving -----

    // Receives the records of posts.dat, then those of comments.dat (one file at a time).
    void accept(Record* record) override {
        if (loadingComments) {
            Comment* comment = dynamic_cast<Comment*>(record);   // safe check: is this record a Comment?
            if (comment == nullptr) {
                delete record;
                throw FileException("comments.dat holds a record that is not a comment");
            }
            attachLoaded(comment);
            return;
        }
        Post* post = dynamic_cast<Post*>(record);   // safe check: is this record a Post?
        if (post == nullptr) {
            delete record;
            throw FileException("posts.dat holds a record that is not a post");
        }
        add(post);
    }

    void load() {
        deleteAll();
        try {
            loadPosts();
        } catch (const FileException& e) {
            // The comments belong to the lost posts: keep them aside too, or the next save would empty comments.dat.
            if (!files.fileExists("comments.dat")) throw;
            std::string kept = files.keepDamagedCopy("comments.dat");
            throw FileException(std::string(e.what()) + " Its comments were kept as " + kept + ".");
        }
        rebuildTags();
        revealedUpTo = Time::now();   // posts whose time passed while the program was closed are simply there
        findNextReveal();
        changed = !files.fileExists("tags.txt");   // a missing tag index is written again
        loadComments();
    }

    void save() {
        Record** records = new Record*[count > 0 ? count : 1];
        for (int i = 0; i < count; i++) records[i] = posts[i];
        try {
            files.saveRecords("posts.dat", records, count);
        } catch (...) {
            delete[] records;
            throw;
        }
        delete[] records;

        // comments.dat: every comment, each parent followed by its replies
        int total = 0;
        for (int i = 0; i < count; i++) total += posts[i]->totalComments();
        records = new Record*[total > 0 ? total : 1];
        int next = 0;
        for (int i = 0; i < count; i++) {
            for (int c = 0; c < posts[i]->topCommentCount(); c++) {
                Comment* comment = posts[i]->findComment(posts[i]->commentAt(c).getId());
                records[next] = comment;
                next++;
                for (int r = 0; r < comment->replyCount(); r++) {
                    records[next] = comment->findReply(comment->replyAt(r).getId());
                    next++;
                }
            }
        }
        try {
            files.saveRecords("comments.dat", records, total);
        } catch (...) {
            delete[] records;
            throw;
        }
        delete[] records;
        files.saveTagIndex(tags);
        changed = false;
    }

    void saveIfChanged() { if (changed) save(); }
    bool hasChanges() const { return changed; }
    void markChanged() { changed = true; }
    int getVersion() const { return version; }

    // ----- permissions (P5): asked of the account, never decided by a screen -----

    bool canEdit(const Account& account, const Post& post) const { return post.getAuthorId() == account.getId(); }

    bool canDelete(const Account& account, const Post& post) const {
        return account.canDeleteAnyPost() || post.getAuthorId() == account.getId();
    }

    // A comment may be deleted by its author, by the post's author (it is their post)
    // and by an Admin.
    bool canDeleteComment(const Account& account, const Post& post, const Comment& comment) const {
        return comment.getAuthorId() == account.getId() || canDelete(account, post);
    }

    // ----- changes: each throws ValidationException with a message for the screen -----

    Post& publish(const PostDraft& draft, const Account& author) {
        Post* post = build(draft, author);
        add(post);
        rebuildTags();
        release(*post);
        return *post;
    }

    // C5: an unfinished post, kept as a draft (no feed shows it, nobody hears of it).
    // The same rules as publishing apply, so a draft can always be published later.
    Post& saveDraft(const PostDraft& draft, const Account& author) {
        Post* post = build(draft, author);
        post->startAsDraft();
        add(post);
        rebuildTags();
        return *post;
    }

    // C5: the author publishes a draft; from now on it is like any new post.
    void publishDraft(int postId, const Account& by) {
        Post& post = require(postId);
        if (!canEdit(by, post)) throw ValidationException("Only the author can publish this draft");
        post.publishDraft();
        touch();
        release(post);
    }

    // ----- archive and pin (P9): the limit lives here, once for every screen -----

    // How many of the author's posts are pinned to their profile.
    int pinnedCount(int authorId) const {
        int total = 0;
        for (int i = 0; i < count; i++)
            if (posts[i]->getAuthorId() == authorId && posts[i]->isPinned()) total++;
        return total;
    }

    // Pinned posts come first on the author's profile, at most MAX_PINNED of them.
    void setPinned(int postId, const Account& by, bool on) {
        Post& post = require(postId);
        if (!canEdit(by, post)) throw ValidationException("Only the author can pin this post");
        if (on == post.isPinned()) return;
        if (on) {
            if (post.isDraft() || post.isArchived() || post.getGroupId() != 0)
                throw ValidationException("Only posts on your profile can be pinned");
            if (pinnedCount(post.getAuthorId()) >= MAX_PINNED)
                throw ValidationException("You can pin up to 3 posts. Unpin one first.");
        }
        post.setPinned(on);
        touch();
    }

    // An archived post leaves the profile and every feed but stays in the file; it can be brought back.
    void setArchived(int postId, const Account& by, bool on) {
        Post& post = require(postId);
        if (!canEdit(by, post)) throw ValidationException("Only the author can archive this post");
        if (post.isDraft() || post.getGroupId() != 0) throw ValidationException("Only posts on your profile can be archived");
        post.setArchived(on);
        touch();
    }

    void editCaption(int postId, const Account& editor, const std::string& text) {
        Post& post = require(postId);
        if (!canEdit(editor, post)) throw ValidationException("Only the author can edit this post");
        post.setCaption(text);
        touch();
        rebuildTags();
    }

    // Takes a post out of the list WITHOUT deleting it (I7): the caller owns it now,
    // with its comments and likes, and may give it back with restore().
    Post* detach(int postId, const Account& by) {
        int index = indexOf(postId);
        if (index < 0) throw ValidationException("That post no longer exists");
        if (!canDelete(by, *posts[index])) throw ValidationException("You cannot delete this post");
        Post* post = posts[index];
        for (int i = index; i < count - 1; i++) posts[i] = posts[i + 1];
        count--;
        touch();
        rebuildTags();
        return post;
    }

    // Puts a detached post back (undo); this manager owns it again.
    void restore(Post* post) {
        if (post == nullptr) return;
        if (indexOf(post->getId()) >= 0) throw ValidationException("That post is already back");
        add(post);
        rebuildTags();
        findNextReveal();
    }

    // ----- ClockListener (P10, X7) -----

    // On the first tick at or after the next reveal time, every post whose time has come
    // is announced (a scheduled notice raises its notifications now) and the version goes
    // up, so every feed rebuilds and shows it. Other ticks only compare one time.
    void onTick(const Time& now, double runSeconds) override {
        (void)runSeconds;
        if (nextReveal.getSeconds() == 0 || now < nextReveal) return;
        for (int i = 0; i < count; i++) {
            const Time& at = posts[i]->getVisibleFrom();
            if (posts[i]->getState() == POST_PUBLISHED && revealedUpTo < at && !(now < at)) announce(*posts[i]);
        }
        revealedUpTo = now;
        version++;   // nothing to save: posts.dat already holds the post
        findNextReveal();
    }

    const Time& getNextReveal() const { return nextReveal; }

    // Deletes a detached post for good, with its comments, and announces it (so its
    // notifications go too). Used when the undo time is over, and by deletePost.
    void discard(Post* post, int byId) {
        if (post == nullptr) return;
        events.publish(Event(EVENT_POST_DELETED, byId, post->getAuthorId(), post->getId()));
        delete post;
    }

    // Deletes a post for good, with its comments (the undoable way is detach + restore).
    void deletePost(int postId, const Account& by) { discard(detach(postId, by), by.getId()); }

    // A6: an account is being deleted. Its posts go (their comments with them: the
    // post owns them), and every other post forgets it (likes, comments, votes).
    // The caller deletes picture files no post uses any more.
    void removeAllOf(int userId) {
        for (int i = count - 1; i >= 0; i--) {
            if (posts[i]->getAuthorId() != userId) continue;
            events.publish(Event(EVENT_POST_DELETED, userId, userId, posts[i]->getId()));
            delete posts[i];
            for (int j = i; j < count - 1; j++) posts[j] = posts[j + 1];
            count--;
        }
        for (int i = 0; i < count; i++) posts[i]->forgetUser(userId);
        touch();
        rebuildTags();
    }

    // True if some post still shows this picture file (a deleted post's pictures go only if unused).
    bool usesPicture(const std::string& fileName) const {
        for (int i = 0; i < count; i++)
            for (int k = 0; k < posts[i]->imageCount(); k++)
                if (posts[i]->imageAt(k) == fileName) return true;
        return false;
    }

    void choose(int postId, int userId, int option) {
        require(postId).choose(userId, option);
        touch();
    }

    void claim(int postId, const Account& by) {
        require(postId).claim(by.getId());
        touch();
    }

    // Returns true if the user now likes the post (I1).
    bool toggleLike(int postId, int userId) {
        Post& post = require(postId);
        bool liked = post.toggleLike(userId);
        touch();
        if (liked) events.publish(Event(EVENT_POST_LIKED, userId, post.getAuthorId(), postId));
        return liked;
    }

    // Double-clicking a picture only ever likes (it never takes a like away).
    void like(int postId, int userId) {
        if (!require(postId).isLikedBy(userId)) toggleLike(postId, userId);
    }

    // ----- comments (I2, I3) -----

    // parentId 0 = a new top-level comment. Replies go one level deep, so a reply
    // to a reply joins the same thread (it is added to the top comment).
    const Comment& addComment(int postId, int parentId, const Account& author, const std::string& text) {
        Post& post = require(postId);
        Comment* comment = nullptr;
        int receiver = post.getAuthorId();
        EventKind kind = EVENT_COMMENT_ADDED;
        if (parentId == 0) {
            comment = new Comment(postId, 0, author.getId(), text);
            post.addComment(comment);
        } else {
            Comment* parent = &requireComment(post, parentId);
            if (parent->isReply()) parent = &requireComment(post, parent->getParentId());
            comment = new Comment(postId, parent->getId(), author.getId(), text);
            parent->addReply(comment);
            receiver = parent->getAuthorId();
            kind = EVENT_REPLY_ADDED;
        }
        touch();
        events.publish(Event(kind, author.getId(), receiver, postId, comment->getId()));
        return *comment;
    }

    // Deleting a top-level comment deletes its replies with it; each one is announced.
    void deleteComment(int postId, int commentId, const Account& by) {
        Post& post = require(postId);
        Comment& comment = requireComment(post, commentId);
        if (!canDeleteComment(by, post, comment)) throw ValidationException("You cannot delete this comment");
        IdList gone;   // the comment and its replies, noted before they are deleted
        gone.add(commentId);
        for (int r = 0; r < comment.replyCount(); r++) gone.add(comment.replyAt(r).getId());
        post.deleteComment(commentId);
        touch();
        for (int i = 0; i < gone.size(); i++)
            events.publish(Event(EVENT_COMMENT_DELETED, by.getId(), post.getAuthorId(), postId, gone[i]));
    }

    // Returns true if the user now likes the comment (I3).
    bool toggleCommentLike(int postId, int commentId, int userId) {
        Comment& comment = requireComment(require(postId), commentId);
        bool liked = comment.toggleLike(userId);
        touch();
        if (liked) events.publish(Event(EVENT_COMMENT_LIKED, userId, comment.getAuthorId(), postId, commentId));
        return liked;
    }

    // ----- lookups -----

    int size() const { return count; }

    const Post& at(int index) const {
        if (index < 0 || index >= count) throw ValidationException("post index out of range");
        return *posts[index];
    }

    const Post* findById(int postId) const {
        int index = indexOf(postId);
        return index < 0 ? nullptr : posts[index];
    }

    // Carousel paging is the only change a screen makes directly (it is not saved).
    Post* findForViewing(int postId) {
        int index = indexOf(postId);
        return index < 0 ? nullptr : posts[index];
    }

    int countByAuthor(int accountId) const {
        int total = 0;
        for (int i = 0; i < count; i++)
            if (posts[i]->getAuthorId() == accountId) total++;
        return total;
    }

    // Posts with this tag (lower case, without '#'); nullptr if none (Q2).
    const IdList* postsWithTag(const std::string& tag) const { return tags.find(tag); }

    // The posts of one campus-board column (screen 10); each kind says its own column.
    IdList campusPosts(CampusSection section) const {
        IdList result;
        for (int i = 0; i < count; i++)
            if (section != CAMPUS_NONE && posts[i]->campusSection() == section) result.add(posts[i]->getId());
        return result;
    }
    const TagIndex& getTagIndex() const { return tags; }
};

#endif
