# AuthEvent Usage Guide

## Overview

The `AuthEvent` enumeration and `AuthEventData` structure provide a foundation for the authentication event system. These types allow custom handlers to be registered for authentication lifecycle events such as login, logout, and account locking.

## AuthEvent Enumeration

The `AuthEvent` enum defines the types of authentication events:

```cpp
enum class AuthEvent {
    LOGIN_SUCCESS,      // User successfully logged in
    LOGIN_FAILURE,      // Login attempt failed
    LOGOUT,             // User logged out
    ACCOUNT_LOCKED,     // Account locked due to failed attempts
    PASSWORD_CHANGED,   // User's password was changed
    REMEMBER_ME_USED    // Remember-me token used for authentication
};
```

## AuthEventData Structure

The `AuthEventData` structure contains all relevant information about an authentication event:

```cpp
struct AuthEventData {
    AuthEvent event;                              // Event type
    std::shared_ptr<UserIdentity> user;          // User identity (may be null)
    std::string ipAddress;                        // Request IP address
    std::string userAgent;                        // Request user agent
    std::map<std::string, std::string> metadata; // Additional event-specific data
    Poco::DateTime timestamp;                     // Event timestamp
};
```

## Usage Examples

### Creating Event Data for Login Success

```cpp
auto user = std::make_shared<UserIdentity>(1, "john", "john@example.com");

AuthEventData eventData(AuthEvent::LOGIN_SUCCESS, user);
eventData.ipAddress = "192.168.1.100";
eventData.userAgent = "Mozilla/5.0 (Windows NT 10.0; Win64; x64)";
eventData.metadata["session_id"] = "abc123";
```

### Creating Event Data for Login Failure

```cpp
AuthEventData eventData(AuthEvent::LOGIN_FAILURE);
eventData.ipAddress = "192.168.1.100";
eventData.userAgent = "Mozilla/5.0";
eventData.metadata["username"] = "john";
eventData.metadata["reason"] = "invalid_password";
```

### Creating Event Data for Account Locked

```cpp
auto user = std::make_shared<UserIdentity>(1, "john", "john@example.com");

AuthEventData eventData(AuthEvent::ACCOUNT_LOCKED, user);
eventData.ipAddress = "192.168.1.100";
eventData.metadata["locked_until"] = "2024-12-17T10:30:00Z";
eventData.metadata["reason"] = "too_many_attempts";
```

### Creating Event Data for Logout

```cpp
auto user = std::make_shared<UserIdentity>(1, "john", "john@example.com");

AuthEventData eventData(AuthEvent::LOGOUT, user);
eventData.ipAddress = "192.168.1.100";
eventData.userAgent = "Mozilla/5.0";
```

## Metadata Guidelines

The `metadata` map allows event-specific information to be passed to handlers. Common metadata keys:

### LOGIN_FAILURE
- `username`: The username that was attempted
- `reason`: Reason for failure (e.g., "invalid_password", "invalid_username", "account_disabled")

### ACCOUNT_LOCKED
- `locked_until`: ISO 8601 timestamp when lock expires
- `reason`: Reason for lock (e.g., "too_many_attempts")
- `attempt_count`: Number of failed attempts

### REMEMBER_ME_USED
- `token_id`: ID of the remember-me token used
- `token_created`: When the token was created

### PASSWORD_CHANGED
- `changed_by`: Who changed the password (e.g., "user", "admin")
- `reason`: Reason for change (e.g., "user_request", "password_reset")

## Integration with AuthEventDispatcher

These types are designed to work with the `AuthEventDispatcher` class (to be implemented in task 8.2):

```cpp
// Register a handler for login success events
eventDispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
    Logger::info("User " + data.user->getUsername() + " logged in from " + data.ipAddress);
});

// Dispatch an event
AuthEventData eventData(AuthEvent::LOGIN_SUCCESS, user);
eventData.ipAddress = request.getClientAddress();
eventDispatcher->dispatch(eventData);
```

## Requirements Validation

This implementation validates the following requirements:

- **Requirement 11.1**: LOGIN_SUCCESS event defined with user identity and request details
- **Requirement 11.2**: LOGIN_FAILURE event defined with attempt details
- **Requirement 11.3**: LOGOUT event defined with user identity
- **Requirement 11.4**: ACCOUNT_LOCKED event defined

## Next Steps

The next task (8.2) will implement the `AuthEventDispatcher` class that uses these types to manage event handler registration and dispatching.
