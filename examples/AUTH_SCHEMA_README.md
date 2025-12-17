# Authentication System Database Schema

This document describes the database schema for the Poco Web Framework authentication system.

## Overview

The authentication system uses four main tables:

1. **users** - Stores user identities and account state
2. **remember_me_tokens** - Manages persistent authentication tokens
3. **login_attempts** - Tracks failed login attempts for rate limiting
4. **auth_audit_log** - Records authentication events (optional)

## Installation

### Fresh Installation

If you're setting up a new database, use the complete schema:

```bash
sqlite3 your_database.db < auth_schema.sql
```

### Migrating Existing Database

If you already have a users table, use the migration script:

```bash
sqlite3 your_database.db < auth_migration.sql
```

## Table Descriptions

### users

Stores user identities with authentication credentials and account state.

| Column | Type | Description |
|--------|------|-------------|
| id | INTEGER | Primary key, auto-increment |
| username | VARCHAR(255) | Unique username for login |
| email | VARCHAR(255) | Unique email address |
| password_hash | VARCHAR(255) | Bcrypt/Argon2 hashed password |
| active | BOOLEAN | Whether account is active (default: 1) |
| locked | BOOLEAN | Whether account is locked (default: 0) |
| disabled | BOOLEAN | Whether account is disabled (default: 0) |
| locked_until | DATETIME | Temporary lock expiration time |
| created_at | DATETIME | Account creation timestamp |
| updated_at | DATETIME | Last update timestamp |

**Indexes:**
- `idx_users_username` on username
- `idx_users_email` on email

**Requirements Validated:**
- 1.1: Unique identifier (id)
- 1.2: Unique login identifier (username, email)
- 1.3: Password hash storage
- 1.5: Account state flags

### remember_me_tokens

Stores hashed tokens for persistent "remember me" authentication.

| Column | Type | Description |
|--------|------|-------------|
| id | INTEGER | Primary key, auto-increment |
| user_id | INTEGER | Foreign key to users.id |
| token_hash | VARCHAR(255) | Hashed token value |
| expires_at | DATETIME | Token expiration timestamp |
| created_at | DATETIME | Token creation timestamp |

**Indexes:**
- `idx_remember_me_tokens_user_id` on user_id
- `idx_remember_me_tokens_expires_at` on expires_at

**Foreign Keys:**
- user_id references users(id) ON DELETE CASCADE

**Requirements Validated:**
- 7.2: Token hash storage
- 7.3: Token association with user and expiration

### login_attempts

Tracks failed login attempts for rate limiting and brute force protection.

| Column | Type | Description |
|--------|------|-------------|
| id | INTEGER | Primary key, auto-increment |
| ip_address | VARCHAR(45) | Source IP address (IPv4/IPv6) |
| username | VARCHAR(255) | Attempted username |
| attempt_count | INTEGER | Number of failed attempts |
| last_attempt | DATETIME | Timestamp of last attempt |
| locked_until | DATETIME | Rate limit expiration time |

**Indexes:**
- `idx_login_attempts_ip_address` on ip_address
- `idx_login_attempts_username` on username
- `idx_login_attempts_last_attempt` on last_attempt

**Requirements Validated:**
- 9.1: IP-based attempt tracking
- 9.2: Username-based attempt tracking

### auth_audit_log (Optional)

Records authentication events for security monitoring and compliance.

| Column | Type | Description |
|--------|------|-------------|
| id | INTEGER | Primary key, auto-increment |
| user_id | INTEGER | Foreign key to users.id (nullable) |
| event_type | VARCHAR(50) | Event type (LOGIN_SUCCESS, etc.) |
| ip_address | VARCHAR(45) | Source IP address |
| user_agent | TEXT | Browser user agent string |
| metadata | TEXT | JSON-encoded event details |
| created_at | DATETIME | Event timestamp |

**Indexes:**
- `idx_auth_audit_log_user_id` on user_id
- `idx_auth_audit_log_event_type` on event_type
- `idx_auth_audit_log_created_at` on created_at

**Foreign Keys:**
- user_id references users(id) ON DELETE SET NULL

## Database-Specific Notes

### SQLite

- Uses `INTEGER PRIMARY KEY AUTOINCREMENT`
- BOOLEAN stored as INTEGER (0 or 1)
- Requires `PRAGMA foreign_keys = ON;` for foreign key constraints
- VARCHAR(45) for IP addresses supports both IPv4 and IPv6

### MySQL

For MySQL, modify the schema:
- Use `INT AUTO_INCREMENT PRIMARY KEY`
- Use `TINYINT(1)` for BOOLEAN columns
- Use `ENGINE=InnoDB` for foreign key support

### PostgreSQL

For PostgreSQL, modify the schema:
- Use `SERIAL PRIMARY KEY`
- BOOLEAN type is native
- Use `TIMESTAMP` instead of DATETIME

## Security Considerations

1. **Password Storage**: Never store plaintext passwords. Always use bcrypt or Argon2.
2. **Token Hashing**: Remember-me tokens must be hashed before storage.
3. **IP Address Privacy**: Consider data retention policies for IP addresses.
4. **Audit Log Retention**: Implement log rotation for auth_audit_log.
5. **Foreign Keys**: Enable foreign key constraints to maintain referential integrity.

## Maintenance Tasks

### Cleanup Expired Tokens

```sql
DELETE FROM remember_me_tokens WHERE expires_at < datetime('now');
```

### Cleanup Old Login Attempts

```sql
DELETE FROM login_attempts 
WHERE last_attempt < datetime('now', '-1 day') 
AND locked_until IS NULL;
```

### Cleanup Old Audit Logs

```sql
DELETE FROM auth_audit_log WHERE created_at < datetime('now', '-90 days');
```

### Unlock Expired Account Locks

```sql
UPDATE users 
SET locked = 0, locked_until = NULL 
WHERE locked = 1 AND locked_until < datetime('now');
```

## Performance Optimization

1. **Indexes**: All critical lookup columns are indexed
2. **Partitioning**: Consider partitioning auth_audit_log by date for large datasets
3. **Archiving**: Archive old audit logs to separate tables
4. **Connection Pooling**: Use connection pooling for high-traffic applications
5. **Caching**: Cache user lookups and rate limit checks in Redis/Memcached

## Example Queries

### Create a New User

```sql
INSERT INTO users (username, email, password_hash, active, locked, disabled)
VALUES ('john_doe', 'john@example.com', '$2b$12$...', 1, 0, 0);
```

### Find User by Username or Email

```sql
SELECT * FROM users 
WHERE (username = 'john_doe' OR email = 'john@example.com')
AND active = 1 AND locked = 0 AND disabled = 0;
```

### Record Failed Login Attempt

```sql
INSERT INTO login_attempts (ip_address, username, attempt_count, last_attempt)
VALUES ('192.168.1.1', 'john_doe', 1, datetime('now'))
ON CONFLICT(ip_address, username) DO UPDATE SET
    attempt_count = attempt_count + 1,
    last_attempt = datetime('now');
```

### Check Rate Limit

```sql
SELECT attempt_count, locked_until 
FROM login_attempts
WHERE ip_address = '192.168.1.1' OR username = 'john_doe'
ORDER BY attempt_count DESC LIMIT 1;
```

### Create Remember-Me Token

```sql
INSERT INTO remember_me_tokens (user_id, token_hash, expires_at)
VALUES (1, '$2b$12$...', datetime('now', '+30 days'));
```

### Log Authentication Event

```sql
INSERT INTO auth_audit_log (user_id, event_type, ip_address, user_agent, metadata)
VALUES (1, 'LOGIN_SUCCESS', '192.168.1.1', 'Mozilla/5.0...', '{"method":"password"}');
```

## Testing

To verify the schema is correctly installed:

```sql
-- Check all tables exist
SELECT name FROM sqlite_master WHERE type='table' 
AND name IN ('users', 'remember_me_tokens', 'login_attempts', 'auth_audit_log');

-- Check indexes exist
SELECT name FROM sqlite_master WHERE type='index' 
AND name LIKE 'idx_%';

-- Verify foreign key constraints
PRAGMA foreign_key_list(remember_me_tokens);
PRAGMA foreign_key_list(auth_audit_log);
```

## Next Steps

After setting up the database schema:

1. Implement the PasswordHasher class for secure password hashing
2. Create the UserRepository for database operations
3. Implement the authentication service components
4. Configure authentication settings in your application
5. Add authentication middleware to protected routes
6. Set up periodic cleanup jobs for expired tokens and attempts

## Support

For issues or questions about the authentication schema:
- Review the design document at `.kiro/specs/authentication/design.md`
- Check the requirements at `.kiro/specs/authentication/requirements.md`
- Refer to the implementation tasks at `.kiro/specs/authentication/tasks.md`
