#ifndef PASSWORDHASHER_H
#define PASSWORDHASHER_H

#include <random>
#include <string>
#include "monocypher/monocypher.h"

// B6: turns salt + password into a hash, so the real password is never stored (A2).
// The hash is Argon2id from the Monocypher library: it fills 19 MB of memory and reads it twice,
// so trying millions of guesses on a stolen users.dat is far too slow.
// Every account has its own salt of 16 random bytes, so equal passwords give different hashes.
// Accounts made before B6 have an older, weak number (djb2), kept as "djb2$<number>": they can
// still log in, and UserManager replaces the number with a real hash at that moment.
class PasswordHasher {
private:
    static const int SALT_BYTES = 16;
    static const int HASH_BYTES = 32;
    static const int MEMORY_BLOCKS = 19456;   // of 1024 bytes
    static const int PASSES = 2;

    static std::string toHex(const unsigned char* bytes, int count) {
        const char* hexDigits = "0123456789abcdef";
        std::string text = "";
        for (int i = 0; i < count; i++) {
            text += hexDigits[bytes[i] / 16];
            text += hexDigits[bytes[i] % 16];
        }
        return text;
    }

    // The old formula: h = h * 33 + next character. Only checks old accounts.
    static unsigned long long oldNumber(const std::string& salt, const std::string& password) {
        std::string text = salt + password;
        unsigned long long h = 5381;
        for (int i = 0; i < (int)text.length(); i++)
            h = h * 33 + (unsigned char)text[i];
        return h;
    }

public:
    static const int HASH_LENGTH = HASH_BYTES * 2;   // as hex text

    static std::string hash(const std::string& salt, const std::string& password) {
        unsigned char result[HASH_BYTES];
        unsigned long long* memory = new unsigned long long[MEMORY_BLOCKS * 128];   // 128 * 8 = 1024 bytes a block
        crypto_argon2_config config = { CRYPTO_ARGON2_ID, MEMORY_BLOCKS, PASSES, 1 };
        crypto_argon2_inputs inputs = { reinterpret_cast<const unsigned char*>(password.data()),
                                        reinterpret_cast<const unsigned char*>(salt.data()),
                                        (unsigned int)password.length(), (unsigned int)salt.length() };
        crypto_argon2(result, HASH_BYTES, memory, config, inputs, crypto_argon2_no_extras);
        delete[] memory;
        return toHex(result, HASH_BYTES);
    }

    static bool matches(const std::string& salt, const std::string& password, const std::string& storedHash) {
        if (storedHash.empty()) return false;   // the bot: no password opens it
        if (isOld(storedHash)) return fromOldNumber(oldNumber(salt, password)) == storedHash;
        return hash(salt, password) == storedHash;
    }

    static bool isOld(const std::string& storedHash) { return storedHash.compare(0, 5, "djb2$") == 0; }
    static std::string fromOldNumber(unsigned long long number) { return "djb2$" + std::to_string(number); }

    // 16 random bytes from the operating system, as 32 hex characters.
    static std::string makeSalt() {
        std::random_device source;
        unsigned char bytes[SALT_BYTES];
        for (int i = 0; i < SALT_BYTES; i++) bytes[i] = (unsigned char)(source() % 256);
        return toHex(bytes, SALT_BYTES);
    }
};

#endif
