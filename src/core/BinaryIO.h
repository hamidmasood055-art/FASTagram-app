#ifndef BINARYIO_H
#define BINARYIO_H

#include <istream>
#include <ostream>
#include <string>
#include "core/FileException.h"

// Small static helpers for the binary .dat files.
// Strings are written as a length, then the characters. Every read is checked.
// Files are written in the newest layout (VERSION); older files are still read:
// while a file is being read, fileVersion() says which layout it has, so a record
// added a field in a later version reads that field only from files that have it.
class BinaryIO {
private:
    static inline int readingVersion = 1;   // layout of the file being read now

public:
    // 2: posts carry the time-capsule flag (X7); 3: messages carry their reactions (M4); 4: accounts carry a real password hash (B6)
    static const int VERSION = 4;
    static const int MAX_STRING = 1000000;   // a longer length means the file is damaged

    static void writeInt(std::ostream& out, int value) {
        out.write(reinterpret_cast<const char*>(&value), sizeof(value));
    }
    static int readInt(std::istream& in) {
        int value = 0;
        in.read(reinterpret_cast<char*>(&value), sizeof(value));
        check(in, "a number");
        return value;
    }

    static void writeLong(std::ostream& out, long long value) {
        out.write(reinterpret_cast<const char*>(&value), sizeof(value));
    }
    static long long readLong(std::istream& in) {
        long long value = 0;
        in.read(reinterpret_cast<char*>(&value), sizeof(value));
        check(in, "a number");
        return value;
    }

    static void writeByte(std::ostream& out, unsigned char value) {
        out.write(reinterpret_cast<const char*>(&value), 1);
    }
    static unsigned char readByte(std::istream& in) {
        unsigned char value = 0;
        in.read(reinterpret_cast<char*>(&value), 1);
        check(in, "a byte");
        return value;
    }

    static void writeBool(std::ostream& out, bool value) { writeByte(out, value ? 1 : 0); }
    static bool readBool(std::istream& in) { return readByte(in) != 0; }

    static void writeString(std::ostream& out, const std::string& text) {
        int length = (int)text.length();
        writeInt(out, length);
        if (length > 0) out.write(text.data(), length);
    }
    static std::string readString(std::istream& in) {
        int length = readInt(in);
        if (length < 0 || length > MAX_STRING) throw FileException("text field has an impossible length");
        std::string text(length, '\0');
        if (length > 0) in.read(&text[0], length);
        check(in, "a text field");
        return text;
    }

    // Header: magic "FTG1", version, record count.
    static void writeHeader(std::ostream& out, int recordCount) {
        out.write("FTG1", 4);
        writeInt(out, VERSION);
        writeInt(out, recordCount);
    }
    // The layout of the file being read (1 to VERSION).
    static int fileVersion() { return readingVersion; }

    // Returns the record count; throws if the header is wrong. Remembers the file's version.
    static int readHeader(std::istream& in) {
        char magic[4];
        in.read(magic, 4);
        check(in, "the header");
        if (magic[0] != 'F' || magic[1] != 'T' || magic[2] != 'G' || magic[3] != '1')
            throw FileException("not a FASTagram data file (bad header)");
        int version = readInt(in);
        if (version < 1 || version > VERSION) throw FileException("unsupported file version " + std::to_string(version));
        readingVersion = version;
        int count = readInt(in);
        if (count < 0) throw FileException("negative record count");
        return count;
    }

private:
    static void check(const std::istream& in, const std::string& what) {
        if (!in) throw FileException("file ended or broke while reading " + what);
    }
};

#endif
