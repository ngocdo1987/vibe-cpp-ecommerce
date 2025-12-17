#include "AuthErrorFormatter.h"
#include "Poco/DateTimeFormatter.h"
#include "Poco/DateTimeFormat.h"

/**
 * Format a generic authentication error as JSON
 */
Poco::JSON::Object AuthErrorFormatter::formatError(const std::string& errorCode, 
                                                    const std::string& errorMessage) {
    return createErrorResponse(errorCode, errorMessage);
}

/**
 * Format an account locked error as JSON
 * 
 * Includes the locked_until timestamp in ISO 8601 format.
 */
Poco::JSON::Object AuthErrorFormatter::formatAccountLockedError(const Poco::DateTime& lockedUntil) {
    Poco::JSON::Object response = createErrorResponse(
        "account_locked",
        "Your account has been temporarily locked. Please try again later."
    );
    
    // Add locked_until timestamp in ISO 8601 format
    std::string lockedUntilStr = Poco::DateTimeFormatter::format(
        lockedUntil,
        Poco::DateTimeFormat::ISO8601_FORMAT
    );
    
    // Get the error object and add the locked_until field
    Poco::JSON::Object::Ptr errorObj = response.getObject("error");
    if (errorObj) {
        errorObj->set("locked_until", lockedUntilStr);
    }
    
    return response;
}

/**
 * Format an account disabled error as JSON
 */
Poco::JSON::Object AuthErrorFormatter::formatAccountDisabledError() {
    return createErrorResponse(
        "account_disabled",
        "Your account has been disabled. Please contact support."
    );
}

/**
 * Format a rate limit exceeded error as JSON
 * 
 * Includes the retry_after field with seconds until next attempt.
 */
Poco::JSON::Object AuthErrorFormatter::formatRateLimitError(int retryAfterSeconds) {
    // Calculate minutes for user-friendly message
    int minutes = retryAfterSeconds / 60;
    std::string message;
    
    if (minutes > 0) {
        message = "Too many login attempts. Please try again in " + 
                  std::to_string(minutes) + " minute" + (minutes > 1 ? "s" : "") + ".";
    } else {
        message = "Too many login attempts. Please try again in " + 
                  std::to_string(retryAfterSeconds) + " second" + (retryAfterSeconds > 1 ? "s" : "") + ".";
    }
    
    Poco::JSON::Object response = createErrorResponse("rate_limit_exceeded", message);
    
    // Add retry_after field
    Poco::JSON::Object::Ptr errorObj = response.getObject("error");
    if (errorObj) {
        errorObj->set("retry_after", retryAfterSeconds);
    }
    
    return response;
}

/**
 * Format a CSRF token mismatch error as JSON
 */
Poco::JSON::Object AuthErrorFormatter::formatCSRFError() {
    return createErrorResponse(
        "csrf_token_mismatch",
        "Invalid security token. Please refresh the page and try again."
    );
}

/**
 * Format a generic invalid credentials error as JSON
 * 
 * Uses a generic message that doesn't reveal whether username or password was incorrect.
 */
Poco::JSON::Object AuthErrorFormatter::formatInvalidCredentialsError() {
    return createErrorResponse(
        "invalid_credentials",
        "Invalid username or password."
    );
}

/**
 * Get HTTP status code for an error code
 */
int AuthErrorFormatter::getStatusCodeForError(const std::string& errorCode) {
    if (errorCode == "invalid_credentials") {
        return 401; // Unauthorized
    } else if (errorCode == "account_locked" || 
               errorCode == "account_disabled" || 
               errorCode == "csrf_token_mismatch") {
        return 403; // Forbidden
    } else if (errorCode == "rate_limit_exceeded") {
        return 429; // Too Many Requests
    } else {
        return 401; // Default to Unauthorized for authentication errors
    }
}

/**
 * Create base error response structure
 */
Poco::JSON::Object AuthErrorFormatter::createErrorResponse(const std::string& errorCode,
                                                            const std::string& errorMessage) {
    Poco::JSON::Object response;
    response.set("success", false);
    
    Poco::JSON::Object errorObj;
    errorObj.set("code", errorCode);
    errorObj.set("message", errorMessage);
    
    response.set("error", errorObj);
    
    return response;
}
