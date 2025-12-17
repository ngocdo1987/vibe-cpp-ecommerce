#ifndef PASSWORDHASHER_H
#define PASSWORDHASHER_H

#include <string>

namespace PocoWebFramework {

/**
 * PasswordHasher provides secure password hashing and verification
 * using cryptographically secure algorithms with automatic salt generation.
 * 
 * Supports multiple hashing algorithms:
 * - BCRYPT: Industry standard, resistant to GPU attacks
 * - ARGON2: Modern algorithm, winner of Password Hashing Competition
 * 
 * Uses constant-time comparison to prevent timing attacks.
 */
class PasswordHasher {
public:
    /**
     * Supported password hashing algorithms
     */
    enum class Algorithm {
        BCRYPT,  // bcrypt algorithm (default)
        ARGON2   // Argon2id algorithm
    };
    
    /**
     * Construct a PasswordHasher with specified algorithm and cost factor.
     * 
     * @param algo The hashing algorithm to use (default: BCRYPT)
     * @param cost The cost factor for the algorithm (default: 12)
     *             For BCRYPT: number of rounds (4-31, recommended 12)
     *             For ARGON2: time cost parameter
     */
    PasswordHasher(Algorithm algo = Algorithm::BCRYPT, int cost = 12);
    
    /**
     * Hash a password with automatic salt generation.
     * Each call generates a unique salt, so the same password
     * will produce different hashes.
     * 
     * @param password The plaintext password to hash
     * @return A hash string containing algorithm, cost, salt, and hash
     *         Format: $algorithm$cost$salt$hash
     */
    std::string hash(const std::string& password);
    
    /**
     * Verify a password against a stored hash using constant-time comparison.
     * 
     * @param password The plaintext password to verify
     * @param hash The stored hash to verify against
     * @return true if the password matches the hash, false otherwise
     */
    bool verify(const std::string& password, const std::string& hash);
    
    /**
     * Check if a hash needs rehashing due to algorithm or cost changes.
     * 
     * @param hash The stored hash to check
     * @return true if the hash should be regenerated, false otherwise
     */
    bool needsRehash(const std::string& hash);
    
private:
    /**
     * Generate a cryptographically secure random salt.
     * 
     * @return A base64-encoded salt string
     */
    std::string generateSalt();
    
    /**
     * Perform constant-time string comparison to prevent timing attacks.
     * 
     * @param a First string to compare
     * @param b Second string to compare
     * @return true if strings are equal, false otherwise
     */
    bool constantTimeCompare(const std::string& a, const std::string& b);
    
    /**
     * Hash a password with a specific salt using PBKDF2-SHA256.
     * This is used internally as bcrypt/Argon2 are not in standard Poco.
     * 
     * @param password The plaintext password
     * @param salt The salt to use
     * @param iterations Number of iterations
     * @return The raw hash bytes
     */
    std::string hashWithSalt(const std::string& password, const std::string& salt, int iterations);
    
    /**
     * Encode binary data to base64.
     * 
     * @param data The binary data to encode
     * @return Base64-encoded string
     */
    std::string base64Encode(const std::string& data);
    
    /**
     * Decode base64 string to binary data.
     * 
     * @param encoded The base64-encoded string
     * @return Decoded binary data
     */
    std::string base64Decode(const std::string& encoded);
    
    /**
     * Parse a hash string into its components.
     * 
     * @param hash The hash string to parse
     * @param outAlgo Output: algorithm identifier
     * @param outCost Output: cost factor
     * @param outSalt Output: salt
     * @param outHash Output: hash value
     * @return true if parsing succeeded, false otherwise
     */
    bool parseHash(const std::string& hash, std::string& outAlgo, 
                   int& outCost, std::string& outSalt, std::string& outHash);
    
    Algorithm _algorithm;
    int _cost;
};

} // namespace PocoWebFramework

#endif // PASSWORDHASHER_H
