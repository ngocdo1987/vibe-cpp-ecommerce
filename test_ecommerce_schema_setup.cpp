#include <iostream>
#include <fstream>
#include <sstream>
#include <memory>
#include <vector>
#include <string>
#include "src/DatabaseConnection.h"

/**
 * Test script to verify the ecommerce database schema setup
 * This script tests that all tables, indexes, and constraints are properly created
 */

class EcommerceSchemaTest {
private:
    std::shared_ptr<DatabaseConnection> db;
    
public:
    EcommerceSchemaTest() {
        // Create in-memory database for testing
        db = std::make_shared<DatabaseConnection>(":memory:");
    }
    
    bool runTests() {
        std::cout << "=== Ecommerce Schema Setup Test ===" << std::endl;
        
        try {
            // Test 1: Load and execute the complete schema
            if (!loadAndExecuteSchema()) {
                std::cout << "❌ Failed to load schema" << std::endl;
                return false;
            }
            std::cout << "✅ Schema loaded successfully" << std::endl;
            
            // Test 2: Verify all required tables exist
            if (!verifyTablesExist()) {
                std::cout << "❌ Required tables missing" << std::endl;
                return false;
            }
            std::cout << "✅ All required tables exist" << std::endl;
            
            // Test 3: Verify table structures
            if (!verifyTableStructures()) {
                std::cout << "❌ Table structures incorrect" << std::endl;
                return false;
            }
            std::cout << "✅ Table structures verified" << std::endl;
            
            // Test 4: Verify indexes exist
            if (!verifyIndexesExist()) {
                std::cout << "❌ Required indexes missing" << std::endl;
                return false;
            }
            std::cout << "✅ All required indexes exist" << std::endl;
            
            // Test 5: Test foreign key constraints
            if (!testForeignKeyConstraints()) {
                std::cout << "❌ Foreign key constraints not working" << std::endl;
                return false;
            }
            std::cout << "✅ Foreign key constraints working" << std::endl;
            
            // Test 6: Test check constraints
            if (!testCheckConstraints()) {
                std::cout << "❌ Check constraints not working" << std::endl;
                return false;
            }
            std::cout << "✅ Check constraints working" << std::endl;
            
            // Test 7: Test basic CRUD operations
            if (!testBasicOperations()) {
                std::cout << "❌ Basic operations failed" << std::endl;
                return false;
            }
            std::cout << "✅ Basic operations working" << std::endl;
            
            std::cout << "\n🎉 All schema tests passed!" << std::endl;
            return true;
            
        } catch (const std::exception& e) {
            std::cout << "❌ Test failed with exception: " << e.what() << std::endl;
            return false;
        }
    }
    
private:
    bool loadAndExecuteSchema() {
        std::ifstream file("examples/complete_schema.sql");
        if (!file.is_open()) {
            std::cout << "Could not open schema file" << std::endl;
            return false;
        }
        
        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string schema = buffer.str();
        
        // Split by semicolons and execute each statement
        std::istringstream stream(schema);
        std::string statement;
        
        while (std::getline(stream, statement, ';')) {
            // Skip empty statements and comments
            if (statement.empty() || statement.find_first_not_of(" \t\n\r") == std::string::npos) {
                continue;
            }
            if (statement.find("--") == 0) {
                continue;
            }
            
            try {
                db->execute(statement + ";");
            } catch (const std::exception& e) {
                // Some statements might fail (like PRAGMA), that's okay
                // Only fail if it's a CREATE TABLE statement
                if (statement.find("CREATE TABLE") != std::string::npos) {
                    std::cout << "Failed to execute: " << statement << std::endl;
                    std::cout << "Error: " << e.what() << std::endl;
                    return false;
                }
            }
        }
        
        return true;
    }
    
    bool verifyTablesExist() {
        std::vector<std::string> requiredTables = {
            "users", "sessions", "products", "categories", 
            "product_categories", "ecommerce_audit_log"
        };
        
        for (const auto& table : requiredTables) {
            auto result = db->query("SELECT name FROM sqlite_master WHERE type='table' AND name=?", {table});
            if (result.empty()) {
                std::cout << "Missing table: " << table << std::endl;
                return false;
            }
        }
        
        return true;
    }
    
    bool verifyTableStructures() {
        // Verify products table structure
        auto result = db->query("PRAGMA table_info(products)");
        if (result.size() < 11) { // Should have at least 11 columns
            std::cout << "Products table has incorrect structure" << std::endl;
            return false;
        }
        
        // Verify categories table structure
        result = db->query("PRAGMA table_info(categories)");
        if (result.size() < 9) { // Should have at least 9 columns
            std::cout << "Categories table has incorrect structure" << std::endl;
            return false;
        }
        
        // Verify product_categories table structure
        result = db->query("PRAGMA table_info(product_categories)");
        if (result.size() < 3) { // Should have at least 3 columns
            std::cout << "Product_categories table has incorrect structure" << std::endl;
            return false;
        }
        
        // Verify ecommerce_audit_log table structure
        result = db->query("PRAGMA table_info(ecommerce_audit_log)");
        if (result.size() < 10) { // Should have at least 10 columns
            std::cout << "Ecommerce_audit_log table has incorrect structure" << std::endl;
            return false;
        }
        
        return true;
    }
    
    bool verifyIndexesExist() {
        std::vector<std::string> requiredIndexes = {
            "idx_products_sku", "idx_products_slug", "idx_products_active",
            "idx_categories_slug", "idx_categories_parent_id", "idx_categories_active",
            "idx_product_categories_product_id", "idx_product_categories_category_id",
            "idx_ecommerce_audit_entity", "idx_ecommerce_audit_user_id"
        };
        
        for (const auto& index : requiredIndexes) {
            auto result = db->query("SELECT name FROM sqlite_master WHERE type='index' AND name=?", {index});
            if (result.empty()) {
                std::cout << "Missing index: " << index << std::endl;
                return false;
            }
        }
        
        return true;
    }
    
    bool testForeignKeyConstraints() {
        try {
            // Enable foreign key constraints
            db->execute("PRAGMA foreign_keys = ON");
            
            // Try to insert a product_category with non-existent product_id
            // This should fail
            try {
                db->execute("INSERT INTO product_categories (product_id, category_id) VALUES (999, 1)");
                std::cout << "Foreign key constraint not enforced for product_id" << std::endl;
                return false;
            } catch (const std::exception&) {
                // Expected to fail
            }
            
            // Try to insert a category with non-existent parent_id
            // This should fail
            try {
                db->execute("INSERT INTO categories (name, slug, parent_id) VALUES ('Test', 'test', 999)");
                std::cout << "Foreign key constraint not enforced for parent_id" << std::endl;
                return false;
            } catch (const std::exception&) {
                // Expected to fail
            }
            
            return true;
        } catch (const std::exception& e) {
            std::cout << "Error testing foreign key constraints: " << e.what() << std::endl;
            return false;
        }
    }
    
    bool testCheckConstraints() {
        try {
            // Try to insert a product with negative price
            // This should fail
            try {
                db->execute("INSERT INTO products (sku, name, price, slug) VALUES ('TEST-001', 'Test Product', -10.00, 'test-product')");
                std::cout << "Check constraint not enforced for negative price" << std::endl;
                return false;
            } catch (const std::exception&) {
                // Expected to fail
            }
            
            // Try to insert a product with negative stock
            // This should fail
            try {
                db->execute("INSERT INTO products (sku, name, price, stock_quantity, slug) VALUES ('TEST-002', 'Test Product 2', 10.00, -5, 'test-product-2')");
                std::cout << "Check constraint not enforced for negative stock" << std::endl;
                return false;
            } catch (const std::exception&) {
                // Expected to fail
            }
            
            return true;
        } catch (const std::exception& e) {
            std::cout << "Error testing check constraints: " << e.what() << std::endl;
            return false;
        }
    }
    
    bool testBasicOperations() {
        try {
            // Insert a test user
            db->execute("INSERT INTO users (username, email) VALUES ('testuser', 'test@example.com')");
            
            // Insert a test category
            db->execute("INSERT INTO categories (name, slug) VALUES ('Test Category', 'test-category')");
            
            // Insert a test product
            db->execute("INSERT INTO products (sku, name, price, slug) VALUES ('TEST-SKU', 'Test Product', 19.99, 'test-product')");
            
            // Create product-category association
            db->execute("INSERT INTO product_categories (product_id, category_id) VALUES (1, 1)");
            
            // Insert audit log entry
            db->execute("INSERT INTO ecommerce_audit_log (entity_type, entity_id, action, user_id) VALUES ('product', 1, 'create', 1)");
            
            // Verify data was inserted
            auto result = db->query("SELECT COUNT(*) as count FROM products WHERE sku = 'TEST-SKU'");
            if (result.empty() || result[0].at("count") != "1") {
                std::cout << "Failed to insert test product" << std::endl;
                return false;
            }
            
            result = db->query("SELECT COUNT(*) as count FROM categories WHERE slug = 'test-category'");
            if (result.empty() || result[0].at("count") != "1") {
                std::cout << "Failed to insert test category" << std::endl;
                return false;
            }
            
            result = db->query("SELECT COUNT(*) as count FROM product_categories WHERE product_id = 1 AND category_id = 1");
            if (result.empty() || result[0].at("count") != "1") {
                std::cout << "Failed to create product-category association" << std::endl;
                return false;
            }
            
            return true;
        } catch (const std::exception& e) {
            std::cout << "Error in basic operations test: " << e.what() << std::endl;
            return false;
        }
    }
};

int main() {
    EcommerceSchemaTest test;
    bool success = test.runTests();
    
    return success ? 0 : 1;
}