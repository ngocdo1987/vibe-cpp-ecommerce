# CSRFProtection Usage Guide

## Overview

The `CSRFProtection` class provides protection against Cross-Site Request Forgery (CSRF) attacks by generating and validating unique tokens for each session. It has been enhanced to support authentication requirements with two storage modes and constant-time comparison.

## Features

### 1. Unique Token Generation (Requirements 8.1, 8.2)
- Generates cryptographically secure random tokens using SHA-256
- Each session gets a unique token
- Tokens are 64 characters long (SHA-256 hex)

### 2. Constant-Time Comparison (Requirements 8.3, 8.5)
- Uses constant-time comparison to prevent timing attacks
- Validation takes the same time regardless of where differences occur
- Protects against side-channel attacks

### 3. Dual Storage Modes
- **Internal Storage**: Stores tokens in internal map (default, backward compatible)
- **Session Storage**: Stores tokens directly in SessionManager with configurable key

## Usage

### Basic Usage (Internal Storage)

```cpp
#include "CSRFProtection.h"

// Create CSRF protection instance
CSRFProtection csrf;

// Generate token for a session
std::string sessionId = "session123";
std::string token = csrf.generateToken(sessionId);

// Validate token
bool isValid = csrf.validateToken(sessionId, token);

// Get stored token
std::string storedToken = csrf.getToken(sessionId);

// Remove token when session ends
csrf.removeToken(sessionId);
```

### Session-Based Storage (Recommended for Authentication)

```cpp
#include "CSRFProtection.h"
#include "SessionManager.h"

// Create session manager
auto storage = std::make_shared<FileSessionStorage>("./sessions");
auto sessionManager = std::make_shared<SessionManager>(storage, 3600);

// Create CSRF protection with session storage
auto csrf = std::make_shared<CSRFProtection>(sessionManager, "csrf_token");

// Start a session
std::string sessionId = sessionManager->start();

// Generate token (stored in session automatically)
std::string token = csrf->generateToken(sessionId);

// Validate token (retrieved from session automatically)
bool isValid = csrf->validateToken(sessionId, token);

// Token is automatically stored in session with key "csrf_token"
Poco::Dynamic::Var storedToken = sessionManager->get(sessionId, "csrf_token");
```

### Custom Session Key

```cpp
// Use custom key for storing tokens in session
auto csrf = std::make_shared<CSRFProtection>(sessionManager, "my_custom_csrf_key");

// Or change the key later
csrf->setSessionKey("another_key");

// Get current key
std::string currentKey = csrf->getSessionKey();
```

## Integration with Login Forms

### Controller Example

```cpp
class LoginController : public BaseController {
public:
    void showLoginForm() {
        // Get session ID from request
        std::string sessionId = getSessionId();
        
        // Generate CSRF token
        auto csrf = getService<CSRFProtection>("csrf");
        std::string csrfToken = csrf->generateToken(sessionId);
        
        // Pass token to view
        setViewData("csrf_token", csrfToken);
        render("login.html");
    }
    
    void processLogin() {
        // Get session ID and submitted token
        std::string sessionId = getSessionId();
        std::string submittedToken = getPostParam("csrf_token");
        
        // Validate CSRF token
        auto csrf = getService<CSRFProtection>("csrf");
        if (!csrf->validateToken(sessionId, submittedToken)) {
            throw CSRFTokenMismatchException();
        }
        
        // Process login...
    }
};
```

### HTML Form Example

```html
<form method="POST" action="/login">
    <input type="hidden" name="csrf_token" value="{{ csrf_token }}">
    
    <label for="username">Username:</label>
    <input type="text" name="username" id="username" required>
    
    <label for="password">Password:</label>
    <input type="password" name="password" id="password" required>
    
    <button type="submit">Login</button>
</form>
```

## Security Considerations

### Constant-Time Comparison
The `validateToken` method uses constant-time comparison to prevent timing attacks:

```cpp
bool CSRFProtection::constantTimeCompare(const std::string& a, const std::string& b) const {
    if (a.length() != b.length()) {
        return false;
    }
    
    // XOR all characters and accumulate the result
    unsigned char result = 0;
    for (size_t i = 0; i < a.length(); ++i) {
        result |= static_cast<unsigned char>(a[i]) ^ static_cast<unsigned char>(b[i]);
    }
    
    return result == 0;
}
```

This ensures that:
- Comparison time is independent of where differences occur
- Attackers cannot use timing information to guess tokens
- All comparisons take the same amount of time

### Token Generation
Tokens are generated using:
1. Cryptographically secure random bytes (32 bytes)
2. SHA-256 hashing for additional security
3. Hexadecimal encoding for safe transmission

### Best Practices

1. **Always validate CSRF tokens** on state-changing requests (POST, PUT, DELETE)
2. **Use session storage mode** when integrating with authentication system
3. **Generate new tokens** for each form render to prevent token reuse
4. **Store tokens securely** in session, not in cookies or local storage
5. **Use HTTPS** to prevent token interception
6. **Set appropriate session timeouts** to limit token lifetime

## Requirements Validation

This implementation satisfies the following authentication requirements:

- **Requirement 8.1**: CSRF token generation on form render
  - ✅ `generateToken()` creates unique tokens per session
  
- **Requirement 8.2**: CSRF token storage in session
  - ✅ Session storage mode stores tokens with appropriate key
  
- **Requirement 8.3**: CSRF token validation
  - ✅ `validateToken()` performs constant-time comparison
  
- **Requirement 8.5**: CSRF token validation on request
  - ✅ Constant-time comparison prevents timing attacks

## Testing

The implementation includes comprehensive tests:

### Unit Tests
- Token generation creates non-empty, unique tokens
- Token validation succeeds with correct token
- Token validation fails with incorrect token
- Constant-time comparison prevents timing attacks
- Session-based storage works correctly
- Custom session keys are supported

### Property-Based Tests
Property-based tests for CSRF protection will be implemented in tasks 5.2 and 5.3.

## Thread Safety

The `CSRFProtection` class is thread-safe:
- All public methods use mutex locks
- Internal storage is protected from concurrent access
- Session storage delegates thread safety to SessionManager

## Performance

- Token generation: O(1) - constant time
- Token validation: O(n) - linear in token length (constant-time comparison)
- Token storage: O(1) - hash map lookup or session storage
- Memory usage: Minimal - stores only token strings

## Migration from Internal to Session Storage

If you're currently using internal storage and want to migrate to session storage:

```cpp
// Old code (internal storage)
CSRFProtection csrf;
std::string token = csrf.generateToken(sessionId);

// New code (session storage)
auto csrf = std::make_shared<CSRFProtection>(sessionManager, "csrf_token");
std::string token = csrf->generateToken(sessionId);

// The API is the same, just the storage mechanism changes
```

## Troubleshooting

### Token Validation Fails
- Ensure the session ID is the same for generation and validation
- Check that the token hasn't been regenerated between form render and submission
- Verify the session hasn't expired
- Confirm the token is being transmitted correctly (check form field name)

### Session Storage Not Working
- Verify SessionManager is properly initialized
- Check that the session ID exists and is valid
- Ensure the session hasn't expired
- Verify the session key name matches between generation and validation

### Timing Attack Concerns
- The implementation uses constant-time comparison by default
- All token comparisons take the same time regardless of differences
- No additional configuration needed for timing attack protection
