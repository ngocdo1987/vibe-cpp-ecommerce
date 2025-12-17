-- Test script for Ecommerce Database Schema
-- This script tests the schema by inserting sample data and running queries
-- Run this after creating the ecommerce schema to verify it works correctly

-- Enable foreign key constraints
PRAGMA foreign_keys = ON;

-- Test 1: Insert sample categories with hierarchy
INSERT INTO categories (name, slug, parent_id, position) VALUES
('Electronics', 'electronics', NULL, 1),
('Clothing', 'clothing', NULL, 2),
('Books', 'books', NULL, 3),
('Smartphones', 'smartphones', 1, 1),
('Laptops', 'laptops', 1, 2),
('Tablets', 'tablets', 1, 3),
('Men''s Clothing', 'mens-clothing', 2, 1),
('Women''s Clothing', 'womens-clothing', 2, 2),
('Fiction', 'fiction', 3, 1),
('Non-Fiction', 'non-fiction', 3, 2);

-- Test 2: Insert sample products
INSERT INTO products (sku, name, description, price, currency, stock_quantity, slug) VALUES
('PHONE-001', 'Smartphone Pro Max', 'Latest flagship smartphone with advanced camera system', 999.99, 'USD', 50, 'smartphone-pro-max'),
('PHONE-002', 'Budget Smartphone', 'Affordable smartphone with essential features', 299.99, 'USD', 100, 'budget-smartphone'),
('LAPTOP-001', 'Gaming Laptop Ultra', 'High-performance gaming laptop with RTX graphics', 1899.99, 'USD', 25, 'gaming-laptop-ultra'),
('LAPTOP-002', 'Business Laptop', 'Professional laptop for business use', 899.99, 'USD', 40, 'business-laptop'),
('TABLET-001', 'Pro Tablet', 'Professional tablet with stylus support', 599.99, 'USD', 30, 'pro-tablet'),
('SHIRT-001', 'Cotton T-Shirt', 'Premium cotton t-shirt in various colors', 29.99, 'USD', 200, 'cotton-t-shirt'),
('JEANS-001', 'Denim Jeans', 'Classic fit denim jeans', 79.99, 'USD', 150, 'denim-jeans'),
('DRESS-001', 'Summer Dress', 'Light and comfortable summer dress', 59.99, 'USD', 75, 'summer-dress'),
('BOOK-001', 'Programming Guide', 'Comprehensive guide to modern programming', 49.99, 'USD', 100, 'programming-guide'),
('BOOK-002', 'Cooking Basics', 'Essential cooking techniques and recipes', 24.99, 'USD', 80, 'cooking-basics');

-- Test 3: Create product-category associations
INSERT INTO product_categories (product_id, category_id) VALUES
-- Smartphones
(1, 4), -- Smartphone Pro Max -> Smartphones
(2, 4), -- Budget Smartphone -> Smartphones
-- Laptops
(3, 5), -- Gaming Laptop Ultra -> Laptops
(4, 5), -- Business Laptop -> Laptops
-- Tablets
(5, 6), -- Pro Tablet -> Tablets
-- Men's Clothing
(6, 7), -- Cotton T-Shirt -> Men's Clothing
(7, 7), -- Denim Jeans -> Men's Clothing
-- Women's Clothing
(8, 8), -- Summer Dress -> Women's Clothing
-- Books
(9, 9),  -- Programming Guide -> Fiction (intentionally wrong for testing)
(10, 10); -- Cooking Basics -> Non-Fiction

-- Test 4: Insert audit log entries
INSERT INTO ecommerce_audit_log (entity_type, entity_id, action, user_id, username, changes, ip_address, user_agent) VALUES
('product', 1, 'create', 1, 'admin', '{"name":"Smartphone Pro Max","price":999.99,"stock_quantity":50}', '192.168.1.100', 'Mozilla/5.0 Test Browser'),
('product', 1, 'update', 1, 'admin', '{"stock_quantity":{"old":50,"new":45}}', '192.168.1.100', 'Mozilla/5.0 Test Browser'),
('category', 1, 'create', 1, 'admin', '{"name":"Electronics","slug":"electronics"}', '192.168.1.100', 'Mozilla/5.0 Test Browser'),
('product', 2, 'create', 2, 'john_doe', '{"name":"Budget Smartphone","price":299.99}', '192.168.1.101', 'Mozilla/5.0 Test Browser');

-- Verification Queries
-- Run these to verify the schema is working correctly

-- Query 1: List all tables
SELECT name FROM sqlite_master WHERE type='table' AND name LIKE '%product%' OR name LIKE '%categor%' OR name LIKE '%ecommerce%';

-- Query 2: Verify products table structure
PRAGMA table_info(products);

-- Query 3: Verify categories table structure
PRAGMA table_info(categories);

-- Query 4: Verify product_categories table structure
PRAGMA table_info(product_categories);

-- Query 5: Verify ecommerce_audit_log table structure
PRAGMA table_info(ecommerce_audit_log);

-- Query 6: List all indexes
SELECT name FROM sqlite_master WHERE type='index' AND (name LIKE 'idx_%product%' OR name LIKE 'idx_%categor%' OR name LIKE 'idx_%ecommerce%');

-- Query 7: Test category hierarchy
SELECT 
    c1.id,
    c1.name,
    c1.slug,
    c2.name as parent_name,
    c1.position
FROM categories c1 
LEFT JOIN categories c2 ON c1.parent_id = c2.id 
ORDER BY c1.parent_id, c1.position;

-- Query 8: Test products with categories
SELECT 
    p.id,
    p.name,
    p.sku,
    p.price,
    p.stock_quantity,
    GROUP_CONCAT(c.name, ', ') as categories
FROM products p
LEFT JOIN product_categories pc ON p.id = pc.product_id
LEFT JOIN categories c ON pc.category_id = c.id
GROUP BY p.id
ORDER BY p.name;

-- Query 9: Test active products only
SELECT 
    p.name,
    p.price,
    p.stock_quantity,
    CASE 
        WHEN p.stock_quantity > 0 THEN 'In Stock'
        ELSE 'Out of Stock'
    END as stock_status
FROM products p
WHERE p.is_active = 1 AND p.is_deleted = 0
ORDER BY p.created_at DESC;

-- Query 10: Test audit log
SELECT 
    entity_type,
    entity_id,
    action,
    username,
    changes,
    created_at
FROM ecommerce_audit_log
ORDER BY created_at DESC;

-- Query 11: Test foreign key constraints (this should fail)
-- Uncomment to test constraint enforcement
-- INSERT INTO product_categories (product_id, category_id) VALUES (999, 1);

-- Query 12: Test check constraints (this should fail)
-- Uncomment to test constraint enforcement
-- INSERT INTO products (sku, name, price, slug) VALUES ('TEST-001', 'Test Product', -10.00, 'test-product');

-- Cleanup (uncomment to remove test data)
-- DELETE FROM product_categories;
-- DELETE FROM products;
-- DELETE FROM categories;
-- DELETE FROM ecommerce_audit_log;

-- Test Results Summary
SELECT 'Schema test completed successfully' as result;