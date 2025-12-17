# Authentication System Setup Guide

This guide walks you through setting up the authentication system database schema for the Poco Web Framework.

## Quick Start

### Option 1: Fresh Installation

If you're starting with a new database:

```bash
# Create database and apply schema
sqlite3 app.db < auth_schema.sql

# Verify installation
sqlite3 app.db < test_auth_schema.sql
```

### Option 2: Migrate Existing Database

If you already have a users table:

```bash
# Apply migration
sqlite3 app.db < auth_migration.sql

# Verify migration
sqlite3 app.db < test_auth_schema.sql
```

## What Gets Created

The authentication system adds the following to your database:

### 1. Enhanced Users Table

Extends the existing users table with authentication fields:
- `active` - Whether the account is active
- `locked` - Whether the account is locked
- `disabled` - Whether the account is disabled
- `locked_until` - Temporary lock expiration timestamp

### 2. Remember Me Tokens Table

Stores hashed tokens for persistent authentication:
- Tokens are cryptographically secure random values
- Only hashed versions are stored in the database
- Tokens expire after a configurable period (default: 30 days)
- Tokens are automatically deleted when users are deleted (CASCADE)

### 3. Login Attempts Table

Tracks failed login attempts for rate limiting:
- Records attempts by IP address and username
- Supports exponential backoff for brute force protection
- Automatically cleaned up after configured timeout

### 4. Authentication Audit Log Table (Optional)

Records all authentication events:
- Login successes and failures
- Logout events
- Account state changes
- Includes IP address, user agent, and metadata
- User ID set to NULL when user is deleted (SET NULL)

## Requirements Validation

The schema validates the following requirements from the authentication specification:

| Requirement | Table/Column | Description |
|-------------|--------------|-------------|
| 1.1 | users.id | Unique user identifier |
| 1.2 | users.username, users.email | Unique login identifiers |
| 1.3 | users.password_hash | Secure password storage |
| 1.5 | users.active, locked, disabled | Account state flags |
| 7.2 | remember_me_tokens.token_hash | Hashed token storage |
| 7.3 | remember_me_tokens.user_id, expires_at | Token association |
| 9.1 | login_attempts.ip_address | IP-based rate limiting |
| 9.2 | login_attempts.username | Username-based rate limiting |

## Database Support

### SQLite (Default)

The provided schema uses SQLite syntax:
- `INTEGER PRIMARY KEY AUTOINCREMENT` for auto-increment IDs
- `BOOLEAN` stored as INTEGER (0 or 1)
- `DATETIME` for timestamps
- Requires `PRAGMA foreign_keys = ON;` for foreign key constraints

### MySQL

To use with MySQL, modify:
```sql
-- Change auto-increment syntax
id INT AUTO_INCREMENT PRIMARY KEY

-- Change boolean type
active TINYINT(1) DEFAULT 1

-- Add engine specification
ENGINE=InnoDB
```

### PostgreSQL

To use with PostgreSQL, modify:
```sql
-- Change auto-increment syntax
id SERIAL PRIMARY KEY

-- Boolean type is native (no change needed)
active BOOLEAN DEFAULT true

-- Use TIMESTAMP instead of DATETIME
created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
```

## Indexes

All critical lookup columns are indexed for performance:

**Users Table:**
- `idx_users_username` - Fast username lookups
- `idx_users_email` - Fast email lookups

**Remember Me Tokens:**
- `idx_remember_me_tokens_user_id` - Fast user token lookups
- `idx_remember_me_tokens_expires_at` - Fast expired token cleanup

**Login Attempts:**
- `idx_login_attempts_ip_address` - Fast IP-based rate limit checks
- `idx_login_attempts_username` - Fast username-based rate limit checks
- `idx_login_attempts_last_attempt` - Fast cleanup of old attempts

**Audit Log:**
- `idx_auth_audit_log_user_id` - Fast user event lookups
- `idx_auth_audit_log_event_type` - Fast event type filtering
- `idx_auth_audit_log_created_at` - Fast time-based queries

## Foreign Key Constraints

The schema uses foreign key constraints to maintain data integrity:

**remember_me_tokens.user_id → users.id**
- `ON DELETE CASCADE` - Tokens are deleted when user is deleted
- Ensures no orphaned tokens remain in the database

**auth_audit_log.user_id → users.id**
- `ON DELETE SET NULL` - Audit logs are preserved when user is deleted
- Maintains audit trail even after user deletion

## Testing the Schema

Run the test script to verify everything is working:

```bash
sqlite3 app.db < test_auth_schema.sql
```

The test script validates:
1. All tables exist
2. All indexes exist
3. Table structures are correct
4. Foreign key constraints work
5. Unique constraints are enforced
6. Cascade deletes work properly
7. SET NULL on delete works properly

## Maintenance

### Cleanup Expired Tokens

Run periodically (e.g., daily cron job):

```sql
DELETE FROM remember_me_tokens WHERE expires_at < datetime('now');
```

### Cleanup Old Login Attempts

Run periodically to remove old attempt records:

```sql
DELETE FROM login_attempts 
WHERE last_attempt < datetime('now', '-1 day') 
AND locked_until IS NULL;
```

### Cleanup Old Audit Logs

Run periodically based on retention policy:

```sql
-- Keep 90 days of logs
DELETE FROM auth_audit_log 
WHERE created_at < datetime('now', '-90 days');
```

### Unlock Expired Account Locks

Run periodically to automatically unlock accounts:

```sql
UPDATE users 
SET locked = 0, locked_until = NULL 
WHERE locked = 1 AND locked_until < datetime('now');
```

## Security Best Practices

1. **Enable Foreign Keys**: Always run `PRAGMA foreign_keys = ON;` in SQLite
2. **Use Prepared Statements**: Prevent SQL injection attacks
3. **Hash Passwords**: Never store plaintext passwords (use bcrypt/Argon2)
4. **Hash Tokens**: Never store plaintext remember-me tokens
5. **Limit IP Storage**: Consider data retention policies for IP addresses
6. **Rotate Audit Logs**: Implement log rotation to manage database size
7. **Backup Regularly**: Maintain regular database backups
8. **Monitor Attempts**: Set up alerts for unusual login attempt patterns

## Configuration

After setting up the database, configure authentication in your application config file.

### Create config/auth.yaml

```yaml
authentication:
  session:
    key_name: "user_id"
  
  cookie:
    remember_me_name: "remember_me"
    remember_me_lifetime: 2592000  # 30 days in seconds
    secure: true
    http_only: true
  
  password:
    algorithm: "bcrypt"  # or "argon2"
    cost: 12  # bcrypt cost factor (higher = more secure but slower)
  
  routes:
    login: "/login"
    logout: "/logout"
    post_login_redirect: "/dashboard"
    post_logout_redirect: "/"
  
  rate_limiting:
    max_attempts: 5
    backoff_strategy: "exponential"  # or "linear"
    reset_timeout: 900  # 15 minutes in seconds
  
  account:
    soft_lock_duration: 1800  # 30 minutes in seconds
```

### Configuration Options Explained

**Session Settings:**
- `key_name`: Session key used to store authenticated user ID

**Cookie Settings:**
- `remember_me_name`: Name of the remember-me cookie
- `remember_me_lifetime`: How long remember-me tokens last (seconds)
- `secure`: Only send cookie over HTTPS (set to false for development)
- `http_only`: Prevent JavaScript access to cookie (security feature)

**Password Settings:**
- `algorithm`: Hashing algorithm (bcrypt or argon2)
- `cost`: Computational cost factor (10-14 recommended, higher = slower but more secure)

**Route Settings:**
- `login`: URL of the login page
- `logout`: URL of the logout endpoint
- `post_login_redirect`: Where to redirect after successful login
- `post_logout_redirect`: Where to redirect after logout

**Rate Limiting:**
- `max_attempts`: Failed login attempts before rate limiting kicks in
- `backoff_strategy`: How delays increase (exponential or linear)
- `reset_timeout`: How long until attempt counters reset (seconds)

**Account Settings:**
- `soft_lock_duration`: How long accounts are locked after too many failed attempts

## Service Registration

Authentication services must be registered in your application's service container. The framework automatically registers all authentication services when you call `Application::setupServices()`.

### Registered Services

The following services are automatically registered:

1. **AuthConfig** - Loads and validates authentication configuration
2. **PasswordHasher** - Secure password hashing with bcrypt/Argon2
3. **UserRepository** - User persistence and retrieval
4. **CredentialValidator** - Credential verification and account state checking
5. **RateLimiter** - Brute force protection
6. **RememberMeTokenRepository** - Persistent authentication tokens
7. **CSRFProtection** - Cross-site request forgery protection
8. **AuthEventDispatcher** - Authentication event hooks
9. **AuthenticationService** - Main authentication orchestration

### Manual Registration (if needed)

If you need to manually register services or customize them:

```cpp
#include "Application.h"
#include "AuthenticationService.h"
#include "PasswordHasher.h"
#include "UserRepository.h"

void setupCustomAuthentication(Application& app) {
    auto container = app.getServiceContainer();
    
    // Register custom password hasher with specific settings
    container->registerService<PasswordHasher>("passwordHasher", []() {
        return std::make_shared<PasswordHasher>(
            PasswordHasher::Algorithm::ARGON2, 
            14  // Higher cost for extra security
        );
    });
    
    // Other services will use default registration
}
```

## Protecting Routes with Middleware

Once authentication is set up, protect routes by applying authentication middleware.

### Example: Protecting Routes

```cpp
#include "Application.h"
#include "AuthenticationMiddleware.h"

int main() {
    Application app;
    
    // Public routes (no authentication required)
    app.route("GET", "/", "HomeController", "index");
    app.route("GET", "/about", "HomeController", "about");
    app.route("GET", "/login", "LoginController", "showLoginForm");
    app.route("POST", "/login", "LoginController", "processLogin");
    
    // Create authentication middleware
    auto authMiddleware = [&app](Request& request, Response& response) -> bool {
        auto container = app.getServiceContainer();
        auto authService = container->resolve<AuthenticationService>("authenticationService");
        auto sessionMgr = container->resolve<SessionManager>("sessionManager");
        
        AuthenticationMiddleware middleware(authService, sessionMgr, "/login");
        return middleware.handleRequest(request, response);
    };
    
    // Protected routes (authentication required)
    app.route("GET", "/dashboard", "DashboardController", "index", {authMiddleware});
    app.route("GET", "/profile", "ProfileController", "show", {authMiddleware});
    app.route("GET", "/admin", "AdminController", "index", {authMiddleware});
    app.route("POST", "/logout", "LoginController", "processLogout", {authMiddleware});
    
    app.run();
    return 0;
}
```

### Accessing Authenticated User in Controllers

In your controllers, retrieve the authenticated user:

```cpp
#include "BaseController.h"
#include "AuthenticationMiddleware.h"

class DashboardController : public BaseController {
public:
    void index() {
        // Get authenticated user
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        if (user) {
            // User is authenticated
            _response->setVar("username", user->getUsername());
            _response->setVar("email", user->getEmail());
            render("dashboard");
        } else {
            // Should not happen if middleware is working
            _response->redirect("/login");
        }
    }
};
```

## Creating Your First User

After setup, create a test user:

```cpp
#include "UserRepository.h"
#include "PasswordHasher.h"
#include "UserIdentity.h"

void createTestUser(Application& app) {
    auto container = app.getServiceContainer();
    auto userRepo = container->resolve<UserRepository>("userRepository");
    auto hasher = container->resolve<PasswordHasher>("passwordHasher");
    
    // Create user identity
    UserIdentity user(0, "testuser", "test@example.com");
    user.setActive(true);
    
    // Hash password
    std::string passwordHash = hasher->hash("password123");
    
    // Save to database
    userRepo->create(user, passwordHash);
    
    std::cout << "Test user created: testuser / password123" << std::endl;
}
```

Or use SQL directly:

```sql
-- Hash the password first using your PasswordHasher
-- This is just an example - use the actual hash from your hasher
INSERT INTO users (username, email, password_hash, active, locked, disabled)
VALUES ('testuser', 'test@example.com', '$2b$12$...', 1, 0, 0);
```

## Testing Your Setup

### 1. Start Your Application

```bash
cd build
./your_application
```

### 2. Test Login Flow

```bash
# Try accessing protected route (should redirect to login)
curl -i http://localhost:8080/dashboard

# Login
curl -i -X POST http://localhost:8080/login \
  -H "Content-Type: application/x-www-form-urlencoded" \
  -d "identifier=testuser&password=password123&csrf_token=..."

# Access protected route with session cookie
curl -i http://localhost:8080/dashboard \
  -H "Cookie: session_id=..."
```

### 3. Test Remember-Me

```bash
# Login with remember-me
curl -i -X POST http://localhost:8080/login \
  -H "Content-Type: application/x-www-form-urlencoded" \
  -d "identifier=testuser&password=password123&remember_me=1&csrf_token=..."

# Access protected route with remember-me cookie (no session)
curl -i http://localhost:8080/dashboard \
  -H "Cookie: remember_me=..."
```

### 4. Test Rate Limiting

```bash
# Make multiple failed login attempts
for i in {1..6}; do
  curl -X POST http://localhost:8080/login \
    -d "identifier=testuser&password=wrong&csrf_token=..."
  echo "Attempt $i"
done

# Should see rate limit error after 5 attempts
```

## Next Steps

After setting up authentication:

1. **Customize Login Views** - Create your own login form templates
2. **Add Event Handlers** - Register custom handlers for authentication events
3. **Implement Password Reset** - Add password reset functionality
4. **Add User Registration** - Create user registration flow
5. **Configure Email Notifications** - Send emails on security events
6. **Set Up Monitoring** - Monitor authentication events and failed attempts
7. **Review Security Settings** - Adjust rate limits, session timeouts, etc.

## Troubleshooting

### Foreign Keys Not Working

SQLite requires foreign keys to be explicitly enabled:
```sql
PRAGMA foreign_keys = ON;
```

### Migration Fails on Existing Table

If ALTER TABLE fails, you may need to:
1. Create a new table with the correct schema
2. Copy data from old table to new table
3. Drop old table and rename new table

### Unique Constraint Violations

Check for duplicate usernames or emails before migration:
```sql
SELECT username, COUNT(*) FROM users GROUP BY username HAVING COUNT(*) > 1;
SELECT email, COUNT(*) FROM users GROUP BY email HAVING COUNT(*) > 1;
```

## Files Reference

- `auth_schema.sql` - Complete schema for fresh installation
- `auth_migration.sql` - Migration script for existing databases
- `test_auth_schema.sql` - Test script to verify installation
- `AUTH_SCHEMA_README.md` - Detailed schema documentation
- `AUTHENTICATION_SETUP.md` - This setup guide

## Support

For more information:
- Design Document: `.kiro/specs/authentication/design.md`
- Requirements: `.kiro/specs/authentication/requirements.md`
- Implementation Tasks: `.kiro/specs/authentication/tasks.md`
