#ifndef IDLIST_H
#define IDLIST_H

#include <istream>
#include <ostream>
#include "core/BinaryIO.h"
#include "core/ValidationException.h"

// A growable list of record Ids (likes, followers, members, saved posts...).
// No duplicates: adding an Id twice does nothing.
// Owns its int array, so it follows the rule of three.
class IdList {
private:
    int* ids;        // owned: new[] here, delete[] in the destructor
    int count;
    int capacity;

    void grow() {
        int newCapacity = capacity * 2;
        int* bigger = new int[newCapacity];
        for (int i = 0; i < count; i++) bigger[i] = ids[i];
        delete[] ids;
        ids = bigger;
        capacity = newCapacity;
    }

public:
    IdList() : ids(new int[4]), count(0), capacity(4) {}

    IdList(const IdList& other) : ids(new int[other.capacity]), count(other.count), capacity(other.capacity) {
        for (int i = 0; i < count; i++) ids[i] = other.ids[i];
    }

    IdList& operator=(const IdList& other) {
        if (this != &other) {
            int* copy = new int[other.capacity];   // allocate first, so a failure leaves us unchanged
            for (int i = 0; i < other.count; i++) copy[i] = other.ids[i];
            delete[] ids;
            ids = copy;
            count = other.count;
            capacity = other.capacity;
        }
        return *this;
    }

    ~IdList() { delete[] ids; }

    // Returns false if the Id was already there.
    bool add(int id) {
        if (contains(id)) return false;
        if (count == capacity) grow();
        ids[count] = id;
        count++;
        return true;
    }

    // Returns false if the Id was not there.
    bool remove(int id) {
        for (int i = 0; i < count; i++) {
            if (ids[i] == id) {
                for (int j = i; j < count - 1; j++) ids[j] = ids[j + 1];
                count--;
                return true;
            }
        }
        return false;
    }

    bool contains(int id) const {
        for (int i = 0; i < count; i++)
            if (ids[i] == id) return true;
        return false;
    }

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
    void clear() { count = 0; }

    int operator[](int index) const {
        if (index < 0 || index >= count) throw ValidationException("IdList index out of range");
        return ids[index];
    }

    void write(std::ostream& out) const {
        BinaryIO::writeInt(out, count);
        for (int i = 0; i < count; i++) BinaryIO::writeInt(out, ids[i]);
    }

    void read(std::istream& in) {
        clear();
        int n = BinaryIO::readInt(in);
        if (n < 0) throw FileException("negative Id count");
        for (int i = 0; i < n; i++) add(BinaryIO::readInt(in));
    }
};

#endif
