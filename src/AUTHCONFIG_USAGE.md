# AuthConfig Usage Guide

## Overview

`AuthConfig` is a configuration structure that manages all authentication-related settings for the Poco Web Framework. It loads configuration from the application's config file and provides secure defaults for any missing values.

## Features

- **Automatic Loading**: Reads configuration from ConfigLoader with dot notation
- **Secure Defaults**: Provides production-ready default values for all settings
- **Validation**: Validates all configuration values to ensure correctness
- **Comprehensive**: Covers session, cookie, password, routing, rate limiting, and account settings

## Configuration Structure

The authentication configuration is organized under the `authentication` key in your config file:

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
    algorithm: "bcrypt"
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

## Configuration Options

### Session Settings

- **session.key_name** (string, default: "user_id")
  - Session key used to store the authenticated user's ID
  - Must not be empty

### Cookie Settings

- **cookie.remember_me_name** (string, default: "remember_me")
  - Name of the cookie used for remember-me tokens
  - Must not be empty

- **cookie.remember_me_lifetime** (int, default: 2592000)
  - Lifetime of remember-me tokens in seconds
  - Default is 30 days (2,592,000 seconds)
  - Must be positive and cannot exceed 1 year (31,536,000 seconds)

- **cookie.secure** (bool, default: true)
  - Whether to send the cookie only over HTTPS
  - Should be true in production

- **cookie.http_only** (bool, default: true)
  - Whether to prevent JavaScript access to the cookie
  - Should always be true for security

### Password Settings

- **password.algorithm** (string, default: "bcrypt")
  - Password hashing algorithm
  - Valid values: "bcrypt" or "argon2"

- **password.cost** (int, default: 12)
  - Cost factor for password hashing
  - Higher values are more secure but slower
  - Must be between 4 and 31
  - Recommended: 12 for bcrypt

### Route Settings

- **routes.login** (string, default: "/login")
  - URL path for the login page
  - Must not be empty

- **routes.logout** (string, default: "/logout")
  - URL path for the logout endpoint
  - Must not be empty

- **routes.post_login_redirect** (string, default: "/dashboard")
  - URL to redirect to after successful login
  - Must not be empty

- **routes.post_logout_redirect** (string, default: "/")
  - URL to redirect to after logout
  - Must not be empty

### Rate Limiting Settings

- **rate_limiting.max_attempts** (int, default: 5)
  - Maximum failed login attempts before rate limiting kicks in
  - Must be positive and cannot exceed 100

- **rate_limiting.backoff_strategy** (string, default: "exponential")
  - Strategy for calculating backoff delays
  - Valid values: "linear" or "exponential"

- **rate_limiting.reset_timeout** (int, default: 900)
  - Time in seconds before rate limit counters reset
  - Default is 15 minutes (900 seconds)
  - Must be positive and cannot exceed 24 hours (86,400 seconds)

### Account Settings

- **account.soft_lock_duration** (int, default: 1800)
  - Duration in seconds for temporary account locks
  - Default is 30 minutes (1,800 seconds)
  - Must be positive and cannot exceed 24 hours (86,400 seconds)

## Usage Example

### Loading Configuration

```cpp
#include "AuthConfig.h"
#include "ConfigLoader.h"

// Load application configuration
ConfigLoader::instance().load("config/app.yaml");

// Load authentication configuration
AuthConfig authConfig = AuthConfig::load(ConfigLoader::instance());

// Configuration is now ready to use
std::cout << "Login route: " << authConfig.loginRoute << std::endl;
std::cout << "Password algorithm: " << authConfig.passwordAlgorithm << std::endl;
```

### Using in Service Registration

```cpp
void Application::bootstrap() {
    auto& container = getServiceContainer();
    
    // Load auth configuration
    AuthConfig authConfig = AuthConfig::load(ConfigLoader::instance());
    
    // Register PasswordHasher with configured algorithm
    container.registerService<PasswordHasher>("passwordHasher", [authConfig]() {
        PasswordHasher::Algorithm algo = 
            authConfig.passwordAlgorithm == "argon2" 
                ? PasswordHasher::Algorithm::ARGON2 
                : PasswordHasher::Algorithm::BCRYPT;
        
        return std::make_shared<PasswordHasher>(algo, authConfig.passwordCost);
    });
    
    // Register RateLimiter with configured settings
    container.registerService<RateLimiter>("rateLimiter", [&, authConfig]() {
        auto limiter = std::make_shared<RateLimiter>(
            container.resolve<DatabaseConnection>("database")
        );
        limiter->setMaxAttempts(authConfig.maxLoginAttempts);
        limiter->setBackoffStrategy(authConfig.backoffStrategy);
        limiter->setResetTimeout(authConfig.rateLimitResetTimeout);
        return limiter;
    });
}
```

### Validation

The `validate()` method is automatically called when loading configuration. If any values are invalid, it throws `std::invalid_argument`:

```cpp
try {
    AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    // Configuration is valid
} catch (const std::invalid_argument& e) {
    std::cerr << "Invalid authentication configuration: " << e.what() << std::endl;
    // Handle error
}
```

## Default Values

If configuration values are missing, AuthConfig uses these secure defaults:

| Setting | Default Value | Description |
|---------|---------------|-------------|
| sessionKeyName | "user_id" | Session key for user ID |
| rememberMeCookieName | "remember_me" | Remember-me cookie name |
| rememberMeLifetime | 2592000 | 30 days in seconds |
| rememberMeSecure | true | HTTPS only |
| rememberMeHttpOnly | true | No JavaScript access |
| passwordAlgorithm | "bcrypt" | Hashing algorithm |
| passwordCost | 12 | Cost factor |
| loginRoute | "/login" | Login page URL |
| logoutRoute | "/logout" | Logout endpoint URL |
| postLoginRedirect | "/dashboard" | Post-login redirect |
| postLogoutRedirect | "/" | Post-logout redirect |
| maxLoginAttempts | 5 | Max failed attempts |
| backoffStrategy | "exponential" | Backoff strategy |
| rateLimitResetTimeout | 900 | 15 minutes in seconds |
| softLockDuration | 1800 | 30 minutes in seconds |

## Validation Rules

The `validate()` method enforces these rules:

### Session
- Session key name must not be empty

### Cookie
- Cookie name must not be empty
- Lifetime must be positive
- Lifetime cannot exceed 1 year (31,536,000 seconds)

### Password
- Algorithm must be "bcrypt" or "argon2"
- Cost must be between 4 and 31

### Routes
- All route paths must not be empty

### Rate Limiting
- Max attempts must be positive
- Max attempts cannot exceed 100
- Backoff strategy must be "linear" or "exponential"
- Reset timeout must be positive
- Reset timeout cannot exceed 24 hours (86,400 seconds)

### Account
- Soft lock duration must be positive
- Soft lock duration cannot exceed 24 hours (86,400 seconds)

## Best Practices

1. **Use Environment-Specific Configs**: Create separate config files for development and production
   ```cpp
   ConfigLoader::instance().load("config/app.yaml", "production");
   ```

2. **Secure Production Settings**:
   - Set `cookie.secure` to `true` in production
   - Use `passwordCost` of at least 12
   - Enable `cookie.http_only` always

3. **Adjust Rate Limiting**: Tune `max_attempts` and `backoff_strategy` based on your security needs

4. **Monitor Soft Locks**: Set `soft_lock_duration` appropriate for your user base

5. **Validate Early**: Load and validate configuration during application startup to catch errors early

## Error Handling

```cpp
try {
    AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    
    // Use configuration
    
} catch (const std::invalid_argument& e) {
    // Configuration validation failed
    Logger::error("Authentication configuration error: " + std::string(e.what()));
    throw;
}
```

## See Also

- [ConfigLoader Usage](CONFIGLOADER_USAGE.md)
- [PasswordHasher Usage](PASSWORDHASHER_USAGE.md)
- [RateLimiter Usage](RATELIMITER_USAGE.md)
- [Authentication Setup Guide](../examples/AUTHENTICATION_SETUP.md)
