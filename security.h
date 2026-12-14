
#pragma once

#include "models.h"
#include <random>
#include <sstream>
#include <functional>


namespace Store {

    using namespace std;

    class PasswordHasher {
    private:
        static string generateSalt() {
            static const string symbols =
                "0123456789abcdef";

            random_device rd;
            string salt;

            for (int i = 0; i < 16; ++i)
                salt += symbols[rd() % symbols.size()];

            return salt;
        }

        static string calculateHash(const string& value) {
            hash<string> hasher;

            size_t result = hasher(value);

            stringstream stream;
            stream << hex << result;

            return stream.str();
        }

    public:
        static string create(const string& password) {
            string salt = generateSalt();

            return salt + "$" +
                calculateHash(salt + password);
        }

        static bool verify(
            const string& password,
            const string& storedHash
        ) {
            size_t separator = storedHash.find('$');

            if (separator == string::npos)
                return false;

            string salt = storedHash.substr(0, separator);
            string originalHash = storedHash.substr(separator + 1);

            return calculateHash(salt + password) == originalHash;
        }
    };

} 