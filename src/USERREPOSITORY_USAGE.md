# UserRepository Usage Guide

## Overview

The `UserRepository` class provides a data access layer for managing user identities in the authentication system. It handles all database operations related to users, including creation, retrieval, and updates.

## Basic Usage

### Creating a UserRepository

```cpp
#include "UserRepository.h"
#include "DatabaseConnection.h"

// Create database connection
auto db = std::make_shared<DatabaseConnection>(
    "SQLite",
    "path/to/database.db"
);

// Create repository
auto userRepo = std::make_shared<UserRepository>(db);
```

### Finding Users

#### Find by ID
```cpp
auto user = userRepo->findById(1);
if (user) {
    std::cout << "Found user: " << user->getUsername() << std::endl;
} else {
    std::cout << "User not found" << std::endl;
}
```

#### Find by Username
```cpp
auto user = userRepo->findByUsername("john_doe");
if (user) {
    std::cout << "User email: " << user->getEmail() << std::endl;
}
```

#### Find by Email
```cpp
auto user = userRepo->findByEmail("john@example.com");
if (user) {
    std::cout << "User ID: " << user->getId() << std::endl;
}
```

#### Find by Identifier (Username or Email)
```cpp
// Useful for login flows where users can use either username or email
auto user = userRepo->findByIdentifier("john_doe");  // or "john@example.com"
if (user) {
    std::cout << "Found user: " << user->getUsername() << std::endl;
}
```

### Creating Users

```cpp
#include "UserIdentity.h"
#include "PasswordHasher.h"

// Create user identity
UserIdentity newUser(0, "jane_doe", "jane@example.com");

// Hash the password
PasswordHasher hasher;
std::string passwordHash = hasher.hash("secure_password");

// Create user in database
bool success = userRepo->create(newUser, passwordHash);
if (success) {
    std::cout << "User created successfully" << std::endl;
} else {
    std::cout << "Failed to create user" << std::endl;
}
```

### Updating Password

```cpp
int userId = 1;
std::string newPasswordHash = hasher.hash("new_secure_password");

bool success = userRepo->updatePasswordHash(userId, newPasswordHash);
if (success) {
    std::cout << "Password updated successfully" << std::endl;
}
```

### Managing Account State

#### Update Account State Flags
```cpp
int userId = 1;
bool active = true;
bool locked = false;
bool disabled = false;

bool success = userRepo->updateAccountState(userId, active, locked, disabled);
if (success) {
    std::cout << "Account state updated" << std::endl;
}
```

#### Set Soft Lock (Temporary Lock)
```cpp
#include <Poco/DateTime.h>
#include <Poco/Timespan.h>

int userId = 1;

// Lock account for 30 minutes
Poco::DateTime lockedUntil;
lockedUntil += Poco::Timespan(0, 0, 30, 0, 0);  // 30 minutes

bool success = userRepo->setLockedUntil(userId, lockedUntil);
if (success) {
    std::cout << "Account locked until: " 
              << Poco::DateTimeFormatter::format(lockedUntil, "%Y-%m-%d %H:%M:%S") 
              << std::endl;
}
```

### Getting Password Hash

```cpp
int userId = 1;
std::string passwordHash = userRepo->getPasswordHash(userId);

if (!passwordHash.empty()) {
    // Use for password verification
    PasswordHasher hasher;
    bool valid = hasher.verify("user_password", passwordHash);
}
```

## Complete Example: User Registration and Login

```cpp
#include "UserRepository.h"
#include "UserIdentity.h"
#include "PasswordHasher.h"
#include "DatabaseConnection.h"

// Setup
auto db = std::make_shared<DatabaseConnection>("SQLite", "auth.db");
auto userRepo = std::make_shared<UserRepository>(db);
auto hasher = std::make_shared<PasswordHasher>();

// Registration
void registerUser(const std::string& username, 
                  const std::string& email, 
                  const std::string& password) {
    // Check if user already exists
    auto existingUser = userRepo->findByIdentifier(username);
    if (existingUser) {
        throw std::runtime_error("Username or email already exists");
    }
    
    // Create new user
    UserIdentity newUser(0, username, email);
    std::string passwordHash = hasher->hash(password);
    
    bool success = userRepo->create(newUser, passwordHash);
    if (!success) {
        throw std::runtime_error("Failed to create user");
    }
    
    std::cout << "User registered successfully" << std::endl;
}

// Login
std::shared_ptr<UserIdentity> loginUser(const std::string& identifier, 
                                        const std::string& password) {
    // Find user
    auto user = userRepo->findByIdentifier(identifier);
    if (!user) {
        throw std::runtime_error("Invalid credentials");
    }
    
    // Check account state
    if (user->isDisabled()) {
        throw std::runtime_error("Account is disabled");
    }
    
    if (user->isLocked()) {
        // Check if soft lock has expired
        Poco::DateTime now;
        if (user->getLockedUntil() > now) {
            throw std::runtime_error("Account is locked");
        }
    }
    
    // Verify password
    std::string passwordHash = userRepo->getPasswordHash(user->getId());
    if (!hasher->verify(password, passwordHash)) {
        throw std::runtime_error("Invalid credentials");
    }
    
    return user;
}

// Usage
int main() {
    try {
        // Register
        registerUser("alice", "alice@example.com", "secure_password123");
        
        // Login
        auto user = loginUser("alice", "secure_password123");
        std::cout << "Logged in as: " << user->getUsername() << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    
    return 0;
}
```

## Error Handling

All methods throw `std::runtime_error` exceptions on database errors. Always wrap repository calls in try-catch blocks:

```cpp
try {
    auto user = userRepo->findById(1);
    // Process user
} catch (const std::runtime_error& e) {
    std::cerr << "Database error: " << e.what() << std::endl;
}
```

## Database Schema Requirements

The UserRepository expects the following table structure:

```sql
CREATE TABLE users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username VARCHAR(255) NOT NULL UNIQUE,
    email VARCHAR(255) NOT NULL UNIQUE,
    password_hash VARCHAR(255) NOT NULL,
    active BOOLEAN DEFAULT 1,
    locked BOOLEAN DEFAULT 0,
    disabled BOOLEAN DEFAULT 0,
    locked_until DATETIME NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_users_username ON users(username);
CREATE INDEX idx_users_email ON users(email);
```

## Best Practices

1. **Always hash passwords** before passing to `create()` or `updatePasswordHash()`
2. **Use findByIdentifier()** for login flows to support both username and email
3. **Check account state** (disabled, locked) before allowing authentication
4. **Handle soft locks** by checking if `lockedUntil` has expired
5. **Wrap all calls in try-catch** to handle database errors gracefully
6. **Use shared_ptr** for UserIdentity objects to manage memory safely

## Integration with Authentication System

The UserRepository is typically used by:
- **CredentialValidator**: To find users and verify passwords
- **AuthenticationService**: To manage user sessions and authentication state
- **Registration Controllers**: To create new user accounts
- **Account Management**: To update passwords and account states

## Thread Safety

The UserRepository is thread-safe when using a properly configured DatabaseConnection with connection pooling. Each operation acquires a connection from the pool, performs the operation, and releases it back.

## Performance Considerations

- Username and email columns are indexed for fast lookups
- Use `findByIdentifier()` instead of separate username/email queries
- Connection pooling in DatabaseConnection improves performance under load
- Consider caching frequently accessed user data at the application level
