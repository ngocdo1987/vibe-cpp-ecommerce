# AuthErrorFormatter Usage Guide

## Overview

The `AuthErrorFormatter` class provides utility methods for formatting authentication errors as JSON responses. It ensures consistent error response format across the authentication system with appropriate security considerations.

## Key Features

- **Generic messages for credential failures** - Doesn't reveal whether username or password was incorrect
- **Specific details for locked accounts** - Includes locked_until timestamp
- **Rate limiting information** - Includes retry_after seconds
- **Consistent JSON structure** - All errors follow the same format
- **HTTP status code mapping** - Maps error codes to appropriate HTTP status codes

## Requirements

- Requirements: 12.1, 12.3, 12.4

## Basic Usage

### Format Invalid Credentials Error

```cpp
#include "AuthErrorFormatter.h"

// Generic error that doesn't reveal if username or password was wrong
auto errorJson = AuthErrorFormatter::formatInvalidCredentialsError();

// Result:
// {
//     "success": false,
//     "error": {
//         "code": "invalid_credentials",
//         "message": "Invalid username or password."
//     }
// }
```

### Format Account Locked Error

```cpp
#include "AuthErrorFormatter.h"
#include "Poco/DateTime.h"

// Account locked until specific time
Poco::DateTime lockedUntil(2024, 12, 17, 10, 30, 0);
auto errorJson = AuthErrorFormatter::formatAccountLockedError(lockedUntil);

// Result:
// {
//     "success": false,
//     "error": {
//         "code": "account_locked",
//         "message": "Your account has been temporarily locked. Please try again later.",
//         "locked_until": "2024-12-17T10:30:00Z"
//     }
// }
```

### Format Rate Limit Error

```cpp
#include "AuthErrorFormatter.h"

// Rate limit with retry after 15 minutes (900 seconds)
auto errorJson = AuthErrorFormatter::formatRateLimitError(900);

// Result:
// {
//     "success": false,
//     "error": {
//         "code": "rate_limit_exceeded",
//         "message": "Too many login attempts. Please try again in 15 minutes.",
//         "retry_after": 900
//     }
// }
```

### Format Account Disabled Error

```cpp
#include "AuthErrorFormatter.h"

auto errorJson = AuthErrorFormatter::formatAccountDisabledError();

// Result:
// {
//     "success": false,
//     "error": {
//         "code": "account_disabled",
//         "message": "Your account has been disabled. Please contact support."
//     }
// }
```

### Format CSRF Error

```cpp
#include "AuthErrorFormatter.h"

auto errorJson = AuthErrorFormatter::formatCSRFError();

// Result:
// {
//     "success": false,
//     "error": {
//         "code": "csrf_token_mismatch",
//         "message": "Invalid security token. Please refresh the page and try again."
//     }
// }
```

### Format Generic Error

```cpp
#include "AuthErrorFormatter.h"

auto errorJson = AuthErrorFormatter::formatError("custom_error", "Custom error message");

// Result:
// {
//     "success": false,
//     "error": {
//         "code": "custom_error",
//         "message": "Custom error message"
//     }
// }
```

## Integration with Controllers

### Example: LoginController

```cpp
#include "LoginController.h"
#include "AuthErrorFormatter.h"

void LoginController::processLogin(const std::map<std::string, std::string>& params) {
    try {
        // ... authentication logic ...
        
        if (!result.success) {
            // Format error based on error code
            Poco::JSON::Object errorJson;
            
            if (result.errorCode == "invalid_credentials") {
                errorJson = AuthErrorFormatter::formatInvalidCredentialsError();
            } else if (result.errorCode == "account_locked") {
                // Assuming we have lockedUntil from the exception
                errorJson = AuthErrorFormatter::formatAccountLockedError(lockedUntil);
            } else if (result.errorCode == "rate_limit_exceeded") {
                // Assuming we have retryAfter from the exception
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
            
            // Send JSON response
            _response->sendJson(errorJson);
        }
        
    } catch (const AccountLockedException& e) {
        auto errorJson = AuthErrorFormatter::formatAccountLockedError(e.getLockedUntil());
        _response->setStatus(403);
        _response->sendJson(errorJson);
        
    } catch (const RateLimitExceededException& e) {
        auto errorJson = AuthErrorFormatter::formatRateLimitError(e.getRetryAfter());
        _response->setStatus(429);
        _response->sendJson(errorJson);
        
    } catch (const AccountDisabledException& e) {
        auto errorJson = AuthErrorFormatter::formatAccountDisabledError();
        _response->setStatus(403);
        _response->sendJson(errorJson);
        
    } catch (const InvalidCredentialsException& e) {
        auto errorJson = AuthErrorFormatter::formatInvalidCredentialsError();
        _response->setStatus(401);
        _response->sendJson(errorJson);
        
    } catch (const CSRFTokenMismatchException& e) {
        auto errorJson = AuthErrorFormatter::formatCSRFError();
        _response->setStatus(403);
        _response->sendJson(errorJson);
    }
}
```

## HTTP Status Code Mapping

The `getStatusCodeForError()` method maps error codes to HTTP status codes:

| Error Code | HTTP Status | Description |
|------------|-------------|-------------|
| `invalid_credentials` | 401 | Unauthorized - Invalid username or password |
| `account_locked` | 403 | Forbidden - Account is temporarily locked |
| `account_disabled` | 403 | Forbidden - Account is disabled |
| `csrf_token_mismatch` | 403 | Forbidden - CSRF token validation failed |
| `rate_limit_exceeded` | 429 | Too Many Requests - Rate limit exceeded |
| (default) | 401 | Unauthorized - Default for unknown errors |

## Security Considerations

### Generic Messages for Credential Failures (Requirement 12.1)

The formatter ensures that credential validation failures use generic messages that don't reveal whether the username or password was incorrect. This prevents attackers from enumerating valid usernames.

```cpp
// ✅ GOOD - Generic message
auto error = AuthErrorFormatter::formatInvalidCredentialsError();
// Message: "Invalid username or password."

// ❌ BAD - Don't do this
// Message: "Username not found" or "Password incorrect"
```

### Specific Details for Account State (Requirement 12.3)

For locked or disabled accounts, the formatter provides specific error messages because:
1. The user needs to know why they can't log in
2. This information doesn't help attackers enumerate accounts
3. It improves user experience

```cpp
// Account locked - includes when it will be unlocked
auto error = AuthErrorFormatter::formatAccountLockedError(lockedUntil);

// Account disabled - tells user to contact support
auto error = AuthErrorFormatter::formatAccountDisabledError();
```

### Rate Limiting Information (Requirement 12.4)

Rate limit errors include the retry-after time to inform clients when they can attempt login again:

```cpp
auto error = AuthErrorFormatter::formatRateLimitError(900); // 15 minutes
// Includes: "retry_after": 900
```

## Error Response Structure

All error responses follow this consistent structure:

```json
{
    "success": false,
    "error": {
        "code": "error_code",
        "message": "Human-readable error message",
        // Optional additional fields based on error type
        "locked_until": "2024-12-17T10:30:00Z",  // For account_locked
        "retry_after": 900                        // For rate_limit_exceeded
    }
}
```

## Best Practices

1. **Always use the formatter** - Don't create error responses manually
2. **Set appropriate HTTP status codes** - Use `getStatusCodeForError()` to get the correct status
3. **Log detailed errors** - While client gets generic messages, log detailed information for debugging
4. **Handle exceptions** - Catch specific authentication exceptions and format them appropriately
5. **Test error responses** - Ensure all error paths return properly formatted JSON

## Example: Complete Error Handling

```cpp
void handleAuthenticationError(Response& response, const std::string& errorCode, 
                               const std::string& errorMessage,
                               const Poco::DateTime* lockedUntil = nullptr,
                               int retryAfter = 0) {
    Poco::JSON::Object errorJson;
    
    if (errorCode == "invalid_credentials") {
        errorJson = AuthErrorFormatter::formatInvalidCredentialsError();
    } else if (errorCode == "account_locked" && lockedUntil) {
        errorJson = AuthErrorFormatter::formatAccountLockedError(*lockedUntil);
    } else if (errorCode == "rate_limit_exceeded" && retryAfter > 0) {
        errorJson = AuthErrorFormatter::formatRateLimitError(retryAfter);
    } else if (errorCode == "account_disabled") {
        errorJson = AuthErrorFormatter::formatAccountDisabledError();
    } else if (errorCode == "csrf_token_mismatch") {
        errorJson = AuthErrorFormatter::formatCSRFError();
    } else {
        errorJson = AuthErrorFormatter::formatError(errorCode, errorMessage);
    }
    
    int statusCode = AuthErrorFormatter::getStatusCodeForError(errorCode);
    response.setStatus(statusCode);
    response.sendJson(errorJson);
}
```

## Related Components

- `FrameworkException.h` - Authentication exception classes
- `LoginController` - Uses formatter for login error responses
- `AuthenticationService` - Returns error codes that can be formatted
- `Response` - Provides `sendJson()` method for sending formatted errors
