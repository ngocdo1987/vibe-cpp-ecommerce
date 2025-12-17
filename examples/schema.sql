-- Database schema for Poco Web Framework Example Application
-- This file contains the table definitions for the example models

-- Users table
-- Demonstrates the Active Record pattern with the User model
CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username VARCHAR(255) NOT NULL UNIQUE,
    email VARCHAR(255) NOT NULL UNIQUE,
    password_hash VARCHAR(255),
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- Create indexes for common queries
CREATE INDEX IF NOT EXISTS idx_users_username ON users(username);
CREATE INDEX IF NOT EXISTS idx_users_email ON users(email);

-- Sessions table (for database session storage)
-- Used when session.driver is set to "database" in configuration
CREATE TABLE IF NOT EXISTS sessions (
    id VARCHAR(255) PRIMARY KEY,
    data TEXT,
    last_activity TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Create index for session cleanup queries
CREATE INDEX IF NOT EXISTS idx_sessions_last_activity ON sessions(last_activity);

-- Sample data for testing
INSERT OR IGNORE INTO users (id, username, email, password_hash, created_at) VALUES
(1, 'admin', 'admin@example.com', 'hashed_password_here', datetime('now')),
(2, 'john_doe', 'john@example.com', 'hashed_password_here', datetime('now')),
(3, 'jane_smith', 'jane@example.com', 'hashed_password_here', datetime('now'));

-- Notes:
-- 1. This schema uses SQLite syntax (INTEGER PRIMARY KEY AUTOINCREMENT)
-- 2. For MySQL, use: id INT AUTO_INCREMENT PRIMARY KEY
-- 3. For PostgreSQL, use: id SERIAL PRIMARY KEY
-- 4. Password hashing should be implemented in production applications
-- 5. The sessions table is optional if using file-based session storage
-- 6. For authentication system support, see auth_schema.sql or auth_migration.sql
