#ifndef FOLLOWLINK_H
#define FOLLOWLINK_H

#include <istream>
#include <ostream>
#include "core/BinaryIO.h"
#include "core/Record.h"
#include "core/ValidationException.h"

// One line of the social graph as it is stored in follows.dat (R2, R4):
// "account from follows / blocks / mutes / restricts account to".
// While the program runs the graph lives in the accounts' own lists; UserManager
// turns those lists into links to save them, and links back into lists on loading.
enum LinkKind { LINK_FOLLOW, LINK_BLOCK, LINK_MUTE, LINK_RESTRICT, LINK_KIND_COUNT };

class FollowLink : public Record {
    friend class FollowFactory;

private:
    LinkKind kind;
    int fromId;
    int toId;

    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

    // An empty link for the factory; read() fills it and checks it.
    FollowLink() : kind(LINK_FOLLOW), fromId(0), toId(0) {}

public:
    static const unsigned char TAG = 1;

    FollowLink(LinkKind what, int from, int to) : kind(what), fromId(from), toId(to) {
        require(from >= 1 && to >= 1 && from != to, "a link needs two different accounts");
    }

    FollowLink(const FollowLink&) = delete;
    FollowLink& operator=(const FollowLink&) = delete;

    LinkKind getKind() const { return kind; }
    int getFromId() const { return fromId; }
    int getToId() const { return toId; }

    // A link has no Id of its own; the Id asked by the file layer is the account it starts from.
    int getId() const override { return fromId; }
    unsigned char typeTag() const override { return TAG; }

    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, (int)kind);
        BinaryIO::writeInt(out, fromId);
        BinaryIO::writeInt(out, toId);
    }

    void read(std::istream& in) override {
        int readKind = BinaryIO::readInt(in);
        require(readKind >= 0 && readKind < LINK_KIND_COUNT, "unknown kind of link");
        kind = (LinkKind)readKind;
        fromId = BinaryIO::readInt(in);
        toId = BinaryIO::readInt(in);
        require(fromId >= 1 && toId >= 1 && fromId != toId, "a link needs two different accounts");
    }
};

#endif
