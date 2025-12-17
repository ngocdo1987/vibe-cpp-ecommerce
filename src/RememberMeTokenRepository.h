#ifndef REMEMBERMETOKENREPOSITORY_H
#define REMEMBERMETOKENREPOSITORY_H

#include "DatabaseConnection.h"
#include "RememberMeToken.h"
#include "PasswordHasher.h"
#include <memory>
#include <string>
#include <optional>

namespace PocoWebFramework {

/**
 * RememberMeTokenRepository class
 * 
 * Manages persistence and verification of remember-me authentication tokens.
 * Tokens are generated as cryptographically secure random values and stored
 * as hashes in the database for security.
 * 
 * Key security features:
 * - Tokens are hashed before storage (never store raw tokens)
 * - Tokens are rotated on each use to prevent token theft
 * - Expired tokens are automatically cleaned up
 * - Uses PasswordHasher for secure token hashing
 * 
 * Requirements: 7.1, 7.2, 7.3, 7.4, 7.5, 7.6
 */
class RememberMeTokenRepository {
public:
    /**
     * Constructor
     * 
     * @param db Shared pointer to DatabaseConnection for database operations
     * @param hasher Shared pointer to PasswordHasher for token hashing
     */
    RememberMeTokenRepository(std::shared_ptr<DatabaseConnection> db,
                             std::shared_ptr<PasswordHasher> hasher);
    
    /**
     * Generate and store a new remember-me token for a user.
     * 
     * The token is generated using cryptographically secure random data,
     * hashed using PasswordHasher, and stored in the database with an
     * expiration timestamp.
     * 
     * @param userId User's unique identifier
     * @param lifetimeSeconds Token lifetime in seconds (default: 2592000 = 30 days)
     * @return Raw token string to be sent to the client as a cookie
     * 
     * Requirements: 7.1, 7.2, 7.3
     */
    std::string createToken(int userId, int lifetimeSeconds = 2592000);
    
    /**
     * Verify a remember-me token and return the associated user ID.
     * 
     * This method checks the raw token against all stored token hashes
     * for validity and expiration. If valid, returns the user ID.
     * 
     * @param rawToken The raw token string from the client cookie
     * @return Optional containing user ID if token is valid, empty otherwise
     * 
     * Requirements: 7.5
     */
    std::optional<int> verifyToken(const std::string& rawToken);
    
    /**
     * Rotate a remember-me token (invalidate old, create new).
     * 
     * Token rotation is a security measure that prevents token theft.
     * When a token is used, it is invalidated and a new token is generated.
     * This ensures that if a token is stolen, it becomes invalid after
     * the legitimate user's next use.
     * 
     * @param oldToken The raw token to invalidate
     * @return New raw token string to be sent to the client, or empty string if old token invalid
     * 
     * Requirements: 7.6
     */
    std::string rotateToken(const std::string& oldToken);
    
    /**
     * Invalidate all remember-me tokens for a specific user.
     * 
     * This is used when:
     * - User changes password
     * - User explicitly logs out from all devices
     * - Account state changes (disabled, locked)
     * 
     * @param userId User's unique identifier
     * 
     * Requirements: 7.4
     */
    void invalidateUserTokens(int userId);
    
    /**
     * Invalidate a specific remember-me token.
     * 
     * This is used during logout to invalidate the current token.
     * 
     * @param rawToken The raw token to invalidate
     * 
     * Requirements: 7.4
     */
    void invalidateToken(const std::string& rawToken);
    
    /**
     * Clean up expired remember-me tokens from the database.
     * 
     * This maintenance method should be called periodically to remove
     * expired tokens and keep the database clean.
     */
    void cleanupExpiredTokens();
    
private:
    /**
     * Generate a cryptographically secure random token.
     * 
     * Generates 32 bytes of random data and encodes it as a base64 string.
     * 
     * @return Random token string
     */
    std::string generateRandomToken();
    
    /**
     * Encode binary data to base64.
     * 
     * @param data The binary data to encode
     * @return Base64-encoded string
     */
    std::string base64Encode(const std::string& data);
    
    /**
     * Find a token record by verifying the raw token against stored hashes.
     * 
     * @param rawToken The raw token to search for
     * @return Optional containing RememberMeToken if found and valid, empty otherwise
     */
    std::optional<RememberMeToken> findTokenByRawValue(const std::string& rawToken);
    
    std::shared_ptr<DatabaseConnection> _db;
    std::shared_ptr<PasswordHasher> _hasher;
};

} // namespace PocoWebFramework

#endif // REMEMBERMETOKENREPOSITORY_H
