# Ecommerce Database Schema

This document describes the database schema for the Ecommerce System Phase 1 implementation in the Poco Web Framework.

## Overview

The ecommerce schema provides comprehensive product and category management with the following key features:

- **Product Management**: Complete product catalog with SKU, pricing, inventory tracking
- **Category Management**: Hierarchical category structure with parent-child relationships
- **Product-Category Associations**: Many-to-many relationships between products and categories
- **Audit Logging**: Complete audit trail for all ecommerce operations
- **SEO Optimization**: Slug-based URLs for products and categories
- **Soft Delete**: Non-destructive deletion with recovery capability

## Schema Files

### ecommerce_schema.sql
Complete schema definition including all tables, indexes, and constraints. Use this for new installations.

### ecommerce_migration.sql
Migration script to add ecommerce tables to an existing database. Use this to upgrade existing installations.

## Tables

### products
Stores product information including inventory and pricing.

**Key Fields:**
- `id`: Primary key, auto-increment
- `sku`: Unique stock keeping unit identifier
- `name`: Product name (required)
- `description`: Product description (optional)
- `price`: Product price with 2 decimal precision (required, must be > 0)
- `currency`: Currency code (default: USD)
- `stock_quantity`: Available inventory (default: 0, must be >= 0)
- `slug`: SEO-friendly URL identifier (unique, required)
- `is_active`: Public visibility flag (default: true)
- `is_deleted`: Soft delete flag (default: false)
- `created_at`, `updated_at`: Timestamps

**Indexes:**
- Primary key on `id`
- Unique indexes on `sku` and `slug`
- Performance indexes on `is_active`, `is_deleted`, `created_at`, `price`, `stock_quantity`

### categories
Stores hierarchical category structure.

**Key Fields:**
- `id`: Primary key, auto-increment
- `name`: Category name (required)
- `slug`: SEO-friendly URL identifier (unique, required)
- `parent_id`: Reference to parent category (nullable for root categories)
- `position`: Sort order within parent level (default: 0)
- `is_active`: Public visibility flag (default: true)
- `is_deleted`: Soft delete flag (default: false)
- `created_at`, `updated_at`: Timestamps

**Indexes:**
- Primary key on `id`
- Unique index on `slug`
- Performance indexes on `parent_id`, `is_active`, `is_deleted`, `position`, `name`
- Foreign key constraint on `parent_id` with SET NULL on delete

### product_categories
Junction table for many-to-many product-category relationships.

**Key Fields:**
- `product_id`: Reference to products table
- `category_id`: Reference to categories table
- `created_at`: Association timestamp

**Constraints:**
- Composite primary key on (`product_id`, `category_id`)
- Foreign key constraints with CASCADE delete
- Indexes on both foreign key columns

### ecommerce_audit_log
Audit trail for all ecommerce operations.

**Key Fields:**
- `id`: Primary key, auto-increment
- `entity_type`: Type of entity ("product" or "category")
- `entity_id`: ID of the affected entity
- `action`: Action performed ("create", "update", "delete", "activate", "deactivate")
- `user_id`: ID of user who performed the action (nullable)
- `username`: Username of the actor (for display purposes)
- `changes`: JSON string of changed fields
- `ip_address`: Client IP address (supports IPv4 and IPv6)
- `user_agent`: Client user agent string
- `created_at`: Timestamp of the action

**Indexes:**
- Primary key on `id`
- Composite index on (`entity_type`, `entity_id`)
- Performance indexes on `user_id`, `action`, `created_at`
- Foreign key constraint on `user_id` with SET NULL on delete

## Data Integrity

### Constraints
- **Price Validation**: Products must have positive prices (`price > 0`)
- **Stock Validation**: Stock quantity must be non-negative (`stock_quantity >= 0`)
- **Uniqueness**: SKUs and slugs must be unique across their respective tables
- **Referential Integrity**: Foreign key constraints maintain data consistency

### Cascade Rules
- **Product Categories**: CASCADE delete removes associations when products or categories are deleted
- **Category Hierarchy**: SET NULL maintains hierarchy when parent categories are deleted
- **Audit Log**: SET NULL preserves audit trail when users are deleted

## Performance Optimization

### Indexing Strategy
- **Primary Keys**: Clustered indexes for fast row access
- **Unique Constraints**: Automatic indexes for SKU and slug lookups
- **Status Flags**: Indexes on `is_active` and `is_deleted` for filtering
- **Timestamps**: Indexes for date-based queries and sorting
- **Foreign Keys**: Indexes for join performance
- **Business Logic**: Indexes on price and stock for filtering and sorting

### Query Patterns
The schema is optimized for these common query patterns:
- Product lookup by SKU or slug
- Category hierarchy traversal
- Active product/category filtering
- Product-category association queries
- Audit log searches by entity, user, or date range

## Usage Examples

### Basic Product Query
```sql
SELECT * FROM products 
WHERE is_active = 1 AND is_deleted = 0 
ORDER BY created_at DESC;
```

### Category Hierarchy Query
```sql
SELECT c1.*, c2.name as parent_name 
FROM categories c1 
LEFT JOIN categories c2 ON c1.parent_id = c2.id 
WHERE c1.is_active = 1 AND c1.is_deleted = 0 
ORDER BY c1.position;
```

### Product with Categories
```sql
SELECT p.*, GROUP_CONCAT(c.name) as categories
FROM products p
LEFT JOIN product_categories pc ON p.id = pc.product_id
LEFT JOIN categories c ON pc.category_id = c.id
WHERE p.is_active = 1 AND p.is_deleted = 0
GROUP BY p.id;
```

### Audit Trail Query
```sql
SELECT * FROM ecommerce_audit_log 
WHERE entity_type = 'product' AND entity_id = 1 
ORDER BY created_at DESC;
```

## Migration Notes

1. **Prerequisites**: Ensure the base schema with `users` table exists before running ecommerce migrations
2. **Foreign Keys**: Enable foreign key constraints in SQLite with `PRAGMA foreign_keys = ON;`
3. **Backup**: Always backup your database before running migrations
4. **Testing**: Test migrations on a copy of production data first

## Database Compatibility

### SQLite (Primary)
- Uses `INTEGER PRIMARY KEY AUTOINCREMENT`
- Uses `BOOLEAN` type (stored as INTEGER)
- Requires `PRAGMA foreign_keys = ON;`

### MySQL Adaptation
- Change to `INT AUTO_INCREMENT PRIMARY KEY`
- Use `TINYINT(1)` for boolean fields
- Use `DECIMAL(10,2)` for price fields

### PostgreSQL Adaptation
- Change to `SERIAL PRIMARY KEY`
- Use native `BOOLEAN` type
- Use `NUMERIC(10,2)` for price fields

## Security Considerations

1. **Input Validation**: All user inputs should be validated before database insertion
2. **SQL Injection**: Use parameterized queries for all database operations
3. **Audit Trail**: The audit log provides security monitoring and compliance tracking
4. **Soft Delete**: Allows data recovery and maintains referential integrity
5. **Access Control**: Implement proper authorization before allowing schema modifications