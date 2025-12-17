# AuthEventDispatcher Usage Guide

## Overview

The `AuthEventDispatcher` class provides a flexible event hook system for the authentication lifecycle. It allows you to register custom handlers that execute when authentication events occur, enabling logging, auditing, notifications, and custom business logic.

## Features

- **Multiple Handlers**: Register multiple handlers for each event type
- **Exception Isolation**: Handler failures don't affect other handlers or the authentication flow
- **Automatic Logging**: Handler exceptions are automatically logged
- **Type-Safe**: Uses strongly-typed event enums and data structures

## Basic Usage

### 1. Create a Dispatcher

```cpp
#include "AuthEventDispatcher.h"
#include "Logger.h"

// Create logger
auto logger = std::make_shared<Logger>("logs/auth.log", LogLevel::INFO);

// Create dispatcher
auto dispatcher = std::make_shared<AuthEventDispatcher>(logger);
```

### 2. Register Event Handlers

```cpp
// Register a handler for successful logins
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
    std::cout << "User " << data.user->getUsername() 
              << " logged in from " << data.ipAddress << std::endl;
});

// Register a handler for failed logins
dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [](const AuthEventData& data) {
    std::cout << "Failed login attempt for " 
              << data.metadata["username"] 
              << " from " << data.ipAddress << std::endl;
});
```

### 3. Dispatch Events

```cpp
// Create event data
auto user = std::make_shared<UserIdentity>(1, "john_doe", "john@example.com");
AuthEventData eventData(AuthEvent::LOGIN_SUCCESS, user);
eventData.ipAddress = "192.168.1.1";
eventData.userAgent = "Mozilla/5.0";

// Dispatch the event
dispatcher->dispatch(eventData);
```

## Event Types

The following event types are available:

- **LOGIN_SUCCESS**: Triggered when a user successfully logs in
- **LOGIN_FAILURE**: Triggered when a login attempt fails
- **LOGOUT**: Triggered when a user logs out
- **ACCOUNT_LOCKED**: Triggered when an account is locked due to failed attempts
- **PASSWORD_CHANGED**: Triggered when a user's password is changed
- **REMEMBER_ME_USED**: Triggered when a remember-me token is used for authentication

## Event Data Structure

The `AuthEventData` structure contains:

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

## Common Use Cases

### 1. Audit Logging

```cpp
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&db](const AuthEventData& data) {
    db->execute(
        "INSERT INTO auth_audit_log (user_id, event_type, ip_address, created_at) "
        "VALUES (?, ?, ?, ?)",
        data.user->getId(),
        "LOGIN_SUCCESS",
        data.ipAddress,
        data.timestamp
    );
});
```

### 2. Security Monitoring

```cpp
dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [&alertSystem](const AuthEventData& data) {
    // Track failed attempts
    int failureCount = getFailureCount(data.ipAddress);
    
    if (failureCount > 10) {
        alertSystem->sendAlert(
            "Multiple failed login attempts from " + data.ipAddress
        );
    }
});
```

### 3. User Notifications

```cpp
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&emailService](const AuthEventData& data) {
    // Send email notification for new login
    emailService->send(
        data.user->getEmail(),
        "New Login Detected",
        "Your account was accessed from " + data.ipAddress
    );
});
```

### 4. Account Locking

```cpp
dispatcher->registerHandler(AuthEvent::ACCOUNT_LOCKED, [&notificationService](const AuthEventData& data) {
    std::string lockedUntil = data.metadata["locked_until"];
    
    notificationService->notify(
        data.user->getId(),
        "Your account has been temporarily locked until " + lockedUntil
    );
});
```

### 5. Analytics and Metrics

```cpp
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&metrics](const AuthEventData& data) {
    metrics->increment("auth.login.success");
    metrics->recordUserAgent(data.userAgent);
    metrics->recordLocation(data.ipAddress);
});

dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [&metrics](const AuthEventData& data) {
    metrics->increment("auth.login.failure");
    metrics->recordFailureReason(data.metadata["reason"]);
});
```

## Multiple Handlers

You can register multiple handlers for the same event:

```cpp
// Handler 1: Log to database
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&db](const AuthEventData& data) {
    db->execute("INSERT INTO login_log ...");
});

// Handler 2: Send notification
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&notifier](const AuthEventData& data) {
    notifier->send("Login detected");
});

// Handler 3: Update metrics
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&metrics](const AuthEventData& data) {
    metrics->increment("logins");
});

// All three handlers will be called when LOGIN_SUCCESS is dispatched
```

## Exception Handling

Handlers are automatically protected from exceptions:

```cpp
// This handler throws an exception
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
    throw std::runtime_error("Something went wrong");
});

// This handler will still execute
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
    std::cout << "This handler runs even if the previous one throws" << std::endl;
});

// The exception is logged but doesn't stop other handlers or the authentication flow
```

## Integration with Authentication Service

The `AuthenticationService` should dispatch events at appropriate points:

```cpp
class AuthenticationService {
public:
    LoginResult login(const LoginRequest& request, Session& session) {
        // ... authentication logic ...
        
        if (success) {
            // Dispatch success event
            AuthEventData eventData(AuthEvent::LOGIN_SUCCESS, userIdentity);
            eventData.ipAddress = request.ipAddress;
            eventData.userAgent = request.userAgent;
            _eventDispatcher->dispatch(eventData);
        } else {
            // Dispatch failure event
            AuthEventData eventData(AuthEvent::LOGIN_FAILURE);
            eventData.ipAddress = request.ipAddress;
            eventData.metadata["username"] = request.identifier;
            eventData.metadata["reason"] = result.errorCode;
            _eventDispatcher->dispatch(eventData);
        }
        
        return result;
    }
    
private:
    std::shared_ptr<AuthEventDispatcher> _eventDispatcher;
};
```

## Best Practices

1. **Keep Handlers Fast**: Handlers should execute quickly to avoid slowing down authentication
2. **Use Async for Slow Operations**: For slow operations (email, external APIs), use async processing
3. **Handle Null Users**: Some events (like LOGIN_FAILURE) may have null user identities
4. **Don't Throw in Handlers**: While exceptions are caught, it's better to handle errors gracefully
5. **Use Metadata**: Store event-specific data in the metadata map for flexibility

## Testing

Example test for custom handler:

```cpp
TEST(MyAuthHandlerTest, LogsSuccessfulLogin) {
    auto logger = std::make_shared<Logger>("test.log");
    auto dispatcher = std::make_shared<AuthEventDispatcher>(logger);
    
    std::vector<std::string> loginLog;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        loginLog.push_back(data.user->getUsername());
    });
    
    auto user = std::make_shared<UserIdentity>(1, "testuser", "test@example.com");
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS, user);
    
    dispatcher->dispatch(eventData);
    
    EXPECT_EQ(loginLog.size(), 1);
    EXPECT_EQ(loginLog[0], "testuser");
}
```

## Requirements Validated

This implementation validates the following requirements:

- **Requirement 11.5**: All registered handlers are invoked for each event
- **Requirement 11.6**: Handler exceptions are isolated and logged without stopping other handlers

## See Also

- `AuthEvent.h` - Event types and data structures
- `AUTHEVENT_USAGE.md` - Event types documentation
- `UserIdentity.h` - User identity structure
- `Logger.h` - Logging interface
