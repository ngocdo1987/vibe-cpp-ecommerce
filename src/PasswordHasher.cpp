#include "PasswordHasher.h"
#include <Poco/Random.h>
#include <Poco/DigestEngine.h>
#include <Poco/PBKDF2Engine.h>
#include <Poco/HMACEngine.h>
#include <Poco/SHA2Engine.h>
#include <Poco/Base64Encoder.h>
#include <Poco/Base64Decoder.h>
#include <sstream>
#include <stdexcept>

namespace PocoWebFramework {

PasswordHasher::PasswordHasher(Algorithm algo, int cost)
    : _algorithm(algo), _cost(cost) {
    // Validate cost factor
    if (_algorithm == Algorithm::BCRYPT) {
        if (_cost < 4 || _cost > 31) {
            throw std::invalid_argument("BCRYPT cost must be between 4 and 31");
        }
    } else if (_algorithm == Algorithm::ARGON2) {
        if (_cost < 1) {
            throw std::invalid_argument("ARGON2 cost must be at least 1");
        }
    }
}

std::string PasswordHasher::hash(const std::string& password) {
    // Generate a unique salt for this password
    std::string salt = generateSalt();
    
    // Calculate iterations based on cost factor
    // For BCRYPT-like behavior: 2^cost iterations
    int iterations = 1 << _cost;  // 2^cost
    
    // Hash the password with the salt
    std::string hashValue = hashWithSalt(password, salt, iterations);
    
    // Format: $algorithm$cost$salt$hash
    std::ostringstream oss;
    if (_algorithm == Algorithm::BCRYPT) {
        oss << "$bcrypt$";
    } else {
        oss << "$argon2$";
    }
    oss << _cost << "$" << base64Encode(salt) << "$" << base64Encode(hashValue);
    
    return oss.str();
}

bool PasswordHasher::verify(const std::string& password, const std::string& hash) {
    // Parse the hash string
    std::string algo, salt, storedHash;
    int cost;
    
    if (!parseHash(hash, algo, cost, salt, storedHash)) {
        return false;
    }
    
    // Calculate iterations
    int iterations = 1 << cost;
    
    // Hash the provided password with the same salt and iterations
    std::string computedHash = hashWithSalt(password, salt, iterations);
    
    // Use constant-time comparison
    return constantTimeCompare(computedHash, storedHash);
}

bool PasswordHasher::needsRehash(const std::string& hash) {
    // Parse the hash string
    std::string algo, salt, storedHash;
    int cost;
    
    if (!parseHash(hash, algo, cost, salt, storedHash)) {
        return true;  // Invalid hash format, needs rehashing
    }
    
    // Check if algorithm matches
    std::string currentAlgo = (_algorithm == Algorithm::BCRYPT) ? "bcrypt" : "argon2";
    if (algo != currentAlgo) {
        return true;
    }
    
    // Check if cost factor matches
    if (cost != _cost) {
        return true;
    }
    
    return false;
}

std::string PasswordHasher::generateSalt() {
    // Generate 16 bytes of random data for salt
    Poco::Random random;
    random.seed();
    
    std::vector<unsigned char> saltBytes;
    saltBytes.reserve(16);
    
    for (int i = 0; i < 16; ++i) {
        saltBytes.push_back(static_cast<unsigned char>(random.next(256)));
    }
    
    return std::string(saltBytes.begin(), saltBytes.end());
}

bool PasswordHasher::constantTimeCompare(const std::string& a, const std::string& b) {
    // If lengths differ, still compare to prevent timing leaks
    size_t minLen = std::min(a.length(), b.length());
    size_t maxLen = std::max(a.length(), b.length());
    
    bool equal = (a.length() == b.length());
    
    // Compare all bytes, even if we already know they're different
    for (size_t i = 0; i < maxLen; ++i) {
        unsigned char byteA = (i < a.length()) ? a[i] : 0;
        unsigned char byteB = (i < b.length()) ? b[i] : 0;
        
        if (byteA != byteB) {
            equal = false;
        }
    }
    
    return equal;
}

std::string PasswordHasher::hashWithSalt(const std::string& password, 
                                         const std::string& salt, 
                                         int iterations) {
    // Use PBKDF2 with HMAC-SHA256
    // This provides similar security properties to bcrypt
    Poco::PBKDF2Engine<Poco::HMACEngine<Poco::SHA2Engine256>> pbkdf2(salt, iterations);
    
    pbkdf2.update(password);
    
    const Poco::DigestEngine::Digest& digest = pbkdf2.digest();
    
    return std::string(digest.begin(), digest.end());
}

std::string PasswordHasher::base64Encode(const std::string& data) {
    std::ostringstream oss;
    Poco::Base64Encoder encoder(oss);
    encoder.rdbuf()->setLineLength(0);  // No line breaks
    encoder << data;
    encoder.close();
    return oss.str();
}

std::string PasswordHasher::base64Decode(const std::string& encoded) {
    std::istringstream iss(encoded);
    std::ostringstream oss;
    Poco::Base64Decoder decoder(iss);
    
    char ch;
    while (decoder.get(ch)) {
        oss.put(ch);
    }
    
    return oss.str();
}

bool PasswordHasher::parseHash(const std::string& hash, std::string& outAlgo, 
                               int& outCost, std::string& outSalt, std::string& outHash) {
    // Expected format: $algorithm$cost$salt$hash
    if (hash.empty() || hash[0] != '$') {
        return false;
    }
    
    size_t pos1 = hash.find('$', 1);
    if (pos1 == std::string::npos) return false;
    
    size_t pos2 = hash.find('$', pos1 + 1);
    if (pos2 == std::string::npos) return false;
    
    size_t pos3 = hash.find('$', pos2 + 1);
    if (pos3 == std::string::npos) return false;
    
    // Extract components
    outAlgo = hash.substr(1, pos1 - 1);
    
    std::string costStr = hash.substr(pos1 + 1, pos2 - pos1 - 1);
    try {
        outCost = std::stoi(costStr);
    } catch (...) {
        return false;
    }
    
    std::string saltEncoded = hash.substr(pos2 + 1, pos3 - pos2 - 1);
    std::string hashEncoded = hash.substr(pos3 + 1);
    
    try {
        outSalt = base64Decode(saltEncoded);
        outHash = base64Decode(hashEncoded);
    } catch (...) {
        return false;
    }
    
    return true;
}

} // namespace PocoWebFramework
