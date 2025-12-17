-- Authentication System Migration Script
-- This script migrates an existing database to support the authentication system
-- Run this if you already have a users table and want to add authentication support

-- Enable foreign key constraints (SQLite specific)
PRAGMA foreign_keys = ON;

-- Step 1: Add authentication fields to existing users table
-- These fields track account state and security status

-- Add active flag (default to 1 for existing users)
ALTER TABLE users ADD COLUMN active BOOLEAN DEFAULT 1;

-- Add locked flag (default to 0 for existing users)
ALTER TABLE users ADD COLUMN locked BOOLEAN DEFAULT 0;

-- Add disabled flag (default to 0 for existing users)
ALTER TABLE users ADD COLUMN disabled BOOLEAN DEFAULT 0;

-- Add locked_until timestamp for temporary locks
ALTER TABLE users ADD COLUMN locked_until DATETIME NULL;

-- Step 2: Ensure password_hash column exists and is NOT NULL
-- If your existing users table has password_hash as nullable, you may need to:
-- 1. Update existing records to have a password hash
-- 2. Then alter the column to be NOT NULL
-- Note: SQLite doesn't support ALTER COLUMN, so this may require table recreation

-- Step 3: Create remember_me_tokens table
CREATE TABLE IF NOT EXISTS remember_me_tokens (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    token_hash VARCHAR(255) NOT NULL,
    expires_at DATETIME NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_remember_me_tokens_user_id ON remember_me_tokens(user_id);
CREATE INDEX IF NOT EXISTS idx_remember_me_tokens_expires_at ON remember_me_tokens(expires_at);

-- Step 4: Create login_attempts table
CREATE TABLE IF NOT EXISTS login_attempts (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    ip_address VARCHAR(45) NOT NULL,
    username VARCHAR(255),
    attempt_count INTEGER DEFAULT 1,
    last_attempt DATETIME DEFAULT CURRENT_TIMESTAMP,
    locked_until DATETIME NULL
);

CREATE INDEX IF NOT EXISTS idx_login_attempts_ip_address ON login_attempts(ip_address);
CREATE INDEX IF NOT EXISTS idx_login_attempts_username ON login_attempts(username);
CREATE INDEX IF NOT EXISTS idx_login_attempts_last_attempt ON login_attempts(last_attempt);

-- Step 5: Create auth_audit_log table (optional)
CREATE TABLE IF NOT EXISTS auth_audit_log (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER,
    event_type VARCHAR(50) NOT NULL,
    ip_address VARCHAR(45),
    user_agent TEXT,
    metadata TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL
);

CREATE INDEX IF NOT EXISTS idx_auth_audit_log_user_id ON auth_audit_log(user_id);
CREATE INDEX IF NOT EXISTS idx_auth_audit_log_event_type ON auth_audit_log(event_type);
CREATE INDEX IF NOT EXISTS idx_auth_audit_log_created_at ON auth_audit_log(created_at);

-- Step 6: Initialize existing users with default authentication state
-- Set all existing users to active state
UPDATE users SET active = 1 WHERE active IS NULL;
UPDATE users SET locked = 0 WHERE locked IS NULL;
UPDATE users SET disabled = 0 WHERE disabled IS NULL;

-- Migration complete
-- Next steps:
-- 1. Update existing password hashes to use bcrypt/Argon2 if they use a different algorithm
-- 2. Configure authentication settings in your application config file
-- 3. Register authentication services in your application bootstrap
-- 4. Add authentication middleware to protected routes
