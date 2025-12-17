# AuthErrorFormatter Quick Reference

## Purpose
Format authentication errors as JSON with consistent structure and appropriate security considerations.

## Requirements
- 12.1: Generic messages for credential failures
- 12.3: Specific details for locked/disabled accounts
- 12.4: Rate limit information with retry time

## Quick Methods

```cpp
#include "AuthErrorFormatter.h"

// Invalid credentials (generic message)
auto json = AuthErrorFormatter::formatInvalidCredentialsError();

// Account locked (with unlock time)
auto json = AuthErrorFormatter::formatAccountLockedError(lockedUntil);

// Account disabled
auto json = AuthErrorFormatter::formatAccountDisabledError();

// Rate limit (with retry seconds)
auto json = AuthErrorFormatter::formatRateLimitError(900);

// CSRF token mismatch
auto json = AuthErrorFormatter::formatCSRFError();

// Generic error
auto json = AuthErrorFormatter::formatError("code", "message");

// Get HTTP status code
int status = AuthErrorFormatter::getStatusCodeForError("invalid_credentials");
```

## JSON Structure

```json
{
    "success": false,
    "error": {
        "code": "error_code",
        "message": "Human-readable message",
        "locked_until": "2024-12-17T10:30:00Z",  // Optional: account_locked
        "retry_after": 900                        // Optional: rate_limit_exceeded
    }
}
```

## Status Codes

| Error Code | Status | Description |
|------------|--------|-------------|
| `invalid_credentials` | 401 | Invalid username/password |
| `account_locked` | 403 | Account temporarily locked |
| `account_disabled` | 403 | Account disabled |
| `csrf_token_mismatch` | 403 | CSRF validation failed |
| `rate_limit_exceeded` | 429 | Too many attempts |

## Security Notes

✅ **DO**: Use generic messages for credential failures  
❌ **DON'T**: Reveal if username or password was wrong  
✅ **DO**: Include specific details for account state  
✅ **DO**: Include retry time for rate limits  

## Example Usage

```cpp
try {
    // Authentication logic
} catch (const InvalidCredentialsException& e) {
    auto json = AuthErrorFormatter::formatInvalidCredentialsError();
    response.setStatus(401);
    response.sendJson(json);
} catch (const AccountLockedException& e) {
    auto json = AuthErrorFormatter::formatAccountLockedError(e.getLockedUntil());
    response.setStatus(403);
    response.sendJson(json);
}
```
