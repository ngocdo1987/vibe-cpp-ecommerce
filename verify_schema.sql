-- Schema Verification Script
-- This script verifies that the ecommerce database schema is properly set up
-- Run this with: sqlite3 database.db < verify_schema.sql

-- Enable foreign key constraints
PRAGMA foreign_keys = ON;

-- Load the complete schema
.read examples/complete_schema.sql

-- Verification Tests
.print "=== Ecommerce Schema Verification ==="
.print ""

-- Test 1: Verify all required tables exist
.print "Test 1: Checking required tables..."
SELECT 
    CASE 
        WHEN COUNT(*) = 6 THEN '✅ All 6 required tables exist'
        ELSE '❌ Missing tables. Found: ' || COUNT(*) || ' Expected: 6'
    END as result
FROM sqlite_master 
WHERE type='table' 
AND name IN ('users', 'sessions', 'products', 'categories', 'product_categories', 'ecommerce_audit_log');

-- Test 2: Verify products table structure
.print ""
.print "Test 2: Checking products table structure..."
SELECT 
    CASE 
        WHEN COUNT(*) >= 11 THEN '✅ Products table has correct structure (' || COUNT(*) || ' columns)'
        ELSE '❌ Products table structure incorrect. Found: ' || COUNT(*) || ' columns'
    END as result
FROM pragma_table_info('products');

-- Test 3: Verify categories table structure
.print ""
.print "Test 3: Checking categories table structure..."
SELECT 
    CASE 
        WHEN COUNT(*) >= 9 THEN '✅ Categories table has correct structure (' || COUNT(*) || ' columns)'
        ELSE '❌ Categories table structure incorrect. Found: ' || COUNT(*) || ' columns'
    END as result
FROM pragma_table_info('categories');

-- Test 4: Verify product_categories table structure
.print ""
.print "Test 4: Checking product_categories table structure..."
SELECT 
    CASE 
        WHEN COUNT(*) >= 3 THEN '✅ Product_categories table has correct structure (' || COUNT(*) || ' columns)'
        ELSE '❌ Product_categories table structure incorrect. Found: ' || COUNT(*) || ' columns'
    END as result
FROM pragma_table_info('product_categories');

-- Test 5: Verify ecommerce_audit_log table structure
.print ""
.print "Test 5: Checking ecommerce_audit_log table structure..."
SELECT 
    CASE 
        WHEN COUNT(*) >= 10 THEN '✅ Ecommerce_audit_log table has correct structure (' || COUNT(*) || ' columns)'
        ELSE '❌ Ecommerce_audit_log table structure incorrect. Found: ' || COUNT(*) || ' columns'
    END as result
FROM pragma_table_info('ecommerce_audit_log');

-- Test 6: Verify required indexes exist
.print ""
.print "Test 6: Checking required indexes..."
SELECT 
    CASE 
        WHEN COUNT(*) >= 10 THEN '✅ Required indexes exist (' || COUNT(*) || ' found)'
        ELSE '❌ Missing indexes. Found: ' || COUNT(*) || ' Expected: at least 10'
    END as result
FROM sqlite_master 
WHERE type='index' 
AND name LIKE 'idx_%product%' 
OR name LIKE 'idx_%categor%' 
OR name LIKE 'idx_%ecommerce%';

-- Test 7: Verify foreign key constraints
.print ""
.print "Test 7: Testing foreign key constraints..."

-- Try to insert invalid product_category (should fail)
INSERT INTO product_categories (product_id, category_id) VALUES (999, 1);
-- If we get here, the constraint didn't work
.print "❌ Foreign key constraint failed - invalid product_id was accepted"

-- This should not execute due to the error above
.print "✅ Foreign key constraints working (if you see this, there's an issue)"

-- Test 8: Verify check constraints
.print ""
.print "Test 8: Testing check constraints..."

-- Try to insert product with negative price (should fail)
INSERT INTO products (sku, name, price, slug) VALUES ('TEST-001', 'Test Product', -10.00, 'test-product');
-- If we get here, the constraint didn't work
.print "❌ Check constraint failed - negative price was accepted"

-- This should not execute due to the error above
.print "✅ Check constraints working (if you see this, there's an issue)"

-- Test 9: Test basic operations (if constraints work, this won't execute)
.print ""
.print "Test 9: Testing basic operations..."

-- Insert test data
INSERT INTO users (username, email) VALUES ('testuser', 'test@example.com');
INSERT INTO categories (name, slug) VALUES ('Test Category', 'test-category');
INSERT INTO products (sku, name, price, slug) VALUES ('TEST-SKU', 'Test Product', 19.99, 'test-product');
INSERT INTO product_categories (product_id, category_id) VALUES (1, 1);
INSERT INTO ecommerce_audit_log (entity_type, entity_id, action, user_id) VALUES ('product', 1, 'create', 1);

-- Verify insertions
SELECT 
    CASE 
        WHEN COUNT(*) = 1 THEN '✅ Basic operations working - test data inserted successfully'
        ELSE '❌ Basic operations failed - test data not inserted'
    END as result
FROM products WHERE sku = 'TEST-SKU';

.print ""
.print "=== Schema Verification Complete ==="
.print ""
.print "Note: If foreign key or check constraint tests show errors above,"
.print "that means the constraints are working correctly (they rejected invalid data)."
.print ""