#ifndef STUDYGROUP_H
#define STUDYGROUP_H

#include <string>
#include "raylib.h"
#include "core/BinaryIO.h"
#include "core/DrawContext.h"
#include "core/Icons.h"
#include "core/Theme.h"
#include "core/IdList.h"
#include "models/Group.h"
#include "models/GroupRole.h"
#include "models/MemberRole.h"
#include "models/ModeratorRole.h"
#include "models/OutsiderRole.h"
#include "models/OwnerRole.h"

// A private study group with its own feed (X6). The owner, the moderators and the
// members each get a GroupRole, and every rule below asks the role, never the user:
// adding needs canAddMember, removing needs canRemoveMember and a higher rank,
// making a moderator needs canPromote, leaving needs canLeave.
// Members include the owner and the moderators.
class StudyGroup : public Group {
    friend class GroupFactory;

private:
    std::string name;
    IdList moderators;

    StudyGroup() : Group() {}

    void setName(const std::string& text) {
        require(text.find_first_not_of(' ') != std::string::npos, "Give the group a name");
        require((int)text.length() <= MAX_NAME, "A group name must be at most 40 characters");
        name = text;
    }

public:
    static const unsigned char TAG = 2;
    static const int MAX_NAME = 40;
    static const int ROW = 64;   // height of its row in the group list

    StudyGroup(int owner, const std::string& groupName) : Group(owner) {
        setName(groupName);
        addMemberId(owner);
        takeId();
    }

    unsigned char typeTag() const override { return TAG; }
    const std::string& getName() const { return name; }
    const IdList& getModerators() const { return moderators; }

    // The role of one person here (one shared object of each kind: roles hold no data).
    const GroupRole& roleOf(int accountId) const {
        static const OwnerRole owner;
        static const ModeratorRole moderator;
        static const MemberRole member;
        static const OutsiderRole outsider;
        if (accountId == getOwnerId()) return owner;
        if (moderators.contains(accountId)) return moderator;
        if (isMember(accountId)) return member;
        return outsider;
    }

    void addMember(int byId, int accountId) {
        require(roleOf(byId).canAddMember(), "Only the owner and moderators can add people");
        require(accountId >= 1 && !isMember(accountId), "That person is already in the group");
        addMemberId(accountId);
    }

    // Someone removes another person (needs a higher rank), or a person leaves (byId == accountId).
    void removeMember(int byId, int accountId) {
        require(isMember(accountId), "That person is not in the group");
        if (byId == accountId) {
            require(roleOf(byId).canLeave(), "The owner cannot leave the group");
        } else {
            const GroupRole& by = roleOf(byId);
            require(by.canRemoveMember() && by.rank() > roleOf(accountId).rank(), "You cannot remove this person");
        }
        moderators.remove(accountId);
        removeMemberId(accountId);
    }

    // The owner makes a member a moderator.
    void promote(int byId, int accountId) {
        require(roleOf(byId).canPromote(), "Only the owner can make moderators");
        require(isMember(accountId) && accountId != getOwnerId() && !moderators.contains(accountId),
                "Only a member can become a moderator");
        moderators.add(accountId);
    }

    // An account was deleted (A6). If it was the owner, the first moderator (else the first
    // other member) takes over. False when nobody is left: the group should be deleted.
    bool forget(int accountId) {
        if (accountId == getOwnerId()) {
            int next = moderators.size() > 0 ? moderators[0] : 0;
            for (int i = 0; next == 0 && i < getMembers().size(); i++)
                if (getMembers()[i] != accountId) next = getMembers()[i];
            if (next == 0) return false;
            setOwner(next);
            moderators.remove(next);
        }
        moderators.remove(accountId);
        removeMemberId(accountId);
        return true;
    }

    // Its row in the list of study groups: name, member count and the viewer's role.
    void draw(const DrawContext& context) const {
        const Theme& theme = Theme::get();
        Rectangle row = context.getArea();
        DrawCircleV(Vector2{ row.x + 36.0f, row.y + ROW / 2.0f }, 22.0f, Fade(theme.getAccent(), 0.15f));
        Icons::draw(ICON_USERS, Vector2{ row.x + 36.0f, row.y + ROW / 2.0f }, 22.0f, theme.getAccent());
        DrawText(name.c_str(), (int)row.x + 70, (int)row.y + 12, Theme::FONT_NORMAL, theme.getText());
        std::string line = std::to_string(memberCount()) + (memberCount() == 1 ? " member" : " members") + "  -  You: "
                         + roleOf(context.getViewerId()).name();
        DrawText(line.c_str(), (int)row.x + 70, (int)row.y + 38, Theme::FONT_SMALL - 2, theme.getMutedText());
        DrawLineEx(Vector2{ row.x + 70.0f, row.y + ROW - 1.0f }, Vector2{ row.x + row.width, row.y + ROW - 1.0f }, 1.0f,
                   theme.getBorder());
    }

    void write(std::ostream& out) const override {
        Group::write(out);
        BinaryIO::writeString(out, name);
        moderators.write(out);
    }

    void read(std::istream& in) override {
        Group::read(in);
        setName(BinaryIO::readString(in));
        moderators.read(in);
        require(isMember(getOwnerId()), "a study group's owner must be a member");
        for (int i = 0; i < moderators.size(); i++) require(isMember(moderators[i]), "a moderator must be a member");
    }
};

#endif
