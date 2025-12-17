# UserIdentity Usage Guide

## Overview

The `UserIdentity` class represents an authenticated user in the authentication system. It is a lightweight identity object used for session storage and authentication state management, separate from the database User model.

## Purpose

- Store authenticated user information in sessions
- Track account status (active, locked, disabled)
- Manage temporary account locks with expiration timestamps
- Serialize/deserialize for session persistence

## Basic Usage

### Creating a UserIdentity

```cpp
#include "UserIdentity.h"

// Create a new identity with id, username, and email
UserIdentity identity(42, "john_doe", "john@example.com");
```

### Accessing User Information

```cpp
int userId = identity.getId();              // Returns: 42
std::string username = identity.getUsername();  // Returns: "john_doe"
std::string email = identity.getEmail();        // Returns: "john@example.com"
```

### Managing Account Status

```cpp
// Check status flags (defaults: active=true, locked=false, disabled=false)
bool isActive = identity.isActive();      // Returns: true
bool isLocked = identity.isLocked();      // Returns: false
bool isDisabled = identity.isDisabled();  // Returns: false

// Modify status flags
identity.setActive(false);    // Deactivate account
identity.setLocked(true);     // Lock account
identity.setDisabled(true);   // Disable account
```

### Managing Lock Expiration

```cpp
#include <Poco/DateTime.h>

// Set lock expiration (e.g., lock for 30 minutes)
Poco::DateTime lockUntil;
lockUntil += Poco::Timespan(0, 0, 30, 0, 0);  // 30 minutes from now
identity.setLockedUntil(lockUntil);

// Retrieve lock expiration
Poco::DateTime lockedUntil = identity.getLockedUntil();
```

### Serialization for Session Storage

```cpp
// Serialize identity to JSON string for session storage
std::string serialized = identity.serialize();
// Store in session: session.set("user_identity", serialized);

// Deserialize identity from JSON string
std::string data = session.get("user_identity").convert<std::string>();
UserIdentity restoredIdentity = UserIdentity::deserialize(data);
```

## Integration with Authentication System

### Storing Identity in Session

```cpp
void AuthenticationService::login(const LoginRequest& request, Session& session) {
    // ... validate credentials ...
    
    // Create identity for authenticated user
    UserIdentity identity(user->getId(), user->getUsername(), user->getEmail());
    identity.setActive(user->isActive());
    identity.setLocked(user->isLocked());
    identity.setDisabled(user->isDisabled());
    
    // Serialize and store in session
    std::string serialized = identity.serialize();
    session.set("user_identity", serialized);
}
```

### Retrieving Identity from Session

```cpp
std::shared_ptr<UserIdentity> AuthenticationMiddleware::getAuthenticatedUser(Session& session) {
    if (!session.has("user_identity")) {
        return nullptr;
    }
    
    try {
        std::string data = session.get("user_identity").convert<std::string>();
        UserIdentity identity = UserIdentity::deserialize(data);
        return std::make_shared<UserIdentity>(identity);
    } catch (const std::exception& e) {
        // Handle deserialization error
        return nullptr;
    }
}
```

### Checking Account Status

```cpp
bool isAccountAccessible(const UserIdentity& identity) {
    // Check if account is active and not locked or disabled
    if (!identity.isActive() || identity.isDisabled()) {
        return false;
    }
    
    // Check if lock has expired
    if (identity.isLocked()) {
        Poco::DateTime now;
        Poco::DateTime lockedUntil = identity.getLockedUntil();
        
        // If lock time is in the past, account is accessible
        if (lockedUntil < now) {
            return true;  // Lock expired
        }
        return false;  // Still locked
    }
    
    return true;
}
```

## Serialization Format

The `serialize()` method produces a JSON string with the following structure:

```json
{
    "id": 42,
    "username": "john_doe",
    "email": "john@example.com",
    "active": true,
    "locked": false,
    "disabled": false,
    "lockedUntil": "2024-12-31T23:59:59Z"
}
```

- `lockedUntil` is in ISO 8601 format
- If `lockedUntil` is not set, it will be an empty string

## Best Practices

1. **Always validate deserialized data**: Wrap `deserialize()` calls in try-catch blocks to handle corrupted session data.

2. **Check lock expiration**: When checking if an account is locked, compare `lockedUntil` with the current time to handle automatic unlock.

3. **Update session on status changes**: If account status changes (e.g., admin locks account), invalidate existing sessions or update the stored identity.

4. **Don't store sensitive data**: UserIdentity is for authentication state only. Don't add password hashes or other sensitive data.

5. **Use with SessionManager**: Integrate with the framework's SessionManager for automatic session handling.

## Requirements Satisfied

This implementation satisfies the following requirements:

- **Requirement 1.1**: Unique user identifier storage
- **Requirement 1.2**: Login identifier (username/email) storage
- **Requirement 1.5**: Account status flag initialization and management

## Related Classes

- `UserRepository`: Database operations for user records
- `SessionManager`: Session storage and retrieval
- `AuthenticationService`: Login/logout orchestration
- `AuthenticationMiddleware`: Request authentication checking

## Example: Complete Authentication Flow

```cpp
// 1. User logs in
LoginResult result = authService->login(request, session);
if (result.success) {
    // Identity is automatically stored in session by AuthenticationService
    std::cout << "Welcome, " << result.identity->getUsername() << "!" << std::endl;
}

// 2. Subsequent request - middleware checks authentication
bool authenticated = authMiddleware->handleRequest(request, response);
if (authenticated) {
    // Get identity from request (attached by middleware)
    auto identity = AuthenticationMiddleware::getUser(request);
    std::cout << "Authenticated as: " << identity->getUsername() << std::endl;
}

// 3. Admin locks account
userRepo->updateAccountState(userId, true, true, false);  // active, locked, disabled
authService->invalidateUserSessions(userId);  // Clear existing sessions

// 4. User tries to access - middleware rejects
bool authenticated = authMiddleware->handleRequest(request, response);
// Returns false, redirects to login with "Account locked" message
```
