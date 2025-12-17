# Default Authentication Event Handlers

## Overview

The Poco Web Framework automatically registers default event handlers for authentication events when the application is initialized. These handlers provide basic logging functionality for security monitoring and auditing.

## Registered Handlers

### 1. LOGIN_SUCCESS Handler

**Event:** `AuthEvent::LOGIN_SUCCESS`

**Purpose:** Logs successful login attempts for security auditing.

**Log Level:** INFO

**Log Format:**
```
Successful login: user={username}, ip={ip_address}, user_agent={user_agent}
```

**Example:**
```
[INFO] Successful login: user=john_doe, ip=192.168.1.100, user_agent=Mozilla/5.0
```

**Requirements:** 11.1

### 2. LOGIN_FAILURE Handler

**Event:** `AuthEvent::LOGIN_FAILURE`

**Purpose:** Logs failed login attempts to detect potential security threats.

**Log Level:** WARNING

**Log Format:**
```
Failed login attempt: username={username}, reason={reason}, ip={ip_address}, user_agent={user_agent}
```

**Example:**
```
[WARNING] Failed login attempt: username=john_doe, reason=invalid_password, ip=192.168.1.100, user_agent=Mozilla/5.0
```

**Requirements:** 11.2

### 3. ACCOUNT_LOCKED Handler

**Event:** `AuthEvent::ACCOUNT_LOCKED`

**Purpose:** Logs account lock events for security monitoring and user support.

**Log Level:** WARNING

**Log Format:**
```
Account locked: user={username}, reason={reason}, locked_until={timestamp}, ip={ip_address}
```

**Example:**
```
[WARNING] Account locked: user=john_doe, reason=too_many_attempts, locked_until=2024-12-17T10:30:00Z, ip=192.168.1.100
```

**Requirements:** 11.4

## Implementation

The default handlers are registered automatically in `Application::setupServices()` when the `AuthEventDispatcher` service is created. This happens during application initialization, before any routes are registered.

```cpp
// From Application.cpp
auto dispatcher = std::make_shared<PocoWebFramework::AuthEventDispatcher>(_logger);

// Register default handlers
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [this](const AuthEventData& data) {
    // Log successful login
});

dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [this](const AuthEventData& data) {
    // Log failed login attempt
});

dispatcher->registerHandler(AuthEvent::ACCOUNT_LOCKED, [this](const AuthEventData& data) {
    // Log account lock
});
```

## Customization

### Adding Additional Handlers

You can register additional handlers for these events or other authentication events after application initialization:

```cpp
Application app;
app.initialize("config/app.yaml", "production");

// Get the event dispatcher
auto container = app.getServiceContainer();
auto dispatcher = container->resolve<AuthEventDispatcher>("authEventDispatcher");

// Register custom handler for LOGIN_SUCCESS
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
    // Send notification to admin
    sendAdminNotification("User logged in: " + data.user->getUsername());
});

// Register handler for other events
dispatcher->registerHandler(AuthEvent::PASSWORD_CHANGED, [](const AuthEventData& data) {
    // Send email to user
    sendPasswordChangeEmail(data.user->getEmail());
});
```

### Replacing Default Handlers

The default handlers cannot be removed, but you can add additional handlers that will execute alongside them. All handlers for an event are executed in the order they were registered.

If you need different logging behavior, you can:

1. Configure the logger's minimum level to filter out certain messages
2. Add your own handlers that perform the desired actions
3. Use the metadata in event data to implement custom logic

## Event Data Structure

All handlers receive an `AuthEventData` structure containing:

```cpp
struct AuthEventData {
    AuthEvent event;                              // Event type
    std::shared_ptr<UserIdentity> user;          // User (may be null for failures)
    std::string ipAddress;                        // Source IP address
    std::string userAgent;                        // User agent string
    std::map<std::string, std::string> metadata; // Additional event-specific data
    Poco::DateTime timestamp;                     // Event timestamp
};
```

## Security Considerations

1. **Log Rotation:** Ensure your logger is configured with appropriate log rotation to prevent disk space issues.

2. **Sensitive Data:** The default handlers do not log passwords or tokens. When adding custom handlers, be careful not to log sensitive information.

3. **Performance:** Event handlers are executed synchronously. Keep handler logic lightweight to avoid impacting authentication performance.

4. **Exception Handling:** The event dispatcher automatically catches and logs exceptions from handlers, preventing one failing handler from affecting others.

## Testing

The default handlers are tested in `AuthenticationServiceRegistrationTest`:

```bash
cd build
ctest -R AuthenticationServiceRegistrationTest
```

The test verifies that:
- Handlers are registered automatically
- Events can be dispatched without errors
- Log entries are created with the expected format

## Related Documentation

- [AuthEventDispatcher Usage](AUTHEVENTDISPATCHER_USAGE.md)
- [AuthEvent Usage](AUTHEVENT_USAGE.md)
- [Authentication Service Registration](AUTHENTICATION_SERVICE_REGISTRATION.md)
