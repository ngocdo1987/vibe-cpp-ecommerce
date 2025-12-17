#include <gtest/gtest.h>
#include "BaseModel.h"
#include "DatabaseConnection.h"
#include <Poco/Data/SQLite/Connector.h>
#include <memory>

// Concrete model class for testing
class TestUser : public BaseModel {
public:
    explicit TestUser(std::shared_ptr<DatabaseConnection> db) : BaseModel(db) {}
    
protected:
    std::string tableName() const override {
        return "users";
    }
    
    std::string primaryKey() const override {
        return "id";
    }
};

class BaseModelTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Register SQLite connector
        Poco::Data::SQLite::Connector::registerConnector();
        
        // Create in-memory database
        db = std::make_shared<DatabaseConnection>("SQLite", ":memory:");
        
        // Create test table
        db->execute("CREATE TABLE users (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT, email TEXT, age INTEGER)");
    }
    
    void TearDown() override {
        Poco::Data::SQLite::Connector::unregisterConnector();
    }
    
    std::shared_ptr<DatabaseConnection> db;
};

// Test model creation and attribute setting
TEST_F(BaseModelTest, CreateModelAndSetAttributes) {
    TestUser user(db);
    
    user.set("name", "Alice");
    user.set("email", "alice@example.com");
    user.set("age", 30);
    
    EXPECT_EQ(user.get("name").toString(), "Alice");
    EXPECT_EQ(user.get("email").toString(), "alice@example.com");
    EXPECT_EQ(user.get("age").convert<int>(), 30);
}

// Test has() method
TEST_F(BaseModelTest, HasAttribute) {
    TestUser user(db);
    
    user.set("name", "Bob");
    
    EXPECT_TRUE(user.has("name"));
    EXPECT_FALSE(user.has("nonexistent"));
}

// Test isNew() for new models
TEST_F(BaseModelTest, IsNewForNewModel) {
    TestUser user(db);
    
    EXPECT_TRUE(user.isNew());
}

// Test save() for new model (INSERT)
TEST_F(BaseModelTest, SaveNewModel) {
    TestUser user(db);
    
    user.set("name", "Charlie");
    user.set("email", "charlie@example.com");
    user.set("age", 25);
    
    bool result = user.save();
    
    EXPECT_TRUE(result);
    EXPECT_FALSE(user.isNew());
    
    // Verify insertion in database
    auto results = db->query("SELECT * FROM users WHERE name = 'Charlie'");
    EXPECT_EQ(results.size(), 1);
    EXPECT_EQ(results[0]["email"].toString(), "charlie@example.com");
}

// Test save() for existing model (UPDATE)
TEST_F(BaseModelTest, SaveExistingModel) {
    // First insert a record
    db->execute("INSERT INTO users (name, email, age) VALUES ('David', 'david@example.com', 28)");
    
    // Load the record
    auto results = db->query("SELECT * FROM users WHERE name = 'David'");
    ASSERT_EQ(results.size(), 1);
    
    TestUser user(db);
    user.loadFromRow(results[0]);
    
    EXPECT_FALSE(user.isNew());
    
    // Update the model
    user.set("email", "david.updated@example.com");
    user.set("age", 29);
    
    bool result = user.save();
    
    EXPECT_TRUE(result);
    
    // Verify update in database
    auto updatedResults = db->query("SELECT * FROM users WHERE name = 'David'");
    EXPECT_EQ(updatedResults.size(), 1);
    EXPECT_EQ(updatedResults[0]["email"].toString(), "david.updated@example.com");
    EXPECT_EQ(updatedResults[0]["age"].convert<int>(), 29);
}

// Test remove() method
TEST_F(BaseModelTest, RemoveModel) {
    // First insert a record
    db->execute("INSERT INTO users (name, email, age) VALUES ('Eve', 'eve@example.com', 32)");
    
    // Load the record
    auto results = db->query("SELECT * FROM users WHERE name = 'Eve'");
    ASSERT_EQ(results.size(), 1);
    
    TestUser user(db);
    user.loadFromRow(results[0]);
    
    // Remove the model
    bool result = user.remove();
    
    EXPECT_TRUE(result);
    
    // Verify deletion in database
    auto deletedResults = db->query("SELECT * FROM users WHERE name = 'Eve'");
    EXPECT_EQ(deletedResults.size(), 0);
}

// Test remove() on new model (should fail)
TEST_F(BaseModelTest, RemoveNewModelFails) {
    TestUser user(db);
    
    user.set("name", "Frank");
    
    bool result = user.remove();
    
    EXPECT_FALSE(result);
}

// Test attributes() method
TEST_F(BaseModelTest, GetAllAttributes) {
    TestUser user(db);
    
    user.set("name", "Grace");
    user.set("email", "grace@example.com");
    user.set("age", 27);
    
    const auto& attrs = user.attributes();
    
    EXPECT_EQ(attrs.size(), 3);
    EXPECT_EQ(attrs.at("name").toString(), "Grace");
    EXPECT_EQ(attrs.at("email").toString(), "grace@example.com");
    EXPECT_EQ(attrs.at("age").convert<int>(), 27);
}

// Test loadFromRow() method
TEST_F(BaseModelTest, LoadFromRow) {
    std::map<std::string, Poco::Dynamic::Var> row;
    row["id"] = 1;
    row["name"] = "Henry";
    row["email"] = "henry@example.com";
    row["age"] = 35;
    
    TestUser user(db);
    user.loadFromRow(row);
    
    EXPECT_FALSE(user.isNew());
    EXPECT_EQ(user.get("id").convert<int>(), 1);
    EXPECT_EQ(user.get("name").toString(), "Henry");
    EXPECT_EQ(user.get("email").toString(), "henry@example.com");
    EXPECT_EQ(user.get("age").convert<int>(), 35);
}

// Test markAsExisting() method
TEST_F(BaseModelTest, MarkAsExisting) {
    TestUser user(db);
    
    EXPECT_TRUE(user.isNew());
    
    user.markAsExisting();
    
    EXPECT_FALSE(user.isNew());
}

// Test get() with non-existent key returns empty Var
TEST_F(BaseModelTest, GetNonExistentKey) {
    TestUser user(db);
    
    auto value = user.get("nonexistent");
    
    EXPECT_TRUE(value.isEmpty());
}

// Test save() without primary key on existing model fails
TEST_F(BaseModelTest, SaveExistingModelWithoutPrimaryKeyFails) {
    TestUser user(db);
    user.markAsExisting();
    
    user.set("name", "Invalid");
    user.set("email", "invalid@example.com");
    // No primary key set
    
    bool result = user.save();
    
    EXPECT_FALSE(result);
}

// Test constructor with null database throws
TEST_F(BaseModelTest, ConstructorWithNullDatabaseThrows) {
    EXPECT_THROW({
        TestUser user(nullptr);
    }, std::invalid_argument);
}

// Test custom primary key
class TestProduct : public BaseModel {
public:
    explicit TestProduct(std::shared_ptr<DatabaseConnection> db) : BaseModel(db) {}
    
protected:
    std::string tableName() const override {
        return "products";
    }
    
    std::string primaryKey() const override {
        return "product_id";
    }
};

TEST_F(BaseModelTest, CustomPrimaryKey) {
    // Create products table with custom primary key
    db->execute("CREATE TABLE products (product_id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT, price REAL)");
    
    TestProduct product(db);
    product.set("name", "Widget");
    product.set("price", 19.99);
    
    bool result = product.save();
    
    EXPECT_TRUE(result);
    
    // Verify insertion
    auto results = db->query("SELECT * FROM products WHERE name = 'Widget'");
    EXPECT_EQ(results.size(), 1);
    EXPECT_EQ(results[0]["price"].convert<double>(), 19.99);
}
