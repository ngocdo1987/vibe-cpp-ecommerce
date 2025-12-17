# AuthConfig Quick Reference

## Loading Configuration

```cpp
#include "AuthConfig.h"
#include "ConfigLoader.h"

ConfigLoader::instance().load("config/app.yaml");
AuthConfig config = AuthConfig::load(ConfigLoader::instance());
```

## Configuration File Format (YAML)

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
    backoff_strategy: "exponential"  # or "linear"
    reset_timeout: 900  # 15 minutes
  account:
    soft_lock_duration: 1800  # 30 minutes
```

## Default Values

| Setting | Default |
|---------|---------|
| sessionKeyName | "user_id" |
| rememberMeCookieName | "remember_me" |
| rememberMeLifetime | 2592000 (30 days) |
| rememberMeSecure | true |
| rememberMeHttpOnly | true |
| passwordAlgorithm | "bcrypt" |
| passwordCost | 12 |
| loginRoute | "/login" |
| logoutRoute | "/logout" |
| postLoginRedirect | "/dashboard" |
| postLogoutRedirect | "/" |
| maxLoginAttempts | 5 |
| backoffStrategy | "exponential" |
| rateLimitResetTimeout | 900 (15 min) |
| softLockDuration | 1800 (30 min) |

## Accessing Values

```cpp
std::string sessionKey = config.sessionKeyName;
int cost = config.passwordCost;
bool secure = config.rememberMeSecure;
```

## Validation

Automatically validates on load. Throws `std::invalid_argument` if invalid:

```cpp
try {
    AuthConfig config = AuthConfig::load(ConfigLoader::instance());
} catch (const std::invalid_argument& e) {
    std::cerr << "Config error: " << e.what() << std::endl;
}
```

## Validation Rules

- Session key: non-empty
- Cookie name: non-empty
- Lifetimes: positive, ≤ 1 year
- Algorithm: "bcrypt" or "argon2"
- Cost: 4-31
- Routes: non-empty
- Max attempts: 1-100
- Backoff: "linear" or "exponential"
- Timeouts: positive, ≤ 24 hours
