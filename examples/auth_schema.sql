-- Authentication System Database Schema
-- This file contains the table definitions for the authentication system
-- It extends the existing users table and adds authentication-specific tables

-- Extend users table with authentication fields
-- Note: If the users table already exists, you'll need to use ALTER TABLE statements
-- This CREATE TABLE statement includes all fields for a fresh installation

CREATE TABLE IF NOT EXISTS users (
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

-- Create indexes for common queries on users table
CREATE INDEX IF NOT EXISTS idx_users_username ON users(username);
CREATE INDEX IF NOT EXISTS idx_users_email ON users(email);

-- Remember Me Tokens table
-- Stores hashed tokens for persistent authentication across browser sessions
CREATE TABLE IF NOT EXISTS remember_me_tokens (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    token_hash VARCHAR(255) NOT NULL,
    expires_at DATETIME NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
);

-- Create indexes for token lookups and cleanup
CREATE INDEX IF NOT EXISTS idx_remember_me_tokens_user_id ON remember_me_tokens(user_id);
CREATE INDEX IF NOT EXISTS idx_remember_me_tokens_expires_at ON remember_me_tokens(expires_at);

-- Login Attempts table
-- Tracks failed login attempts for rate limiting and brute force protection
CREATE TABLE IF NOT EXISTS login_attempts (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    ip_address VARCHAR(45) NOT NULL,
    username VARCHAR(255),
    attempt_count INTEGER DEFAULT 1,
    last_attempt DATETIME DEFAULT CURRENT_TIMESTAMP,
    locked_until DATETIME NULL
);

-- Create indexes for rate limiting lookups
CREATE INDEX IF NOT EXISTS idx_login_attempts_ip_address ON login_attempts(ip_address);
CREATE INDEX IF NOT EXISTS idx_login_attempts_username ON login_attempts(username);
CREATE INDEX IF NOT EXISTS idx_login_attempts_last_attempt ON login_attempts(last_attempt);

-- Authentication Audit Log table (optional)
-- Records authentication events for security monitoring and compliance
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

-- Create indexes for audit log queries
CREATE INDEX IF NOT EXISTS idx_auth_audit_log_user_id ON auth_audit_log(user_id);
CREATE INDEX IF NOT EXISTS idx_auth_audit_log_event_type ON auth_audit_log(event_type);
CREATE INDEX IF NOT EXISTS idx_auth_audit_log_created_at ON auth_audit_log(created_at);

-- Migration statements for existing users table
-- Use these ALTER TABLE statements if you already have a users table without authentication fields
-- Uncomment and run these if needed:

-- ALTER TABLE users ADD COLUMN active BOOLEAN DEFAULT 1;
-- ALTER TABLE users ADD COLUMN locked BOOLEAN DEFAULT 0;
-- ALTER TABLE users ADD COLUMN disabled BOOLEAN DEFAULT 0;
-- ALTER TABLE users ADD COLUMN locked_until DATETIME NULL;

-- Notes:
-- 1. This schema uses SQLite syntax (INTEGER PRIMARY KEY AUTOINCREMENT)
-- 2. For MySQL, use: id INT AUTO_INCREMENT PRIMARY KEY, and TINYINT(1) for BOOLEAN
-- 3. For PostgreSQL, use: id SERIAL PRIMARY KEY, and BOOLEAN type is native
-- 4. The VARCHAR(45) for ip_address supports both IPv4 and IPv6 addresses
-- 5. The metadata column in auth_audit_log stores JSON-encoded event details
-- 6. Foreign key constraints require PRAGMA foreign_keys = ON; in SQLite
-- 7. Consider partitioning auth_audit_log by date for large-scale deployments
