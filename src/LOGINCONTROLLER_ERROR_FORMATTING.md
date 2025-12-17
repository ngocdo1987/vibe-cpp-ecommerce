# LoginController Error Formatting Integration

## Overview

This document shows how to integrate the `AuthErrorFormatter` into the `LoginController` to provide consistent, secure error responses.

## Current Implementation

The `LoginController::processLogin()` method currently has inline error formatting logic. This can be refactored to use the `AuthErrorFormatter` for consistency.

## Recommended Integration

### Option 1: Direct Formatting in processLogin

```cpp
void LoginController::processLogin(const std::map<std::string, std::string>& params) {
    try {
        // ... existing authentication logic ...
        
        if (!result.success) {
            // Format error using AuthErrorFormatter
            Poco::JSON::Object errorJson;
            
            if (result.errorCode == "invalid_credentials") {
                errorJson = AuthErrorFormatter::formatInvalidCredentialsError();
            } else if (result.errorCode == "account_locked") {
                // Note: Would need to get lockedUntil from somewhere
                errorJson = AuthErrorFormatter::formatAccountLockedError(lockedUntil);
            } else if (result.errorCode == "rate_limit_exceeded") {
                // Note: Would need to get retryAfter from somewhere
                errorJson = AuthErrorFormatter::formatRateLimitError(retryAfter);
            } else if (result.errorCode == "account_disabled") {
                errorJson = AuthErrorFormatter::formatAccountDisabledError();
            } else if (result.errorCode == "csrf_token_mismatch") {
                errorJson = AuthErrorFormatter::formatCSRFError();
            } else {
                errorJson = AuthErrorFormatter::formatError(result.errorCode, result.errorMessage);
            }
            
            // Set appropriate HTTP status code
            int statusCode = AuthErrorFormatter::getStatusCodeForError(result.errorCode);
            _response->setStatus(statusCode);
            
            if (wantsJson) {
                _response->sendJson(errorJson);
            } else {
                // For HTML responses, extract message and store in session
                auto errorObj = errorJson.getObject("error");
                if (errorObj) {
                    std::string message = errorObj->getValue<std::string>("message");
                    sessionMgr.set(sessionId, "login_error", message);
                }
                redirect("/login", 302);
            }
        }
        
    } catch (const AccountLockedException& e) {
        handleAuthException(e, wantsJson);
    } catch (const RateLimitExceededException& e) {
        handleAuthException(e, wantsJson);
    } catch (const AccountDisabledException& e) {
        handleAuthException(e, wantsJson);
    } catch (const InvalidCredentialsException& e) {
        handleAuthException(e, wantsJson);
    } catch (const CSRFTokenMismatchException& e) {
        handleAuthException(e, wantsJson);
    }
}
```

### Option 2: Helper Method for Exception Handling

Add a private helper method to handle authentication exceptions:

```cpp
// In LoginController.h
private:
    void handleAuthException(const AuthenticationException& e, bool wantsJson);

// In LoginController.cpp
void LoginController::handleAuthException(const AuthenticationException& e, bool wantsJson) {
    Poco::JSON::Object errorJson;
    
    // Try to cast to specific exception types
    if (auto* locked = dynamic_cast<const AccountLockedException*>(&e)) {
        errorJson = AuthErrorFormatter::formatAccountLockedError(locked->getLockedUntil());
    } else if (auto* rateLimit = dynamic_cast<const RateLimitExceededException*>(&e)) {
        errorJson = AuthErrorFormatter::formatRateLimitError(rateLimit->getRetryAfter());
    } else if (dynamic_cast<const AccountDisabledException*>(&e)) {
        errorJson = AuthErrorFormatter::formatAccountDisabledError();
    } else if (dynamic_cast<const InvalidCredentialsException*>(&e)) {
        errorJson = AuthErrorFormatter::formatInvalidCredentialsError();
    } else if (dynamic_cast<const CSRFTokenMismatchException*>(&e)) {
        errorJson = AuthErrorFormatter::formatCSRFError();
    } else {
        errorJson = AuthErrorFormatter::formatError("authentication_error", e.what());
    }
    
    // Set status code
    _response->setStatus(e.statusCode());
    
    if (wantsJson) {
        _response->sendJson(errorJson);
    } else {
        // Extract message for HTML response
        auto errorObj = errorJson.getObject("error");
        if (errorObj) {
            std::string message = errorObj->getValue<std::string>("message");
            auto& sessionMgr = session();
            sessionMgr.set(sessionMgr.getId(), "login_error", message);
        }
        redirect("/login", 302);
    }
}
```

## Benefits of Using AuthErrorFormatter

1. **Consistency** - All authentication errors follow the same JSON structure
2. **Security** - Generic messages for credential failures (Requirement 12.1)
3. **User Experience** - Specific details for locked accounts and rate limiting (Requirements 12.3, 12.4)
4. **Maintainability** - Error formatting logic is centralized
5. **Testability** - Error formatting can be tested independently

## Migration Path

To migrate existing code:

1. Add `#include "AuthErrorFormatter.h"` to LoginController.cpp
2. Replace inline JSON construction with AuthErrorFormatter calls
3. Use `getStatusCodeForError()` for consistent status codes
4. Test all error paths to ensure proper formatting

## Example: Before and After

### Before (Inline Formatting)

```cpp
if (!result.success) {
    if (wantsJson) {
        Poco::JSON::Object jsonResponse;
        jsonResponse.set("success", false);
        
        Poco::JSON::Object errorObj;
        errorObj.set("code", result.errorCode);
        errorObj.set("message", result.errorMessage);
        jsonResponse.set("error", errorObj);
        
        if (result.errorCode == "rate_limit_exceeded") {
            _response->setStatus(429);
        } else if (result.errorCode == "account_locked") {
            _response->setStatus(403);
        } else {
            _response->setStatus(401);
        }
        
        json(jsonResponse);
    }
}
```

### After (Using AuthErrorFormatter)

```cpp
if (!result.success) {
    if (wantsJson) {
        Poco::JSON::Object errorJson = AuthErrorFormatter::formatError(
            result.errorCode, 
            result.errorMessage
        );
        
        int statusCode = AuthErrorFormatter::getStatusCodeForError(result.errorCode);
        _response->setStatus(statusCode);
        
        json(errorJson);
    }
}
```

## Testing

Ensure tests cover:

1. Invalid credentials return generic message
2. Account locked includes locked_until timestamp
3. Rate limit includes retry_after seconds
4. Account disabled has specific message
5. CSRF errors are properly formatted
6. HTTP status codes are correct for each error type

See `tests/AuthErrorFormatterTest.cpp` for comprehensive test examples.
