#include <gtest/gtest.h>
#include "Category.h"
#include <stdexcept>
#include <thread>
#include <chrono>
#include <algorithm>

class CategoryTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Setup code if needed
    }
    
    void TearDown() override {
        // Cleanup code if needed
    }
};

// Test constructor with required fields
TEST_F(CategoryTest, ConstructorWithRequiredFields) {
    Category category("Electronics");
    
    EXPECT_EQ(category.getName(), "Electronics");
    EXPECT_EQ(category.getParentId(), 0);
    EXPECT_TRUE(category.isRootCategory());
    EXPECT_TRUE(category.isActive());
    EXPECT_FALSE(category.isDeleted());
    EXPECT_EQ(category.getPosition(), 0);
    EXPECT_EQ(category.getSlug(), "electronics");
}

// Test constructor with parent ID
TEST_F(CategoryTest, ConstructorWithParentId) {
    Category category("Laptops", 1);
    
    EXPECT_EQ(category.getName(), "Laptops");
    EXPECT_EQ(category.getParentId(), 1);
    EXPECT_FALSE(category.isRootCategory());
    EXPECT_EQ(category.getSlug(), "laptops");
}

// Test constructor validation - empty name
TEST_F(CategoryTest, ConstructorValidationEmptyName) {
    EXPECT_THROW(Category(""), std::invalid_argument);
}

// Test name setter validation
TEST_F(CategoryTest, SetNameValidation) {
    Category category("Test");
    
    EXPECT_THROW(category.setName(""), std::invalid_argument);
    
    category.setName("New Name");
    EXPECT_EQ(category.getName(), "New Name");
}

// Test parent ID setter validation (self-reference)
TEST_F(CategoryTest, SetParentIdSelfReference) {
    Category category("Test");
    category.setId(5);
    
    EXPECT_THROW(category.setParentId(5), std::invalid_argument);
}

// Test isRootCategory method
TEST_F(CategoryTest, IsRootCategory) {
    Category rootCategory("Root");
    Category childCategory("Child", 1);
    
    EXPECT_TRUE(rootCategory.isRootCategory());
    EXPECT_FALSE(childCategory.isRootCategory());
}

// Test generateSlugFromName method
TEST_F(CategoryTest, GenerateSlugFromName) {
    Category category("Test Category Name");
    category.generateSlugFromName();
    
    EXPECT_EQ(category.getSlug(), "test-category-name");
}

// Test validation method
TEST_F(CategoryTest, ValidationMethod) {
    // Valid category
    Category validCategory("Valid Category");
    EXPECT_TRUE(validCategory.isValid());
    EXPECT_TRUE(validCategory.validate().empty());
    
    // Invalid category - empty name
    Category invalidCategory;
    invalidCategory.setName("");
    EXPECT_FALSE(invalidCategory.isValid());
    auto errors = invalidCategory.validate();
    EXPECT_FALSE(errors.empty());
    EXPECT_TRUE(std::find(errors.begin(), errors.end(), "Category name is required") != errors.end());
}

// Test setters update timestamp
TEST_F(CategoryTest, SettersUpdateTimestamp) {
    Category category("Test");
    auto initialTime = category.getUpdatedAt();
    
    // Small delay to ensure timestamp difference
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    
    category.setName("Updated Name");
    EXPECT_GT(category.getUpdatedAt().timestamp(), initialTime.timestamp());
}

// Test position setter
TEST_F(CategoryTest, PositionSetter) {
    Category category("Test");
    
    category.setPosition(5);
    EXPECT_EQ(category.getPosition(), 5);
    
    category.setPosition(0);
    EXPECT_EQ(category.getPosition(), 0);
}

// Test active/deleted flags
TEST_F(CategoryTest, ActiveDeletedFlags) {
    Category category("Test");
    
    EXPECT_TRUE(category.isActive());
    EXPECT_FALSE(category.isDeleted());
    
    category.setActive(false);
    EXPECT_FALSE(category.isActive());
    
    category.setDeleted(true);
    EXPECT_TRUE(category.isDeleted());
}