#include <gtest/gtest.h>
#include "Permission.h"

/**
 * Test suite for Permission class.
 * Tests permission parsing, wildcard matching, and equality operations.
 */
class PermissionTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Setup code if needed
    }
    
    void TearDown() override {
        // Cleanup code if needed
    }
};

// Test basic permission construction and getters
TEST_F(PermissionTest, ConstructorAndGetters) {
    Permission perm("posts.create", "Create new posts");
    
    EXPECT_EQ("posts.create", perm.getName());
    EXPECT_EQ("Create new posts", perm.getDescription());
}

// Test permission construction without description
TEST_F(PermissionTest, ConstructorWithoutDescription) {
    Permission perm("posts.create");
    
    EXPECT_EQ("posts.create", perm.getName());
    EXPECT_EQ("", perm.getDescription());
}

// Test parsing "posts.create" into resource and action
TEST_F(PermissionTest, ParseResourceAndAction) {
    Permission perm("posts.create");
    
    auto [resource, action] = perm.parse();
    
    EXPECT_EQ("posts", resource);
    EXPECT_EQ("create", action);
}

// Test parsing with multiple dots (use last dot as separator)
TEST_F(PermissionTest, ParseMultipleDots) {
    Permission perm("admin.posts.delete");
    
    auto [resource, action] = perm.parse();
    
    EXPECT_EQ("admin.posts", resource);
    EXPECT_EQ("delete", action);
}

// Test parsing permission without dot
TEST_F(PermissionTest, ParseNoDot) {
    Permission perm("admin");
    
    auto [resource, action] = perm.parse();
    
    EXPECT_EQ("admin", resource);
    EXPECT_EQ("", action);
}

// Test wildcard detection
TEST_F(PermissionTest, IsWildcard) {
    Permission wildcardPerm("posts.*");
    Permission normalPerm("posts.create");
    
    EXPECT_TRUE(wildcardPerm.isWildcard());
    EXPECT_FALSE(normalPerm.isWildcard());
}

// Test wildcard matching: "posts.*" matches "posts.create"
TEST_F(PermissionTest, WildcardMatches) {
    Permission wildcardPerm("posts.*");
    Permission specificPerm("posts.create");
    
    EXPECT_TRUE(wildcardPerm.matches(specificPerm));
    EXPECT_TRUE(specificPerm.matches(wildcardPerm));
}

// Test wildcard matching: "posts.*" matches "posts.update"
TEST_F(PermissionTest, WildcardMatchesMultipleActions) {
    Permission wildcardPerm("posts.*");
    Permission createPerm("posts.create");
    Permission updatePerm("posts.update");
    Permission deletePerm("posts.delete");
    
    EXPECT_TRUE(wildcardPerm.matches(createPerm));
    EXPECT_TRUE(wildcardPerm.matches(updatePerm));
    EXPECT_TRUE(wildcardPerm.matches(deletePerm));
}

// Test wildcard non-matching: "posts.*" does not match "users.create"
TEST_F(PermissionTest, WildcardDoesNotMatchDifferentResource) {
    Permission wildcardPerm("posts.*");
    Permission differentPerm("users.create");
    
    EXPECT_FALSE(wildcardPerm.matches(differentPerm));
    EXPECT_FALSE(differentPerm.matches(wildcardPerm));
}

// Test exact matching for non-wildcard permissions
TEST_F(PermissionTest, ExactMatch) {
    Permission perm1("posts.create");
    Permission perm2("posts.create");
    Permission perm3("posts.update");
    
    EXPECT_TRUE(perm1.matches(perm2));
    EXPECT_FALSE(perm1.matches(perm3));
}

// Test equality operator
TEST_F(PermissionTest, EqualityOperator) {
    Permission perm1("posts.create", "Create posts");
    Permission perm2("posts.create", "Different description");
    Permission perm3("posts.update");
    
    EXPECT_TRUE(perm1 == perm2);  // Same name, different description
    EXPECT_FALSE(perm1 == perm3);  // Different name
}

// Test wildcard with nested resources
TEST_F(PermissionTest, WildcardNestedResources) {
    Permission wildcardPerm("admin.posts.*");
    Permission specificPerm("admin.posts.delete");
    Permission differentPerm("admin.users.delete");
    
    EXPECT_TRUE(wildcardPerm.matches(specificPerm));
    EXPECT_FALSE(wildcardPerm.matches(differentPerm));
}

// Test empty permission name
TEST_F(PermissionTest, EmptyPermission) {
    Permission emptyPerm("");
    
    EXPECT_EQ("", emptyPerm.getName());
    EXPECT_FALSE(emptyPerm.isWildcard());
    
    auto [resource, action] = emptyPerm.parse();
    EXPECT_EQ("", resource);
    EXPECT_EQ("", action);
}

// Test permission with only wildcard
TEST_F(PermissionTest, OnlyWildcard) {
    Permission wildcardOnly("*");
    
    EXPECT_FALSE(wildcardOnly.isWildcard());  // Must be ".*" not just "*"
}

// Test permission ending with dot but not wildcard
TEST_F(PermissionTest, EndsWithDotNotWildcard) {
    Permission dotPerm("posts.");
    
    EXPECT_FALSE(dotPerm.isWildcard());
}
