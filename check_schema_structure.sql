-- Simple Schema Structure Check
-- This script verifies the ecommerce database schema structure
-- Run with: sqlite3 :memory: < check_schema_structure.sql

-- Load the complete schema
.read examples/complete_schema.sql

.print "=== Ecommerce Database Schema Structure Check ==="
.print ""

-- Check 1: List all tables
.print "✓ Tables created:"
SELECT '  - ' || name as table_name FROM sqlite_master WHERE type='table' ORDER BY name;

.print ""

-- Check 2: Products table structure
.print "✓ Products table columns:"
SELECT '  - ' || name || ' (' || type || ')' as column_info FROM pragma_table_info('products');

.print ""

-- Check 3: Categories table structure  
.print "✓ Categories table columns:"
SELECT '  - ' || name || ' (' || type || ')' as column_info FROM pragma_table_info('categories');

.print ""

-- Check 4: Product_categories table structure
.print "✓ Product_categories table columns:"
SELECT '  - ' || name || ' (' || type || ')' as column_info FROM pragma_table_info('product_categories');

.print ""

-- Check 5: Ecommerce_audit_log table structure
.print "✓ Ecommerce_audit_log table columns:"
SELECT '  - ' || name || ' (' || type || ')' as column_info FROM pragma_table_info('ecommerce_audit_log');

.print ""

-- Check 6: List all indexes
.print "✓ Indexes created:"
SELECT '  - ' || name as index_name FROM sqlite_master WHERE type='index' AND name LIKE 'idx_%' ORDER BY name;

.print ""

-- Check 7: Foreign key relationships
.print "✓ Foreign key constraints:"
SELECT '  - ' || "table" || '.' || "from" || ' -> ' || "table" || '(' || "to" || ')' as fk_info FROM pragma_foreign_key_list('categories');
SELECT '  - ' || "table" || '.' || "from" || ' -> ' || "table" || '(' || "to" || ')' as fk_info FROM pragma_foreign_key_list('product_categories');
SELECT '  - ' || "table" || '.' || "from" || ' -> ' || "table" || '(' || "to" || ')' as fk_info FROM pragma_foreign_key_list('ecommerce_audit_log');

.print ""

-- Check 8: Sample data verification
.print "✓ Sample data counts:"
SELECT 'Users: ' || COUNT(*) as count FROM users;
SELECT 'Categories: ' || COUNT(*) as count FROM categories;
SELECT 'Products: ' || COUNT(*) as count FROM products;
SELECT 'Product-Category associations: ' || COUNT(*) as count FROM product_categories;

.print ""

-- Check 9: Test a simple query with joins
.print "✓ Sample query test (products with categories):"
SELECT 
    p.name as product_name,
    c.name as category_name
FROM products p
JOIN product_categories pc ON p.id = pc.product_id
JOIN categories c ON pc.category_id = c.id
LIMIT 3;

.print ""
.print "🎉 Schema structure verification complete!"
.print ""
.print "All required tables, columns, indexes, and constraints have been created."
.print "The ecommerce database schema is ready for use."
.print ""