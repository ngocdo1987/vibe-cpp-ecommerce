-- Complete Database Schema for Poco Web Framework with Ecommerce System
-- This file contains all table definitions including base framework and ecommerce tables
-- Run this file to set up a complete database from scratch

-- Enable foreign key constraints (required for SQLite)
PRAGMA foreign_keys = ON;

-- =============================================================================
-- BASE FRAMEWORK TABLES
-- =============================================================================

-- Users table
-- Core user management for authentication and authorization
CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username VARCHAR(255) NOT NULL UNIQUE,
    email VARCHAR(255) NOT NULL UNIQUE,
    password_hash VARCHAR(255),
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- Create indexes for users table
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

-- =============================================================================
-- ECOMMERCE SYSTEM TABLES
-- =============================================================================

-- Products table
-- Stores product information including SKU, pricing, inventory, and SEO data
CREATE TABLE IF NOT EXISTS products (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    sku VARCHAR(255) UNIQUE NOT NULL,
    name VARCHAR(255) NOT NULL,
    description TEXT,
    price DECIMAL(10,2) NOT NULL CHECK (price > 0),
    currency VARCHAR(3) DEFAULT 'USD',
    stock_quantity INTEGER DEFAULT 0 CHECK (stock_quantity >= 0),
    slug VARCHAR(255) UNIQUE NOT NULL,
    is_active BOOLEAN DEFAULT 1,
    is_deleted BOOLEAN DEFAULT 0,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- Create indexes for products table performance optimization
CREATE INDEX IF NOT EXISTS idx_products_sku ON products(sku);
CREATE INDEX IF NOT EXISTS idx_products_slug ON products(slug);
CREATE INDEX IF NOT EXISTS idx_products_active ON products(is_active);
CREATE INDEX IF NOT EXISTS idx_products_deleted ON products(is_deleted);
CREATE INDEX IF NOT EXISTS idx_products_created_at ON products(created_at);
CREATE INDEX IF NOT EXISTS idx_products_price ON products(price);
CREATE INDEX IF NOT EXISTS idx_products_stock ON products(stock_quantity);

-- Categories table
-- Stores hierarchical category structure with parent-child relationships
CREATE TABLE IF NOT EXISTS categories (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(255) NOT NULL,
    slug VARCHAR(255) UNIQUE NOT NULL,
    parent_id INTEGER DEFAULT NULL,
    position INTEGER DEFAULT 0,
    is_active BOOLEAN DEFAULT 1,
    is_deleted BOOLEAN DEFAULT 0,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (parent_id) REFERENCES categories(id) ON DELETE SET NULL
);

-- Create indexes for categories table performance optimization
CREATE INDEX IF NOT EXISTS idx_categories_slug ON categories(slug);
CREATE INDEX IF NOT EXISTS idx_categories_parent_id ON categories(parent_id);
CREATE INDEX IF NOT EXISTS idx_categories_active ON categories(is_active);
CREATE INDEX IF NOT EXISTS idx_categories_deleted ON categories(is_deleted);
CREATE INDEX IF NOT EXISTS idx_categories_position ON categories(position);
CREATE INDEX IF NOT EXISTS idx_categories_name ON categories(name);

-- Product Categories junction table
-- Many-to-many relationship between products and categories
CREATE TABLE IF NOT EXISTS product_categories (
    product_id INTEGER NOT NULL,
    category_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (product_id, category_id),
    FOREIGN KEY (product_id) REFERENCES products(id) ON DELETE CASCADE,
    FOREIGN KEY (category_id) REFERENCES categories(id) ON DELETE CASCADE
);

-- Create indexes for product_categories junction table
CREATE INDEX IF NOT EXISTS idx_product_categories_product_id ON product_categories(product_id);
CREATE INDEX IF NOT EXISTS idx_product_categories_category_id ON product_categories(category_id);

-- Ecommerce Audit Log table
-- Tracks all ecommerce operations for compliance and debugging
CREATE TABLE IF NOT EXISTS ecommerce_audit_log (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    entity_type VARCHAR(50) NOT NULL,
    entity_id INTEGER NOT NULL,
    action VARCHAR(50) NOT NULL,
    user_id INTEGER,
    username VARCHAR(255),
    changes TEXT,
    ip_address VARCHAR(45),
    user_agent TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL
);

-- Create indexes for ecommerce_audit_log table
CREATE INDEX IF NOT EXISTS idx_ecommerce_audit_entity ON ecommerce_audit_log(entity_type, entity_id);
CREATE INDEX IF NOT EXISTS idx_ecommerce_audit_user_id ON ecommerce_audit_log(user_id);
CREATE INDEX IF NOT EXISTS idx_ecommerce_audit_action ON ecommerce_audit_log(action);
CREATE INDEX IF NOT EXISTS idx_ecommerce_audit_created_at ON ecommerce_audit_log(created_at);

-- =============================================================================
-- SAMPLE DATA (Optional - for testing and development)
-- =============================================================================

-- Sample users
INSERT OR IGNORE INTO users (id, username, email, password_hash, created_at) VALUES
(1, 'admin', 'admin@example.com', 'hashed_password_here', datetime('now')),
(2, 'john_doe', 'john@example.com', 'hashed_password_here', datetime('now')),
(3, 'jane_smith', 'jane@example.com', 'hashed_password_here', datetime('now'));

-- Sample categories with hierarchy
INSERT OR IGNORE INTO categories (id, name, slug, parent_id, position) VALUES
(1, 'Electronics', 'electronics', NULL, 1),
(2, 'Clothing', 'clothing', NULL, 2),
(3, 'Books', 'books', NULL, 3),
(4, 'Smartphones', 'smartphones', 1, 1),
(5, 'Laptops', 'laptops', 1, 2),
(6, 'Tablets', 'tablets', 1, 3),
(7, 'Men''s Clothing', 'mens-clothing', 2, 1),
(8, 'Women''s Clothing', 'womens-clothing', 2, 2),
(9, 'Fiction', 'fiction', 3, 1),
(10, 'Non-Fiction', 'non-fiction', 3, 2);

-- Sample products
INSERT OR IGNORE INTO products (id, sku, name, description, price, currency, stock_quantity, slug) VALUES
(1, 'PHONE-001', 'Smartphone Pro Max', 'Latest flagship smartphone with advanced camera system', 999.99, 'USD', 50, 'smartphone-pro-max'),
(2, 'PHONE-002', 'Budget Smartphone', 'Affordable smartphone with essential features', 299.99, 'USD', 100, 'budget-smartphone'),
(3, 'LAPTOP-001', 'Gaming Laptop Ultra', 'High-performance gaming laptop with RTX graphics', 1899.99, 'USD', 25, 'gaming-laptop-ultra'),
(4, 'LAPTOP-002', 'Business Laptop', 'Professional laptop for business use', 899.99, 'USD', 40, 'business-laptop'),
(5, 'TABLET-001', 'Pro Tablet', 'Professional tablet with stylus support', 599.99, 'USD', 30, 'pro-tablet');

-- Sample product-category associations
INSERT OR IGNORE INTO product_categories (product_id, category_id) VALUES
(1, 4), -- Smartphone Pro Max -> Smartphones
(2, 4), -- Budget Smartphone -> Smartphones
(3, 5), -- Gaming Laptop Ultra -> Laptops
(4, 5), -- Business Laptop -> Laptops
(5, 6); -- Pro Tablet -> Tablets

-- =============================================================================
-- SCHEMA VERIFICATION
-- =============================================================================

-- Verify all tables were created successfully
SELECT 'Schema setup completed successfully. Tables created:' as status;
SELECT name FROM sqlite_master WHERE type='table' ORDER BY name;

-- Notes:
-- 1. This schema uses SQLite syntax (INTEGER PRIMARY KEY AUTOINCREMENT)
-- 2. For MySQL, use: id INT AUTO_INCREMENT PRIMARY KEY, and TINYINT(1) for BOOLEAN
-- 3. For PostgreSQL, use: id SERIAL PRIMARY KEY, and BOOLEAN type is native
-- 4. DECIMAL(10,2) provides precision for currency values
-- 5. CHECK constraints ensure data integrity (positive prices, non-negative stock)
-- 6. Foreign key constraints maintain referential integrity
-- 7. Indexes are optimized for common query patterns
-- 8. The slug fields are designed for SEO-friendly URLs
-- 9. Soft delete pattern is implemented with is_deleted flags
-- 10. Audit log supports JSON in the changes field for detailed tracking
-- 11. CASCADE DELETE on product_categories ensures cleanup when products/categories are deleted
-- 12. SET NULL on parent_id allows category hierarchy restructuring
-- 13. The VARCHAR(45) for ip_address supports both IPv4 and IPv6 addresses
-- 14. All ecommerce tables reference the users table for audit logging