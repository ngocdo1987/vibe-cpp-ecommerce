# CredentialValidator Usage Guide

## Overview

The `CredentialValidator` class validates user credentials during login by coordinating password verification and account state checking. It integrates with `UserRepository` for user lookup and `PasswordHasher` for secure password verification.

## Requirements

This component implements the following requirements:
- **3.2**: Find user by login identifier
- **3.3**: Verify password against stored hash
- **10.1**: Prevent login for disabled accounts
- **10.2**: Prevent login for locked accounts

## Basic Usage

### 1. Creating a CredentialValidator

```cpp
#include "CredentialValidator.h"
#include "UserRepository.h"
#include "PasswordHasher.h"

// Create dependencies
auto db = std::make_shared<DatabaseConnection>("database.db");
auto userRepo = std::make_shared<UserRepository>(db);
auto hasher = std::make_shared<PocoWebFramework::PasswordHasher>(
    PocoWebFramework::PasswordHasher::Algorithm::BCRYPT, 12
);

// Create validator
auto validator = std::make_shared<CredentialValidator>(userRepo, hasher);
```

### 2. Validating Credentials

```cpp
// Validate user credentials
ValidationResult result = validator->validate("username_or_email", "password");

if (result.success) {
    // Login successful
    std::shared_ptr<UserIdentity> user = result.identity;
    std::cout << "Welcome, " << user->getUsername() << "!" << std::endl;
} else {
    // Login failed
    std::cout << "Error: " << result.errorMessage << std::endl;
    
    // Handle different error codes
    if (result.errorCode == "invalid_credentials") {
        // Invalid username or password
    } else if (result.errorCode == "account_locked") {
        // Account is temporarily locked
    } else if (result.errorCode == "account_disabled") {
        // Account is permanently disabled
    }
}
```

## ValidationResult Structure

The `ValidationResult` structure contains:

```cpp
struct ValidationResult {
    bool success;                              // True if validation succeeded
    std::shared_ptr<UserIdentity> identity;    // User identity (null if failed)
    std::string errorCode;                     // Error code
    std::string errorMessage;                  // Human-readable error message
};
```

### Error Codes

| Error Code | Description | Requirements |
|------------|-------------|--------------|
| `invalid_credentials` | User not found or password incorrect | 3.6, 12.1, 12.2 |
| `account_locked` | Account is temporarily locked | 10.2 |
| `account_disabled` | Account is permanently disabled | 10.1 |

## Security Features

### 1. Generic Error Messages

The validator returns generic error messages for credential failures to prevent username enumeration:

```cpp
// Both return the same error message
ValidationResult result1 = validator->validate("nonexistent", "password");
ValidationResult result2 = validator->validate("validuser", "wrongpassword");

// Both have errorMessage: "Invalid username or password"
```

**Requirements**: 3.6, 12.1, 12.2

### 2. Constant-Time Password Comparison

Password verification uses constant-time comparison to prevent timing attacks:

```cpp
// The PasswordHasher.verify() method uses constant-time comparison
bool passwordValid = hasher->verify(password, storedHash);
```

**Requirements**: 2.3

### 3. Account State Checking

The validator checks account state before verifying the password:

```cpp
// Order of operations:
// 1. Find user by identifier
// 2. Check if account is disabled or locked
// 3. Verify password (only if account is active)
```

**Requirements**: 10.1, 10.2

### 4. Soft Lock Expiration

Locked accounts with an expiration timestamp are automatically unlocked:

```cpp
// If locked_until has passed, the account is considered unlocked
if (user.isLocked() && now >= user.getLockedUntil()) {
    // Lock has expired, allow login
}
```

**Requirements**: 10.4

## Integration with Authentication Flow

### Example: Login Controller

```cpp
class LoginController : public BaseController {
public:
    void processLogin() {
        // Get credentials from request
        std::string identifier = request->getPost("username");
        std::string password = request->getPost("password");
        
        // Validate credentials
        auto validator = container->resolve<CredentialValidator>("credentialValidator");
        ValidationResult result = validator->validate(identifier, password);
        
        if (result.success) {
            // Create authenticated session
            session->set("user_id", result.identity->getId());
            session->set("username", result.identity->getUsername());
            
            // Redirect to dashboard
            response->redirect("/dashboard");
        } else {
            // Return error
            response->setStatusCode(401);
            response->json({
                {"success", false},
                {"error", {
                    {"code", result.errorCode},
                    {"message", result.errorMessage}
                }}
            });
        }
    }
};
```

### Example: Service Container Registration

```cpp
// Register in service container
container.registerService<CredentialValidator>("credentialValidator", [&]() {
    return std::make_shared<CredentialValidator>(
        container.resolve<UserRepository>("userRepository"),
        container.resolve<PasswordHasher>("passwordHasher")
    );
});
```

## Testing

### Unit Tests

The `CredentialValidatorTest.cpp` file contains comprehensive unit tests:

```cpp
// Test successful validation
TEST_F(CredentialValidatorTest, ValidateSucceedsWithCorrectCredentials) {
    createTestUser("testuser", "test@example.com", "password123");
    ValidationResult result = validator->validate("testuser", "password123");
    EXPECT_TRUE(result.success);
}

// Test disabled account
TEST_F(CredentialValidatorTest, ValidateFailsWithDisabledAccount) {
    createTestUser("testuser", "test@example.com", "password123", true, false, true);
    ValidationResult result = validator->validate("testuser", "password123");
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.errorCode, "account_disabled");
}
```

## Best Practices

1. **Always use generic error messages**: Never reveal whether the username or password was incorrect
2. **Check account state first**: Verify account is active before checking password
3. **Use constant-time comparison**: Prevent timing attacks on password verification
4. **Handle all error codes**: Provide appropriate responses for each error type
5. **Log authentication attempts**: Track failed login attempts for security monitoring

## Related Components

- **UserRepository**: Manages user persistence and retrieval
- **PasswordHasher**: Provides secure password hashing and verification
- **UserIdentity**: Represents an authenticated user
- **AuthenticationService**: Orchestrates the complete login flow
- **RateLimiter**: Prevents brute force attacks

## See Also

- [UserRepository Usage](USERREPOSITORY_USAGE.md)
- [PasswordHasher Usage](PASSWORDHASHER_USAGE.md)
- [UserIdentity Usage](USERIDENTITY_USAGE.md)
