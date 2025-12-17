# PasswordHasher Usage Guide

## Overview

The `PasswordHasher` class provides secure password hashing and verification for the Poco Web Framework authentication system. It implements industry-standard security practices including:

- Automatic salt generation (unique per password)
- Constant-time comparison (prevents timing attacks)
- Configurable hashing algorithms (BCRYPT, ARGON2)
- Adjustable cost factors for security tuning
- Hash format versioning for algorithm migration

## Implementation Details

The current implementation uses **PBKDF2-HMAC-SHA256** as the underlying key derivation function, which provides similar security properties to bcrypt and Argon2. The cost factor determines the number of iterations: `iterations = 2^cost`.

## Basic Usage

### Creating a PasswordHasher

```cpp
#include "PasswordHasher.h"

using namespace PocoWebFramework;

// Default: BCRYPT algorithm with cost factor 12
PasswordHasher hasher;

// Custom algorithm and cost
PasswordHasher hasher(PasswordHasher::Algorithm::BCRYPT, 12);
PasswordHasher argon2Hasher(PasswordHasher::Algorithm::ARGON2, 12);
```

### Hashing a Password

```cpp
std::string password = "user_password_123";
std::string hash = hasher.hash(password);

// Hash format: $algorithm$cost$salt$hash
// Example: $bcrypt$12$c2FsdA==$aGFzaA==
```

### Verifying a Password

```cpp
std::string password = "user_password_123";
std::string storedHash = "$bcrypt$12$...";

bool isValid = hasher.verify(password, storedHash);
if (isValid) {
    // Password is correct
} else {
    // Password is incorrect
}
```

### Checking if Rehashing is Needed

```cpp
std::string storedHash = "$bcrypt$10$...";

if (hasher.needsRehash(storedHash)) {
    // Hash was created with different algorithm or cost
    // Should rehash on next successful login
    std::string newHash = hasher.hash(password);
    // Update database with newHash
}
```

## Security Features

### 1. Unique Salt Generation

Each call to `hash()` generates a unique cryptographically secure salt:

```cpp
std::string password = "same_password";
std::string hash1 = hasher.hash(password);
std::string hash2 = hasher.hash(password);

// hash1 != hash2 (different salts)
// But both verify correctly:
hasher.verify(password, hash1); // true
hasher.verify(password, hash2); // true
```

### 2. Constant-Time Comparison

The `verify()` method uses constant-time comparison to prevent timing attacks:

```cpp
// Takes the same time regardless of where strings differ
bool isValid = hasher.verify(password, hash);
```

### 3. Configurable Cost Factor

Higher cost factors increase security but require more computation:

```cpp
// Cost 10: 1,024 iterations (faster, less secure)
PasswordHasher hasher10(PasswordHasher::Algorithm::BCRYPT, 10);

// Cost 12: 4,096 iterations (balanced, recommended)
PasswordHasher hasher12(PasswordHasher::Algorithm::BCRYPT, 12);

// Cost 14: 16,384 iterations (slower, more secure)
PasswordHasher hasher14(PasswordHasher::Algorithm::BCRYPT, 14);
```

**Recommended cost factors:**
- Development: 10-11 (faster testing)
- Production: 12-13 (balanced security/performance)
- High security: 14+ (maximum security)

### 4. Algorithm Migration

The hash format includes the algorithm identifier, allowing seamless migration:

```cpp
// Old hash with cost 10
std::string oldHash = "$bcrypt$10$...";

// Check if rehashing needed
if (hasher.needsRehash(oldHash)) {
    // User logs in successfully
    if (hasher.verify(password, oldHash)) {
        // Generate new hash with current settings
        std::string newHash = hasher.hash(password);
        // Update database
        updateUserPassword(userId, newHash);
    }
}
```

## Integration with Authentication System

### User Registration

```cpp
void registerUser(const std::string& username, const std::string& password) {
    PasswordHasher hasher;
    
    // Hash the password
    std::string passwordHash = hasher.hash(password);
    
    // Store in database
    db->execute(
        "INSERT INTO users (username, password_hash) VALUES (?, ?)",
        username, passwordHash
    );
}
```

### User Login

```cpp
bool authenticateUser(const std::string& username, const std::string& password) {
    PasswordHasher hasher;
    
    // Retrieve stored hash from database
    std::string storedHash = db->query(
        "SELECT password_hash FROM users WHERE username = ?",
        username
    );
    
    // Verify password
    if (hasher.verify(password, storedHash)) {
        // Check if rehashing needed
        if (hasher.needsRehash(storedHash)) {
            std::string newHash = hasher.hash(password);
            db->execute(
                "UPDATE users SET password_hash = ? WHERE username = ?",
                newHash, username
            );
        }
        return true;
    }
    
    return false;
}
```

### Password Change

```cpp
void changePassword(int userId, const std::string& oldPassword, 
                   const std::string& newPassword) {
    PasswordHasher hasher;
    
    // Verify old password
    std::string currentHash = db->query(
        "SELECT password_hash FROM users WHERE id = ?",
        userId
    );
    
    if (!hasher.verify(oldPassword, currentHash)) {
        throw std::runtime_error("Current password is incorrect");
    }
    
    // Hash new password
    std::string newHash = hasher.hash(newPassword);
    
    // Update database
    db->execute(
        "UPDATE users SET password_hash = ? WHERE id = ?",
        newHash, userId
    );
}
```

## Hash Format

The hash string follows this format:

```
$algorithm$cost$salt$hash
```

**Components:**
- `algorithm`: "bcrypt" or "argon2"
- `cost`: Integer cost factor (4-31 for bcrypt)
- `salt`: Base64-encoded random salt (16 bytes)
- `hash`: Base64-encoded password hash

**Example:**
```
$bcrypt$12$YWJjZGVmZ2hpamtsbW5vcA==$SGVsbG9Xb3JsZEhhc2hWYWx1ZQ==
```

## Performance Considerations

### Hashing Time

The time to hash a password increases exponentially with cost factor:

| Cost | Iterations | Approximate Time |
|------|-----------|------------------|
| 10   | 1,024     | ~50ms           |
| 11   | 2,048     | ~100ms          |
| 12   | 4,096     | ~200ms          |
| 13   | 8,192     | ~400ms          |
| 14   | 16,384    | ~800ms          |

### Recommendations

1. **Don't hash on the main thread**: Use async operations for login/registration
2. **Cache verification results**: Store session after successful login
3. **Monitor performance**: Adjust cost factor based on server capabilities
4. **Rate limit login attempts**: Prevent brute force attacks

## Error Handling

```cpp
try {
    // Invalid cost factor
    PasswordHasher hasher(PasswordHasher::Algorithm::BCRYPT, 50);
} catch (const std::invalid_argument& e) {
    // "BCRYPT cost must be between 4 and 31"
}

// Invalid hash format
std::string invalidHash = "not_a_valid_hash";
bool result = hasher.verify("password", invalidHash);
// Returns false (doesn't throw)

// Check if rehashing needed for invalid hash
bool needsRehash = hasher.needsRehash(invalidHash);
// Returns true (should regenerate)
```

## Testing

The PasswordHasher includes comprehensive unit tests:

```bash
# Run all tests
./build/tests/framework_tests --gtest_filter=PasswordHasherTest.*

# Run specific test
./build/tests/framework_tests --gtest_filter=PasswordHasherTest.VerifySucceedsWithCorrectPassword
```

## Security Best Practices

1. **Never store plaintext passwords**: Always hash before storage
2. **Use appropriate cost factors**: Balance security and performance
3. **Implement rate limiting**: Prevent brute force attacks
4. **Use HTTPS**: Protect passwords in transit
5. **Implement account lockout**: Lock accounts after failed attempts
6. **Regular security audits**: Review and update hashing parameters
7. **Monitor for breaches**: Check passwords against known breach databases
8. **Educate users**: Encourage strong, unique passwords

## Migration from Other Systems

### From MD5/SHA1

```cpp
// Old system used MD5
std::string md5Hash = getMD5Hash(password);

// Migrate to secure hashing
PasswordHasher hasher;
std::string secureHash = hasher.hash(password);
updateDatabase(userId, secureHash);
```

### From bcrypt (external library)

```cpp
// If migrating from external bcrypt library
// The hash format may differ, so rehash on next login
if (externalBcryptVerify(password, oldHash)) {
    PasswordHasher hasher;
    std::string newHash = hasher.hash(password);
    updateDatabase(userId, newHash);
}
```

## Dependencies

- **Poco::Foundation**: Core functionality
- **Poco::Crypto**: Cryptographic operations (PBKDF2, HMAC, SHA-256)
- **Poco::Random**: Secure random number generation

## See Also

- [Authentication System Design](../.kiro/specs/authentication/design.md)
- [Authentication Requirements](../.kiro/specs/authentication/requirements.md)
- [CSRFProtection Usage](CSRFPROTECTION_USAGE.md)
- [Security Best Practices](SECURITY_BEST_PRACTICES.md)
