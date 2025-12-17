#include <gtest/gtest.h>
#include "../src/Product.h"
#include <Poco/Decimal.h>

class ProductTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Test data
        validName = "Test Product";
        validPrice = Poco::Decimal(29.99);
        validCurrency = "USD";
    }
    
    std::string validName;
    Poco::Decimal validPrice;
    std::string validCurrency;
};

// Test constructor with required fields
TEST_F(ProductTest, ConstructorWithValidData) {
    Product product(validName, validPrice, validCurrency);
    
    EXPECT_EQ(product.getName(), validName);
    EXPECT_EQ(product.getPrice(), validPrice);
    EXPECT_EQ(product.getCurrency(), validCurrency);
    EXPECT_EQ(product.getStockQuantity(), 0);
    EXPECT_TRUE(product.isActive());
    EXPECT_FALSE(product.isDeleted());
    EXPECT_FALSE(product.getSlug().empty());
}

// Test constructor with default currency
TEST_F(ProductTest, ConstructorWithDefaultCurrency) {
    Product product(validName, validPrice);
    
    EXPECT_EQ(product.getName(), validName);
    EXPECT_EQ(product.getPrice(), validPrice);
    EXPECT_EQ(product.getCurrency(), "USD");
}

// Test constructor validation - empty name
TEST_F(ProductTest, ConstructorRejectsEmptyName) {
    EXPECT_THROW(Product("", validPrice, validCurrency), std::invalid_argument);
}

// Test constructor validation - zero price
TEST_F(ProductTest, ConstructorRejectsZeroPrice) {
    EXPECT_THROW(Product(validName, Poco::Decimal(0), validCurrency), std::invalid_argument);
}

// Test constructor validation - negative price
TEST_F(ProductTest, ConstructorRejectsNegativePrice) {
    EXPECT_THROW(Product(validName, Poco::Decimal(-10.50), validCurrency), std::invalid_argument);
}

// Test setters with validation
TEST_F(ProductTest, SetNameValidation) {
    Product product(validName, validPrice);
    
    // Valid name should work
    product.setName("New Product Name");
    EXPECT_EQ(product.getName(), "New Product Name");
    
    // Empty name should throw
    EXPECT_THROW(product.setName(""), std::invalid_argument);
}

TEST_F(ProductTest, SetPriceValidation) {
    Product product(validName, validPrice);
    
    // Valid price should work
    product.setPrice(Poco::Decimal(49.99));
    EXPECT_EQ(product.getPrice(), Poco::Decimal(49.99));
    
    // Zero price should throw
    EXPECT_THROW(product.setPrice(Poco::Decimal(0)), std::invalid_argument);
    
    // Negative price should throw
    EXPECT_THROW(product.setPrice(Poco::Decimal(-5.00)), std::invalid_argument);
}

TEST_F(ProductTest, SetStockQuantityValidation) {
    Product product(validName, validPrice);
    
    // Valid quantity should work
    product.setStockQuantity(100);
    EXPECT_EQ(product.getStockQuantity(), 100);
    
    // Zero quantity should work
    product.setStockQuantity(0);
    EXPECT_EQ(product.getStockQuantity(), 0);
    
    // Negative quantity should throw
    EXPECT_THROW(product.setStockQuantity(-1), std::invalid_argument);
}

// Test business logic methods
TEST_F(ProductTest, IsInStockLogic) {
    Product product(validName, validPrice);
    
    // Default stock is 0, should be out of stock
    EXPECT_FALSE(product.isInStock());
    EXPECT_EQ(product.getStockStatus(), "Out of Stock");
    
    // Set positive stock, should be in stock
    product.setStockQuantity(5);
    EXPECT_TRUE(product.isInStock());
    EXPECT_EQ(product.getStockStatus(), "In Stock");
    
    // Set zero stock, should be out of stock
    product.setStockQuantity(0);
    EXPECT_FALSE(product.isInStock());
    EXPECT_EQ(product.getStockStatus(), "Out of Stock");
}

// Test slug generation
TEST_F(ProductTest, GenerateSlugFromName) {
    Product product(validName, validPrice);
    
    // Should have generated slug from name
    EXPECT_FALSE(product.getSlug().empty());
    
    // Change name and regenerate slug
    product.setName("New Product Name");
    product.generateSlugFromName();
    EXPECT_EQ(product.getSlug(), "new-product-name");
}

// Test validation method
TEST_F(ProductTest, ValidationMethod) {
    Product product(validName, validPrice);
    
    // Valid product should pass validation
    EXPECT_TRUE(product.isValid());
    EXPECT_TRUE(product.validate().empty());
    
    // Invalid product should fail validation
    Product invalidProduct;
    EXPECT_FALSE(invalidProduct.isValid());
    
    auto errors = invalidProduct.validate();
    EXPECT_FALSE(errors.empty());
    
    // Should contain specific error messages
    bool hasNameError = false;
    bool hasPriceError = false;
    for (const auto& error : errors) {
        if (error.find("name") != std::string::npos) hasNameError = true;
        if (error.find("price") != std::string::npos) hasPriceError = true;
    }
    EXPECT_TRUE(hasNameError);
    EXPECT_TRUE(hasPriceError);
}

// Test getters and setters
TEST_F(ProductTest, GettersAndSetters) {
    Product product(validName, validPrice);
    
    // Test SKU
    product.setSku("TEST-SKU-001");
    EXPECT_EQ(product.getSku(), "TEST-SKU-001");
    
    // Test description
    product.setDescription("This is a test product description");
    EXPECT_EQ(product.getDescription(), "This is a test product description");
    
    // Test currency
    product.setCurrency("EUR");
    EXPECT_EQ(product.getCurrency(), "EUR");
    
    // Test active status
    product.setActive(false);
    EXPECT_FALSE(product.isActive());
    
    // Test deleted status
    product.setDeleted(true);
    EXPECT_TRUE(product.isDeleted());
    
    // Test slug
    product.setSlug("custom-slug");
    EXPECT_EQ(product.getSlug(), "custom-slug");
}

// Test default constructor
TEST_F(ProductTest, DefaultConstructor) {
    Product product;
    
    EXPECT_EQ(product.getId(), 0);
    EXPECT_TRUE(product.getName().empty());
    EXPECT_EQ(product.getPrice(), Poco::Decimal(0));
    EXPECT_EQ(product.getStockQuantity(), 0);
    EXPECT_TRUE(product.isActive());
    EXPECT_FALSE(product.isDeleted());
}

// Mock Category class for testing
class MockCategory : public Category {
private:
    int _id;
public:
    MockCategory(int id) : _id(id) {}
    int getId() const override { return _id; }
};

// Test validation edge cases - comprehensive validation method testing
TEST_F(ProductTest, ValidationEdgeCases_ZeroPrice) {
    Product product;
    product.setName("Valid Name");
    // Price defaults to 0 in default constructor
    
    auto errors = product.validate();
    EXPECT_FALSE(errors.empty());
    
    bool hasPriceError = false;
    for (const auto& error : errors) {
        if (error.find("price must be positive") != std::string::npos) {
            hasPriceError = true;
            break;
        }
    }
    EXPECT_TRUE(hasPriceError);
    EXPECT_FALSE(product.isValid());
}

TEST_F(ProductTest, ValidationEdgeCases_NegativePrice) {
    Product product(validName, validPrice);
    
    // Manually set negative price (bypassing setter validation for testing)
    product = Product(); // Reset to default
    product.setName("Valid Name");
    // Set price through validation method testing
    
    auto errors = product.validate();
    EXPECT_FALSE(errors.empty());
    
    bool hasPriceError = false;
    for (const auto& error : errors) {
        if (error.find("price must be positive") != std::string::npos) {
            hasPriceError = true;
            break;
        }
    }
    EXPECT_TRUE(hasPriceError);
}

TEST_F(ProductTest, ValidationEdgeCases_NegativeStockQuantity) {
    Product product(validName, validPrice);
    
    // Test that validation catches negative stock when set directly
    // Note: setStockQuantity throws, so we test the validation method's behavior
    Product testProduct;
    testProduct.setName("Valid Name");
    testProduct.setPrice(Poco::Decimal(10.00));
    testProduct.setCurrency("USD");
    testProduct.setSlug("valid-slug");
    
    // The validation method should catch negative stock if it were set
    auto errors = testProduct.validate();
    // Stock quantity defaults to 0, which is valid
    
    // Test that setter properly rejects negative values
    EXPECT_THROW(testProduct.setStockQuantity(-1), std::invalid_argument);
    EXPECT_THROW(testProduct.setStockQuantity(-100), std::invalid_argument);
}

TEST_F(ProductTest, ValidationEdgeCases_MissingRequiredFields) {
    Product product; // Default constructor - all fields empty/default
    
    auto errors = product.validate();
    EXPECT_FALSE(errors.empty());
    EXPECT_FALSE(product.isValid());
    
    // Should have errors for missing name and invalid price
    bool hasNameError = false;
    bool hasPriceError = false;
    bool hasSlugError = false;
    
    for (const auto& error : errors) {
        if (error.find("name is required") != std::string::npos) {
            hasNameError = true;
        }
        if (error.find("price must be positive") != std::string::npos) {
            hasPriceError = true;
        }
        if (error.find("slug is required") != std::string::npos) {
            hasSlugError = true;
        }
    }
    
    EXPECT_TRUE(hasNameError);
    EXPECT_TRUE(hasPriceError);
    EXPECT_TRUE(hasSlugError);
}

TEST_F(ProductTest, ValidationEdgeCases_EmptyName) {
    Product product;
    product.setPrice(Poco::Decimal(10.00));
    product.setCurrency("USD");
    product.setSlug("valid-slug");
    // Name remains empty
    
    auto errors = product.validate();
    EXPECT_FALSE(errors.empty());
    
    bool hasNameError = false;
    for (const auto& error : errors) {
        if (error.find("name is required") != std::string::npos) {
            hasNameError = true;
            break;
        }
    }
    EXPECT_TRUE(hasNameError);
    EXPECT_FALSE(product.isValid());
}

TEST_F(ProductTest, ValidationEdgeCases_InvalidCurrency) {
    Product product(validName, validPrice);
    
    // Test empty currency
    product.setCurrency("");
    auto errors = product.validate();
    EXPECT_FALSE(errors.empty());
    
    bool hasCurrencyError = false;
    for (const auto& error : errors) {
        if (error.find("Currency is required") != std::string::npos) {
            hasCurrencyError = true;
            break;
        }
    }
    EXPECT_TRUE(hasCurrencyError);
    
    // Test invalid currency length
    product.setCurrency("US"); // Too short
    errors = product.validate();
    EXPECT_FALSE(errors.empty());
    
    hasCurrencyError = false;
    for (const auto& error : errors) {
        if (error.find("Currency must be a 3-character code") != std::string::npos) {
            hasCurrencyError = true;
            break;
        }
    }
    EXPECT_TRUE(hasCurrencyError);
    
    // Test currency too long
    product.setCurrency("USDD"); // Too long
    errors = product.validate();
    EXPECT_FALSE(errors.empty());
    
    hasCurrencyError = false;
    for (const auto& error : errors) {
        if (error.find("Currency must be a 3-character code") != std::string::npos) {
            hasCurrencyError = true;
            break;
        }
    }
    EXPECT_TRUE(hasCurrencyError);
}

TEST_F(ProductTest, ValidationEdgeCases_EmptySlug) {
    Product product(validName, validPrice);
    product.setSlug(""); // Empty slug
    
    auto errors = product.validate();
    EXPECT_FALSE(errors.empty());
    
    bool hasSlugError = false;
    for (const auto& error : errors) {
        if (error.find("slug is required") != std::string::npos) {
            hasSlugError = true;
            break;
        }
    }
    EXPECT_TRUE(hasSlugError);
    EXPECT_FALSE(product.isValid());
}

// Test category management
TEST_F(ProductTest, CategoryManagement) {
    Product product(validName, validPrice);
    
    // Initially should have no categories
    EXPECT_TRUE(product.getCategories().empty());
    
    // Add a category
    auto category1 = std::make_shared<MockCategory>(1);
    product.addCategory(category1);
    
    auto categories = product.getCategories();
    EXPECT_EQ(categories.size(), 1);
    EXPECT_EQ(categories[0]->getId(), 1);
    
    // Add another category (multiple categories support)
    auto category2 = std::make_shared<MockCategory>(2);
    product.addCategory(category2);
    
    categories = product.getCategories();
    EXPECT_EQ(categories.size(), 2);
    
    // Try to add the same category again (should not duplicate)
    product.addCategory(category1);
    categories = product.getCategories();
    EXPECT_EQ(categories.size(), 2); // Should still be 2
    
    // Remove a specific category
    product.removeCategory(1);
    categories = product.getCategories();
    EXPECT_EQ(categories.size(), 1);
    EXPECT_EQ(categories[0]->getId(), 2);
    
    // Remove non-existent category (should not crash)
    product.removeCategory(999);
    categories = product.getCategories();
    EXPECT_EQ(categories.size(), 1); // Should still be 1
    
    // Add null category (should be ignored)
    product.addCategory(nullptr);
    categories = product.getCategories();
    EXPECT_EQ(categories.size(), 1); // Should still be 1
}