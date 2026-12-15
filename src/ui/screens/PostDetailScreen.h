#ifndef POSTDETAILSCREEN_H
#define POSTDETAILSCREEN_H

#include <string>
#include "core/DrawContext.h"
#include "core/TextToken.h"
#include "core/ValidationException.h"
#include "models/Comment.h"
#include "ui/screens/DeleteCommentAction.h"
#include "ui/screens/DeletePostAction.h"
#include "ui/screens/EditCaptionScreen.h"
#include "ui/screens/ReportScreen.h"
#include "ui/screens/SaveToCollectionScreen.h"
#include "ui/screens/ShareScreen.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/CommentList.h"
#include "ui/widgets/DoubleClick.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/PostActions.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// Screen 05: one post, full size, with its comments (I2, I3). Click the author
// (or a comment's writer) to open their profile (R1). Click the heart
// or double-click the picture to like (I1); click a poll option to vote (P4) or an event answer (X3);
// click the left or right half of a carousel to page (P3); click a video to pause it (B1). Buttons appear only
// when the account may use them (P5, X4); every rule is checked again by PostManager.
// The author also gets Publish (a draft, C5), Pin / Unpin and Archive / Unarchive (P9);
// anyone who may see the post gets the bookmark and "Save to collection" (P8), and
// "Send to..." (I4: share it in a chat); someone else's post can be reported (I5).
// The comment box stays at the bottom; Reply under a comment answers that thread.
class PostDetailScreen : public Screen {
private:
    int postId;          // kept as an Id: the post is looked up every frame, so a deleted post is noticed
    ScrollView scroll;
    Button editButton;
    Button deleteButton;
    Button claimButton;
    Button publishButton;       // C5: a draft
    Button pinButton;           // P9
    Button archiveButton;       // P9
    Button collectionButton;    // P8
    Button shareButton;         // I4
    Button reportButton;        // I5
    bool canReport;
    CommentList comments;
    TextBox commentBox;
    IconButton sendButton;
    Button cancelReplyButton;
    DoubleClick pictureClicks;
    bool canEdit;
    bool canDelete;
    bool canClaim;
    bool isMine;                // the author: drafts, pins and the archive are theirs
    bool canSave;               // P8: the viewer may save this post
    bool saved;
    Rectangle card;
    Rectangle inputBar;
    int replyTo;                 // the comment being answered (0 = a new comment)
    std::string replyName;
    double likedAt;              // when the viewer last liked here (for the heart animation)
    bool videoPaused;            // B1: a click on the video pauses it
    bool likedByDoubleClick;     // then the big heart shows over the picture too

    static const int INPUT_HEIGHT = 64;
    static const int REPLY_STRIP = 30;

    const Account* me() const { return context.users().findById(context.session().currentUserId()); }

    void placeButton(Button& button, bool shown, Rectangle area, float& y) {
        if (!shown) return;
        button.setBounds(Rectangle{ area.x + 16.0f, y, area.width - 32.0f, 44.0f });
        button.setClip(area);
        button.update();
        y += 56.0f;
    }

    void like(bool toggle) {
        int viewer = context.session().currentUserId();
        try {
            if (toggle) context.posts().toggleLike(postId, viewer);
            else context.posts().like(postId, viewer);
            likedAt = GetTime();
            likedByDoubleClick = !toggle;
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    void handleCardClick(const Post& post) {
        Vector2 mouse = GetMousePosition();
        Rectangle body = post.bodyArea(card);
        int option = post.optionAt(body, mouse);
        TextToken link = post.linkAt(card, mouse);
        if (CheckCollisionPointRec(mouse, post.headerArea(card))) {
            context.requestProfile(post.getAuthorId());
        } else if (link.isLink()) {
            context.requestLink(link);   // P6: #tag -> tag page, @name -> profile
        } else if (CheckCollisionPointRec(mouse, post.likeArea(card))) {
            like(true);
        } else if (canSave && CheckCollisionPointRec(mouse, post.saveArea(card))) {
            toggleSaved();
        } else if (CheckCollisionPointRec(mouse, post.commentArea(card))) {
            commentBox.setFocused(true);
        } else if (option >= 0) {
            try {
                context.posts().choose(postId, context.session().currentUserId(), option);
                context.screens().showToast(post.choiceSavedText());
            } catch (const ValidationException& e) {
                context.screens().showToast(e.what());
            }
        } else if (CheckCollisionPointRec(mouse, body) && pictureClicks.click(postId, GetTime(), mouse)) {
            like(false);
        }
    }

    // P8: the bookmark saves the post in "All saved", or takes it out of every collection.
    void toggleSaved() {
        try {
            bool now = context.groups().toggleSaved(context.session().currentUserId(), postId, context.posts());
            context.screens().showToast(now ? "Saved: Profile > Saved" : "Removed from your saved posts");
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    // C5 and P9: the author's own buttons. PostManager checks each rule again.
    void ownerActions(const Post& post, const Account& account) {
        try {
            if (post.isDraft() && publishButton.wasClicked()) {
                context.posts().publishDraft(postId, account);
                context.screens().showToast("Published");
            }
            if (!post.isDraft() && pinButton.wasClicked()) {
                bool pin = !post.isPinned();
                context.posts().setPinned(postId, account, pin);
                context.screens().showToast(pin ? "Pinned to your profile" : "Unpinned");
            }
            if (!post.isDraft() && archiveButton.wasClicked()) {
                bool archive = !post.isArchived();
                context.posts().setArchived(postId, account, archive);
                context.screens().showToast(archive ? "Archived: only you see it, in Profile > Archived" : "Back on your profile");
            }
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    // A single click on the picture (no second click came): a video pauses or goes on (B1),
    // a carousel pages left or right.
    void pageIfSingleClick(const Post& post) {
        if (pictureClicks.takeSingle(GetTime()) == 0) return;
        if (!post.videoName().empty()) videoPaused = !videoPaused;
        if (post.pageCount() <= 1) return;
        Rectangle body = post.bodyArea(card);
        Post* viewing = context.posts().findForViewing(postId);
        bool forward = pictureClicks.getPoint().x > body.x + body.width / 2.0f;
        viewing->showPage(viewing->currentPage() + (forward ? 1 : -1));
    }

    void startReply(const Post& post, int commentId) {
        const Comment* comment = post.findComment(commentId);
        if (comment == nullptr) return;
        replyTo = comment->isReply() ? comment->getParentId() : commentId;   // replies stay one level deep
        replyName = context.users().nameOf(comment->getAuthorId());
        const Account* author = context.users().findById(comment->getAuthorId());
        commentBox.setText(author != nullptr ? "@" + author->getUsername() + " " : std::string(""));
        commentBox.setFocused(true);
        comments.openThread(replyTo);
    }

    void sendComment(const Account* account) {
        if (account == nullptr) return;
        try {
            context.posts().addComment(postId, replyTo, *account, commentBox.getText());
            if (replyTo != 0) comments.openThread(replyTo);
            commentBox.clear();
            replyTo = 0;
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
    }

    void updateInputBar(Rectangle area, const Account* account) {
        float barHeight = INPUT_HEIGHT + (replyTo != 0 ? REPLY_STRIP : 0.0f);
        inputBar = Rectangle{ area.x, area.y + area.height - barHeight, area.width, barHeight };
        float y = inputBar.y + 10.0f;
        if (replyTo != 0) {
            cancelReplyButton.setBounds(Rectangle{ area.x + area.width - 90.0f, inputBar.y + 4.0f, 78.0f, 24.0f });
            cancelReplyButton.update();
            if (cancelReplyButton.wasClicked()) {
                replyTo = 0;
                commentBox.clear();
            }
            y += REPLY_STRIP;
        }
        commentBox.setBounds(Rectangle{ area.x + 12.0f, y, area.width - 12.0f - 60.0f, 44.0f });
        sendButton.setBounds(Rectangle{ area.x + area.width - 56.0f, y, 44.0f, 44.0f });
        commentBox.update();
        sendButton.update();
        if (sendButton.wasClicked() || commentBox.wasSubmitted()) sendComment(account);
    }

public:
    PostDetailScreen(AppContext& appContext, int id)
        : Screen(appContext), postId(id), editButton("Edit caption", BUTTON_SECONDARY),
          deleteButton("Delete post", BUTTON_DANGER), claimButton("Mark claimed"), publishButton("Publish now"),
          pinButton("Pin to profile", BUTTON_SECONDARY), archiveButton("Archive", BUTTON_SECONDARY),
          collectionButton("Save to collection...", BUTTON_SECONDARY), shareButton("Send to...", BUTTON_SECONDARY),
          reportButton("Report post", BUTTON_SECONDARY), canReport(false),
          commentBox("Add a comment...", Comment::MAX_TEXT), sendButton(ICON_SEND), cancelReplyButton("Cancel", BUTTON_TEXT),
          canEdit(false), canDelete(false), canClaim(false), isMine(false), canSave(false), saved(false), card{ 0, 0, 0, 0 }, inputBar{ 0, 0, 0, 0 }, replyTo(0),
          likedAt(-1000.0), videoPaused(false), likedByDoubleClick(false) {
        sendButton.setTooltip("Post comment (Enter)");
    }

    std::string title() const override { return "Post"; }

    void update(Rectangle area) override {
        const Post* post = context.posts().findById(postId);
        const Account* account = me();
        bool hiddenFromMe = post != nullptr && (post->isDraft() || post->isArchived())
                         && (account == nullptr || post->getAuthorId() != account->getId());   // C5, P9: only the author
        if (post == nullptr || hiddenFromMe) {   // deleted meanwhile (or an old link to a hidden post): nothing to show
            context.screens().pop();
            return;
        }
        canEdit = account != nullptr && context.posts().canEdit(*account, *post);
        canDelete = account != nullptr && context.posts().canDelete(*account, *post);
        canClaim = account != nullptr && post->canBeClaimedBy(account->getId());
        isMine = account != nullptr && post->getAuthorId() == account->getId() && post->getGroupId() == 0;
        canSave = account != nullptr && context.groups().canSave(account->getId(), postId, context.posts());
        saved = account != nullptr && context.groups().isSaved(account->getId(), postId);
        pinButton.setLabel(post->isPinned() ? "Unpin from profile" : "Pin to profile");
        pinButton.setTooltip("Pinned posts come first on your profile (up to 3)");
        archiveButton.setLabel(post->isArchived() ? "Unarchive" : "Archive");
        archiveButton.setTooltip(post->isArchived() ? "Show it on your profile again" : "Hide it from your profile without deleting it");
        if (replyTo != 0 && post->findComment(replyTo) == nullptr) replyTo = 0;   // that thread was deleted

        float barHeight = INPUT_HEIGHT + (replyTo != 0 ? REPLY_STRIP : 0.0f);
        Rectangle list = { area.x, area.y, area.width, area.height - barHeight };
        scroll.setBounds(list);
        scroll.update();
        card = Rectangle{ list.x, list.y - scroll.getOffset(), list.width, post->height(list.width) };
        float y = card.y + card.height + 16.0f;
        placeButton(claimButton, canClaim, list, y);
        placeButton(publishButton, isMine && post->isDraft(), list, y);
        placeButton(pinButton, isMine && !post->isDraft() && !post->isArchived(), list, y);
        placeButton(archiveButton, isMine && !post->isDraft(), list, y);
        placeButton(collectionButton, canSave, list, y);
        placeButton(shareButton, canSave, list, y);   // I4: the same rule: a post you may see
        canReport = account != nullptr && context.reports().canReport(account->getId(), postId);
        placeButton(reportButton, canReport, list, y);
        placeButton(editButton, canEdit, list, y);
        placeButton(deleteButton, canDelete, list, y);

        comments.show(*post, context.users(), &context.images(), context.posts(), account)
            .setHideLikeCounts(context.config().hidesLikeCounts());
        comments.setBounds(Rectangle{ list.x, y, list.width, 0.0f });
        float listHeight = comments.measure();
        comments.setBounds(Rectangle{ list.x, y, list.width, listHeight });
        comments.setClip(list);
        comments.update();
        y += listHeight;
        scroll.setContentHeight(y + 8.0f - card.y);

        Vector2 mouse = GetMousePosition();
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, list) && CheckCollisionPointRec(mouse, card))
            handleCardClick(*post);
        pageIfSingleClick(*post);
        context.videos().keepPlaying(post->videoName(), videoPaused);   // B1: "" (no video) plays nothing

        try {
            if (comments.likeClickedId() != 0)
                context.posts().toggleCommentLike(postId, comments.likeClickedId(), context.session().currentUserId());
        } catch (const ValidationException& e) {
            context.screens().showToast(e.what());
        }
        if (comments.replyClickedId() != 0) startReply(*post, comments.replyClickedId());
        if (comments.authorClickedId() != 0) context.requestProfile(comments.authorClickedId());
        if (comments.clickedLink().isLink()) context.requestLink(comments.clickedLink());
        if (comments.deleteClickedId() != 0)
            context.screens().ask("Delete comment?", "Replies to it are deleted too.", "Delete",
                                  new DeleteCommentAction(context, postId, comments.deleteClickedId()));

        if (canClaim && claimButton.wasClicked()) {
            try {
                context.posts().claim(postId, *account);
                context.screens().showToast("Marked as claimed");
            } catch (const ValidationException& e) {
                context.screens().showToast(e.what());
            }
        }
        if (isMine) ownerActions(*post, *account);
        if (canSave && collectionButton.wasClicked()) context.screens().push(new SaveToCollectionScreen(context, postId));
        if (canSave && shareButton.wasClicked()) context.screens().push(new ShareScreen(context, postId));
        if (canReport && reportButton.wasClicked()) context.screens().push(new ReportScreen(context, postId));
        if (canEdit && editButton.wasClicked()) context.screens().push(new EditCaptionScreen(context, postId));
        if (canDelete && deleteButton.wasClicked())
            context.screens().ask("Delete post?", "This post will be removed for everyone. You can undo it for 5 seconds.",
                                  "Delete", new DeletePostAction(context, postId));

        updateInputBar(area, account);
    }

    void draw(Rectangle area) const override {
        (void)area;
        const Post* post = context.posts().findById(postId);
        if (post == nullptr) return;
        const Theme& theme = Theme::get();
        int viewer = context.session().currentUserId();
        scroll.begin();
        post->draw(DrawContext(card, viewer, Time::now(), context.users(), &context.images(), context.config().hidesLikeCounts()));
        if (videoPaused) DrawContext::drawPlaySign(post->bodyArea(card));
        PostActions::draw(*post, card, viewer, GetTime() - likedAt, likedByDoubleClick, canSave ? (saved ? 1 : 0) : -1);
        if (canClaim) claimButton.draw();
        if (isMine && post->isDraft()) publishButton.draw();
        if (isMine && !post->isDraft() && !post->isArchived()) pinButton.draw();
        if (isMine && !post->isDraft()) archiveButton.draw();
        if (canSave) collectionButton.draw();
        if (canSave) shareButton.draw();
        if (canReport) reportButton.draw();
        if (canEdit) editButton.draw();
        if (canDelete) deleteButton.draw();
        comments.draw();
        scroll.end();
        scroll.draw();

        DrawRectangleRec(inputBar, theme.getSurface());
        DrawLineEx(Vector2{ inputBar.x, inputBar.y }, Vector2{ inputBar.x + inputBar.width, inputBar.y }, 1.0f, theme.getBorder());
        if (replyTo != 0) {
            std::string text = "Replying to " + replyName;
            DrawText(text.c_str(), (int)inputBar.x + 14, (int)inputBar.y + 9, Theme::FONT_SMALL, theme.getMutedText());
            cancelReplyButton.draw();
        }
        commentBox.draw();
        sendButton.draw();
    }
};

#endif
