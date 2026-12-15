#ifndef FOLLOWREQUEST_H
#define FOLLOWREQUEST_H

#include <istream>
#include <ostream>
#include "core/BinaryIO.h"
#include "core/Record.h"
#include "core/Time.h"
#include "core/ValidationException.h"

// A request to follow a private account (R6). It moves through its states only
// in order: PENDING, then ACCEPTED or DECLINED, through accept() / decline().
// The state is never written directly, so a decided request cannot change again.
enum RequestState { REQUEST_PENDING, REQUEST_ACCEPTED, REQUEST_DECLINED, REQUEST_STATE_COUNT };

class FollowRequest : public Record {
    friend class FollowFactory;

private:
    static inline int nextId = 1;   // next free request Id (saved in config.txt)

    int id;
    int fromId;          // who asked
    int toId;            // the private account that decides
    RequestState state;
    Time created;

    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

    // An empty request for the factory; read() fills it and checks it.
    FollowRequest() : id(0), fromId(0), toId(0), state(REQUEST_PENDING) {}

public:
    static const unsigned char TAG = 2;

    // A new request starts PENDING and takes the next Id.
    FollowRequest(int from, int to) : id(0), fromId(from), toId(to), state(REQUEST_PENDING), created(Time::now()) {
        require(from >= 1 && to >= 1 && from != to, "a request needs two different accounts");
        id = nextId;
        nextId++;
    }

    FollowRequest(const FollowRequest&) = delete;
    FollowRequest& operator=(const FollowRequest&) = delete;

    // ----- Id counter (D1) -----
    static int peekNextId() { return nextId; }
    static void setNextId(int value) { nextId = value < 1 ? 1 : value; }
    static void raiseNextIdAbove(int usedId) { if (usedId >= nextId) nextId = usedId + 1; }

    int getId() const override { return id; }
    int getFromId() const { return fromId; }
    int getToId() const { return toId; }
    RequestState getState() const { return state; }
    bool isPending() const { return state == REQUEST_PENDING; }
    const Time& getCreated() const { return created; }

    // The only two ways the state changes, and only from PENDING.
    void accept() {
        require(state == REQUEST_PENDING, "This request was already answered");
        state = REQUEST_ACCEPTED;
    }

    void decline() {
        require(state == REQUEST_PENDING, "This request was already answered");
        state = REQUEST_DECLINED;
    }

    unsigned char typeTag() const override { return TAG; }

    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, id);
        BinaryIO::writeInt(out, fromId);
        BinaryIO::writeInt(out, toId);
        BinaryIO::writeInt(out, (int)state);
        BinaryIO::writeLong(out, created.getSeconds());
    }

    void read(std::istream& in) override {
        id = BinaryIO::readInt(in);
        require(id >= 1, "request Id must be 1 or more");
        fromId = BinaryIO::readInt(in);
        toId = BinaryIO::readInt(in);
        require(fromId >= 1 && toId >= 1 && fromId != toId, "a request needs two different accounts");
        int readState = BinaryIO::readInt(in);
        require(readState >= 0 && readState < REQUEST_STATE_COUNT, "unknown request state");
        state = (RequestState)readState;
        created = Time(BinaryIO::readLong(in));
    }
};

#endif
