# Authentication Service Registration

This document describes how authentication services are registered in the service container during application initialization.

## Overview

All authentication services are registered as singletons in the `Application::setupServices()` method. This ensures that:
- Services are lazily instantiated on first use
- The same instance is reused across the application
- Dependencies are automatically resolved from the service container

## Registered Services

### 1. AuthConfig
**Service Name:** `authConfig`

Loads authentication configuration from the application config file and provides secure defaults for all settings.

**Dependencies:** ConfigLoader

### 2. PasswordHasher
**Service Name:** `passwordHasher`

Provides secure password hashing using bcrypt or Argon2 with automatic salt generation.

**Dependencies:** AuthConfig

**Configuration:**
- Algorithm: Determined by `authentication.password.algorithm` (bcrypt or argon2)
- Cost: Determined by `authentication.password.cost` (default: 12)

### 3. UserRepository
**Service Name:** `userRepository`

Manages persistence and retrieval of user identities from the database.

**Dependencies:** DatabaseConnection

**Note:** If no database connection is registered (e.g., when using file-based sessions), a default database connection is created using configuration values.

### 4. CredentialValidator
**Service Name:** `credentialValidator`

Validates user credentials during login by coordinating password verification and account state checking.

**Dependencies:**
- UserRepository
- PasswordHasher

### 5. RateLimiter
**Service Name:** `rateLimiter`

Tracks and limits authentication attempts to prevent brute force attacks.

**Dependencies:** DatabaseConnection

**Configuration:**
- Max Attempts: `authentication.rate_limiting.max_attempts` (default: 5)
- Backoff Strategy: `authentication.rate_limiting.backoff_strategy` (default: exponential)
- Reset Timeout: `authentication.rate_limiting.reset_timeout` (default: 900 seconds)

### 6. RememberMeTokenRepository
**Service Name:** `rememberMeTokenRepository`

Manages persistence and verification of remember-me authentication tokens.

**Dependencies:**
- DatabaseConnection
- PasswordHasher

### 7. CSRFProtection
**Service Name:** `csrfProtection`

Provides protection against Cross-Site Request Forgery attacks by generating and validating unique tokens.

**Dependencies:** SessionManager

### 8. AuthEventDispatcher
**Service Name:** `authEventDispatcher`

Manages registration and dispatching of authentication event handlers for logging and extensibility.

**Dependencies:** Logger

### 9. AuthenticationService
**Service Name:** `authenticationService`

Orchestrates the complete authentication flow including login, logout, session management, and remember-me tokens.

**Dependencies:**
- CredentialValidator
- SessionManager
- RateLimiter
- RememberMeTokenRepository
- CSRFProtection
- AuthEventDispatcher

## Usage

To access authentication services in your application:

```cpp
// Get the service container
auto container = app->getServiceContainer();

// Resolve the authentication service
auto authService = container->resolve<AuthenticationService>("authenticationService");

// Use the service
LoginRequest request;
request.identifier = "user@example.com";
request.password = "password123";
request.rememberMe = true;
request.csrfToken = "...";
request.ipAddress = "192.168.1.1";

Session session;
LoginResult result = authService->login(request, session);
```

## Configuration

Authentication services are configured through the `authentication` section of the application config file:

```yaml
authentication:
  session:
    key_name: "user_id"
  
  cookie:
    remember_me_name: "remember_me"
    remember_me_lifetime: 2592000  # 30 days
    secure: true
    http_only: true
  
  password:
    algorithm: "bcrypt"  # or "argon2"
    cost: 12
  
  routes:
    login: "/login"
    logout: "/logout"
    post_login_redirect: "/dashboard"
    post_logout_redirect: "/"
  
  rate_limiting:
    max_attempts: 5
    backoff_strategy: "exponential"
    reset_timeout: 900  # 15 minutes
  
  account:
    soft_lock_duration: 1800  # 30 minutes
```

## Testing

The `AuthenticationServiceRegistrationTest` test suite verifies that:
- All services are properly registered
- All services can be resolved from the container
- Services are singletons (same instance on multiple resolves)
- All services can be resolved together without errors

Run the tests with:
```bash
cd build
ctest -R AuthenticationServiceRegistrationTest
```

## Requirements

This implementation satisfies task 16.1 from the authentication specification:
- Register PasswordHasher as singleton ✓
- Register UserRepository as singleton ✓
- Register CredentialValidator as singleton ✓
- Register RateLimiter as singleton ✓
- Register RememberMeTokenRepository as singleton ✓
- Register AuthEventDispatcher as singleton ✓
- Register AuthenticationService as singleton ✓
- Load AuthConfig and pass to services ✓
