-- Authorization System Database Schema
-- This file contains the table definitions for the authorization system
-- It provides Role-Based Access Control (RBAC), direct permissions, ownership tracking, and audit logging

-- Roles table
-- Stores role definitions with unique names
CREATE TABLE IF NOT EXISTS roles (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(255) UNIQUE NOT NULL,
    description TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- Create index for role name lookups
CREATE INDEX IF NOT EXISTS idx_roles_name ON roles(name);

-- Permissions table
-- Stores permission definitions (e.g., "posts.create", "users.delete")
CREATE TABLE IF NOT EXISTS permissions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(255) UNIQUE NOT NULL,
    description TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- Create index for permission name lookups
CREATE INDEX IF NOT EXISTS idx_permissions_name ON permissions(name);

-- Role-Permissions junction table
-- Associates permissions with roles (many-to-many relationship)
CREATE TABLE IF NOT EXISTS role_permissions (
    role_id INTEGER NOT NULL,
    permission_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (role_id, permission_id),
    FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE,
    FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
);

-- Create indexes for role-permission lookups
CREATE INDEX IF NOT EXISTS idx_role_permissions_role_id ON role_permissions(role_id);
CREATE INDEX IF NOT EXISTS idx_role_permissions_permission_id ON role_permissions(permission_id);

-- User-Roles junction table
-- Assigns roles to users (many-to-many relationship)
CREATE TABLE IF NOT EXISTS user_roles (
    user_id INTEGER NOT NULL,
    role_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id, role_id),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE
);

-- Create indexes for user-role lookups
CREATE INDEX IF NOT EXISTS idx_user_roles_user_id ON user_roles(user_id);
CREATE INDEX IF NOT EXISTS idx_user_roles_role_id ON user_roles(role_id);

-- User-Permissions table (direct permissions)
-- Assigns permissions directly to users, bypassing roles
CREATE TABLE IF NOT EXISTS user_permissions (
    user_id INTEGER NOT NULL,
    permission_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id, permission_id),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
);

-- Create indexes for user-permission lookups
CREATE INDEX IF NOT EXISTS idx_user_permissions_user_id ON user_permissions(user_id);
CREATE INDEX IF NOT EXISTS idx_user_permissions_permission_id ON user_permissions(permission_id);

-- Resource Ownership table
-- Tracks ownership of resources for ownership-based authorization
CREATE TABLE IF NOT EXISTS resource_ownership (
    resource_type VARCHAR(255) NOT NULL,
    resource_id INTEGER NOT NULL,
    owner_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (resource_type, resource_id),
    FOREIGN KEY (owner_id) REFERENCES users(id) ON DELETE CASCADE
);

-- Create indexes for ownership lookups
CREATE INDEX IF NOT EXISTS idx_resource_ownership_owner_id ON resource_ownership(owner_id);
CREATE INDEX IF NOT EXISTS idx_resource_ownership_resource_type ON resource_ownership(resource_type);
CREATE INDEX IF NOT EXISTS idx_resource_ownership_composite ON resource_ownership(resource_type, resource_id);

-- Authorization Audit Log table
-- Records all authorization decisions for security monitoring and compliance
CREATE TABLE IF NOT EXISTS authorization_audit_log (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER,
    username VARCHAR(255),
    permission VARCHAR(255) NOT NULL,
    resource_type VARCHAR(255),
    resource_id INTEGER,
    granted BOOLEAN NOT NULL,
    reason TEXT,
    ip_address VARCHAR(45),
    user_agent TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL
);

-- Create indexes for audit log queries
CREATE INDEX IF NOT EXISTS idx_authorization_audit_log_user_id ON authorization_audit_log(user_id);
CREATE INDEX IF NOT EXISTS idx_authorization_audit_log_permission ON authorization_audit_log(permission);
CREATE INDEX IF NOT EXISTS idx_authorization_audit_log_granted ON authorization_audit_log(granted);
CREATE INDEX IF NOT EXISTS idx_authorization_audit_log_created_at ON authorization_audit_log(created_at);
CREATE INDEX IF NOT EXISTS idx_authorization_audit_log_resource ON authorization_audit_log(resource_type, resource_id);

-- Sample roles and permissions for testing
-- These can be customized based on your application's needs

INSERT OR IGNORE INTO roles (id, name, description) VALUES
(1, 'admin', 'Administrator with full system access'),
(2, 'editor', 'Content editor with create and update permissions'),
(3, 'viewer', 'Read-only access to content');

INSERT OR IGNORE INTO permissions (id, name, description) VALUES
(1, 'posts.create', 'Create new posts'),
(2, 'posts.read', 'Read posts'),
(3, 'posts.update', 'Update existing posts'),
(4, 'posts.delete', 'Delete posts'),
(5, 'users.create', 'Create new users'),
(6, 'users.read', 'Read user information'),
(7, 'users.update', 'Update user information'),
(8, 'users.delete', 'Delete users'),
(9, 'posts.*', 'All post permissions (wildcard)'),
(10, 'users.*', 'All user permissions (wildcard)');

-- Assign permissions to roles
INSERT OR IGNORE INTO role_permissions (role_id, permission_id) VALUES
-- Admin has all permissions
(1, 1), (1, 2), (1, 3), (1, 4), (1, 5), (1, 6), (1, 7), (1, 8),
-- Editor has post permissions
(2, 1), (2, 2), (2, 3), (2, 6),
-- Viewer has read-only permissions
(3, 2), (3, 6);

-- Notes:
-- 1. This schema uses SQLite syntax (INTEGER PRIMARY KEY AUTOINCREMENT)
-- 2. For MySQL, use: id INT AUTO_INCREMENT PRIMARY KEY, and TINYINT(1) for BOOLEAN
-- 3. For PostgreSQL, use: id SERIAL PRIMARY KEY, and BOOLEAN type is native
-- 4. The VARCHAR(45) for ip_address supports both IPv4 and IPv6 addresses
-- 5. Foreign key constraints require PRAGMA foreign_keys = ON; in SQLite
-- 6. The resource_type and resource_id combination allows tracking ownership of any resource
-- 7. Permission names follow the "resource.action" convention (e.g., "posts.create")
-- 8. Wildcard permissions (e.g., "posts.*") grant all actions on a resource type
-- 9. Consider partitioning authorization_audit_log by date for large-scale deployments
-- 10. The audit log uses ON DELETE SET NULL for user_id to preserve logs even after user deletion
-- 11. All junction tables use composite primary keys for efficient lookups
-- 12. Indexes are optimized for common query patterns (user lookups, permission checks, audit queries)
