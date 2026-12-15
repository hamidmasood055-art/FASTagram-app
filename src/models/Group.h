#ifndef GROUP_H
#define GROUP_H

#include <istream>
#include <ostream>
#include <string>
#include "core/BinaryIO.h"
#include "core/IdList.h"
#include "core/Record.h"
#include "core/ValidationException.h"

// Base of the groups saved in groups.dat: a society's members (X5) and study groups
// (X6). A group holds the Ids of its people, never copies of the accounts:
// aggregation (handbook X5: "the society holds member Ids, not member copies").
class Group : public Record {
private:
    static inline int nextId = 1;   // next free group Id (saved in config.txt)

    int id;
    int ownerId;      // the society account, or the person who made the study group
    IdList members;

protected:
    static void require(bool condition, const std::string& message) {
        if (!condition) throw ValidationException(message);
    }

    // An empty group for the factory; read() fills it.
    Group() : id(0), ownerId(0) {}

    // A new group: each kind checks its own rules, then calls takeId(), so a refused group uses no Id.
    explicit Group(int owner) : id(0), ownerId(owner) { require(owner >= 1, "a group needs an owner"); }

    void takeId() {
        id = nextId;
        nextId++;
    }

    void setOwner(int accountId) { ownerId = accountId; }
    void addMemberId(int accountId) { members.add(accountId); }
    bool removeMemberId(int accountId) { return members.remove(accountId); }

public:
    Group(const Group&) = delete;
    Group& operator=(const Group&) = delete;
    virtual ~Group() {}

    // ----- Id counter (D1) -----
    static int peekNextId() { return nextId; }
    static void setNextId(int value) { nextId = value < 1 ? 1 : value; }
    static void raiseNextIdAbove(int usedId) { if (usedId >= nextId) nextId = usedId + 1; }

    int getId() const override { return id; }
    int getOwnerId() const { return ownerId; }
    const IdList& getMembers() const { return members; }
    int memberCount() const { return members.size(); }
    bool isMember(int accountId) const { return members.contains(accountId); }

    // ----- binary record (D1): derived write()/read() call these first -----
    void write(std::ostream& out) const override {
        BinaryIO::writeInt(out, id);
        BinaryIO::writeInt(out, ownerId);
        members.write(out);
    }

    void read(std::istream& in) override {
        id = BinaryIO::readInt(in);
        require(id >= 1, "group Id must be 1 or more");
        ownerId = BinaryIO::readInt(in);
        require(ownerId >= 1, "group has no owner");
        members.read(in);
    }
};

#endif
