#ifndef AUTHERRORFORMATTER_H
#define AUTHERRORFORMATTER_H

#include <string>
#include <memory>
#include "Poco/JSON/Object.h"
#include "Poco/DateTime.h"

/**
 * AuthErrorFormatter class
 * 
 * Provides utility methods for formatting authentication errors as JSON responses.
 * Ensures consistent error response format across the authentication system with
 * appropriate security considerations (generic messages for credential failures,
 * specific details for locked accounts and rate limiting).
 * 
 * Requirements: 12.1, 12.3, 12.4
 */
class AuthErrorFormatter {
public:
    /**
     * Format a generic authentication error as JSON
     * 
     * Used for credential validation failures where we don't want to reveal
     * whether the username or password was incorrect.
     * 
     * @param errorCode Error code (e.g., "invalid_credentials")
     * @param errorMessage Generic error message
     * @return JSON object with error details
     * 
     * Requirements: 12.1
     */
    static Poco::JSON::Object formatError(const std::string& errorCode, 
                                          const std::string& errorMessage);
    
    /**
     * Format an account locked error as JSON
     * 
     * Includes specific details about when the account will be unlocked.
     * 
     * @param lockedUntil DateTime when the account will be unlocked
     * @return JSON object with error details including locked_until timestamp
     * 
     * Requirements: 12.3
     */
    static Poco::JSON::Object formatAccountLockedError(const Poco::DateTime& lockedUntil);
    
    /**
     * Format an account disabled error as JSON
     * 
     * Provides specific message that the account is disabled.
     * 
     * @return JSON object with error details
     * 
     * Requirements: 12.3
     */
    static Poco::JSON::Object formatAccountDisabledError();
    
    /**
     * Format a rate limit exceeded error as JSON
     * 
     * Includes the retry-after time in seconds to inform the client
     * when they can attempt login again.
     * 
     * @param retryAfterSeconds Number of seconds until next attempt is allowed
     * @return JSON object with error details including retry_after
     * 
     * Requirements: 12.4
     */
    static Poco::JSON::Object formatRateLimitError(int retryAfterSeconds);
    
    /**
     * Format a CSRF token mismatch error as JSON
     * 
     * @return JSON object with error details
     */
    static Poco::JSON::Object formatCSRFError();
    
    /**
     * Format a generic invalid credentials error as JSON
     * 
     * Returns a generic message that doesn't reveal whether username
     * or password was incorrect.
     * 
     * @return JSON object with error details
     * 
     * Requirements: 12.1
     */
    static Poco::JSON::Object formatInvalidCredentialsError();
    
    /**
     * Get HTTP status code for an error code
     * 
     * Maps error codes to appropriate HTTP status codes.
     * 
     * @param errorCode Error code string
     * @return HTTP status code
     */
    static int getStatusCodeForError(const std::string& errorCode);

private:
    /**
     * Create base error response structure
     * 
     * @param errorCode Error code
     * @param errorMessage Error message
     * @return JSON object with success=false and error details
     */
    static Poco::JSON::Object createErrorResponse(const std::string& errorCode,
                                                   const std::string& errorMessage);
};

#endif // AUTHERRORFORMATTER_H
