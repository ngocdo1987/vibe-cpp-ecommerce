#include <gtest/gtest.h>
#include "QueryBuilder.h"
#include "DatabaseConnection.h"
#include <Poco/Data/SQLite/Connector.h>
#include <memory>

class QueryBuilderTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Register SQLite connector
        Poco::Data::SQLite::Connector::registerConnector();
        
        // Create in-memory database
        db = std::make_shared<DatabaseConnection>("SQLite", ":memory:");
        
        // Create test table
        db->execute("CREATE TABLE users (id INTEGER PRIMARY KEY, name TEXT, email TEXT, age INTEGER)");
        
        // Insert test data
        db->execute("INSERT INTO users (name, email, age) VALUES ('Alice', 'alice@example.com', 30)");
        db->execute("INSERT INTO users (name, email, age) VALUES ('Bob', 'bob@example.com', 25)");
        db->execute("INSERT INTO users (name, email, age) VALUES ('Charlie', 'charlie@example.com', 35)");
    }
    
    void TearDown() override {
        Poco::Data::SQLite::Connector::unregisterConnector();
    }
    
    std::shared_ptr<DatabaseConnection> db;
};

// Test basic SELECT query
TEST_F(QueryBuilderTest, BasicSelectQuery) {
    QueryBuilder qb(db);
    auto results = qb.table("users").select({"name", "email"}).get();
    
    EXPECT_EQ(results.size(), 3);
    EXPECT_EQ(results[0]["name"].toString(), "Alice");
    EXPECT_EQ(results[1]["name"].toString(), "Bob");
    EXPECT_EQ(results[2]["name"].toString(), "Charlie");
}

// Test SELECT with WHERE clause
TEST_F(QueryBuilderTest, SelectWithWhere) {
    QueryBuilder qb(db);
    auto results = qb.table("users")
                     .select({"name", "age"})
                     .where("age", ">", 25)
                     .get();
    
    EXPECT_EQ(results.size(), 2);
    EXPECT_EQ(results[0]["name"].toString(), "Alice");
    EXPECT_EQ(results[1]["name"].toString(), "Charlie");
}

// Test SELECT with ORDER BY
TEST_F(QueryBuilderTest, SelectWithOrderBy) {
    QueryBuilder qb(db);
    auto results = qb.table("users")
                     .select({"name"})
                     .orderBy("age", "DESC")
                     .get();
    
    EXPECT_EQ(results.size(), 3);
    EXPECT_EQ(results[0]["name"].toString(), "Charlie");
    EXPECT_EQ(results[1]["name"].toString(), "Alice");
    EXPECT_EQ(results[2]["name"].toString(), "Bob");
}

// Test SELECT with LIMIT
TEST_F(QueryBuilderTest, SelectWithLimit) {
    QueryBuilder qb(db);
    auto results = qb.table("users")
                     .select({"name"})
                     .limit(2)
                     .get();
    
    EXPECT_EQ(results.size(), 2);
}

// Test SELECT with OFFSET
TEST_F(QueryBuilderTest, SelectWithOffset) {
    QueryBuilder qb(db);
    auto results = qb.table("users")
                     .select({"name"})
                     .orderBy("id", "ASC")
                     .offset(1)
                     .get();
    
    EXPECT_EQ(results.size(), 2);
    EXPECT_EQ(results[0]["name"].toString(), "Bob");
}

// Test first() method
TEST_F(QueryBuilderTest, FirstMethod) {
    QueryBuilder qb(db);
    auto result = qb.table("users")
                    .select({"name", "email"})
                    .where("name", "=", "Bob")
                    .first();
    
    EXPECT_FALSE(result.empty());
    EXPECT_EQ(result["name"].toString(), "Bob");
    EXPECT_EQ(result["email"].toString(), "bob@example.com");
}

// Test first() with no results
TEST_F(QueryBuilderTest, FirstMethodNoResults) {
    QueryBuilder qb(db);
    auto result = qb.table("users")
                    .where("name", "=", "NonExistent")
                    .first();
    
    EXPECT_TRUE(result.empty());
}

// Test INSERT
TEST_F(QueryBuilderTest, InsertQuery) {
    QueryBuilder qb(db);
    
    std::map<std::string, Poco::Dynamic::Var> data;
    data["name"] = "David";
    data["email"] = "david@example.com";
    data["age"] = 28;
    
    int affected = qb.table("users").insert(data);
    
    EXPECT_EQ(affected, 1);
    
    // Verify insertion
    QueryBuilder qb2(db);
    auto results = qb2.table("users")
                      .where("name", "=", "David")
                      .get();
    
    EXPECT_EQ(results.size(), 1);
    EXPECT_EQ(results[0]["email"].toString(), "david@example.com");
}

// Test UPDATE
TEST_F(QueryBuilderTest, UpdateQuery) {
    QueryBuilder qb(db);
    
    std::map<std::string, Poco::Dynamic::Var> data;
    data["email"] = "alice.updated@example.com";
    
    int affected = qb.table("users")
                     .where("name", "=", "Alice")
                     .update(data);
    
    EXPECT_EQ(affected, 1);
    
    // Verify update
    QueryBuilder qb2(db);
    auto results = qb2.table("users")
                      .where("name", "=", "Alice")
                      .get();
    
    EXPECT_EQ(results[0]["email"].toString(), "alice.updated@example.com");
}

// Test DELETE
TEST_F(QueryBuilderTest, DeleteQuery) {
    QueryBuilder qb(db);
    
    int affected = qb.table("users")
                     .where("name", "=", "Bob")
                     .remove();
    
    EXPECT_EQ(affected, 1);
    
    // Verify deletion
    QueryBuilder qb2(db);
    auto results = qb2.table("users").get();
    
    EXPECT_EQ(results.size(), 2);
}

// Test parameterized SQL generation
TEST_F(QueryBuilderTest, ParameterizedSQL) {
    QueryBuilder qb(db);
    
    qb.table("users")
      .select({"name", "email"})
      .where("age", ">", 25)
      .where("name", "=", "Alice");
    
    std::string sql = qb.buildSQL();
    
    // Verify SQL contains placeholders
    EXPECT_NE(sql.find("?"), std::string::npos);
    EXPECT_EQ(sql.find("25"), std::string::npos);  // Value should not be in SQL
    EXPECT_EQ(sql.find("Alice"), std::string::npos);  // Value should not be in SQL
}

// Test fluent interface chaining
TEST_F(QueryBuilderTest, FluentInterfaceChaining) {
    QueryBuilder qb(db);
    
    auto results = qb.table("users")
                     .select({"name", "age"})
                     .where("age", ">=", 25)
                     .orderBy("age", "ASC")
                     .limit(2)
                     .offset(0)
                     .get();
    
    EXPECT_EQ(results.size(), 2);
    EXPECT_EQ(results[0]["name"].toString(), "Bob");
    EXPECT_EQ(results[1]["name"].toString(), "Alice");
}

// Test multiple WHERE conditions
TEST_F(QueryBuilderTest, MultipleWhereConditions) {
    QueryBuilder qb(db);
    
    auto results = qb.table("users")
                     .where("age", ">", 20)
                     .where("age", "<", 35)
                     .get();
    
    EXPECT_EQ(results.size(), 2);
}

// Test error handling - empty table name
TEST_F(QueryBuilderTest, ErrorEmptyTableName) {
    QueryBuilder qb(db);
    
    EXPECT_THROW({
        qb.select({"name"}).get();
    }, std::runtime_error);
}

// Test error handling - empty insert data
TEST_F(QueryBuilderTest, ErrorEmptyInsertData) {
    QueryBuilder qb(db);
    
    std::map<std::string, Poco::Dynamic::Var> emptyData;
    
    EXPECT_THROW({
        qb.table("users").insert(emptyData);
    }, std::invalid_argument);
}

// Test error handling - empty update data
TEST_F(QueryBuilderTest, ErrorEmptyUpdateData) {
    QueryBuilder qb(db);
    
    std::map<std::string, Poco::Dynamic::Var> emptyData;
    
    EXPECT_THROW({
        qb.table("users").update(emptyData);
    }, std::invalid_argument);
}
