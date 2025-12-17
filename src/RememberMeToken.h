#ifndef REMEMBERMETOKEN_H
#define REMEMBERMETOKEN_H

#include <string>
#include <Poco/DateTime.h>

/**
 * RememberMeToken structure
 * 
 * Represents a remember-me authentication token stored in the database.
 * Remember-me tokens allow users to remain authenticated across browser sessions
 * without requiring re-login. The token is stored as a hash for security.
 * 
 * The structure contains:
 * - Token identification (id)
 * - User association (userId)
 * - Hashed token value (tokenHash)
 * - Expiration timestamp (expiresAt)
 * - Creation timestamp (createdAt)
 * 
 * Requirements: 7.3
 */
struct RememberMeToken {
    int id;                        // Unique identifier for the token record
    int userId;                    // ID of the user this token belongs to
    std::string tokenHash;         // Hashed version of the token (never store raw token)
    Poco::DateTime expiresAt;      // Timestamp when the token expires
    Poco::DateTime createdAt;      // Timestamp when the token was created
};

#endif // REMEMBERMETOKEN_H
