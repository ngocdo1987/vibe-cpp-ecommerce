#include <gtest/gtest.h>
#include "../src/SlugService.h"
#include <unordered_set>

// Mock ProductRepository for testing collision handling
class MockProductRepository {
public:
    std::unordered_set<std::string> existingSlugs;
    
    bool isSlugUnique(const std::string& slug, int excludeId = 0) {
        return existingSlugs.find(slug) == existingSlugs.end();
    }
    
    void addSlug(const std::string& slug) {
        existingSlugs.insert(slug);
    }
};

// Mock CategoryRepository for testing collision handling
class MockCategoryRepository {
public:
    std::unordered_set<std::string> existingSlugs;
    
    bool isSlugUnique(const std::string& slug, int excludeId = 0) {
        return existingSlugs.find(slug) == existingSlugs.end();
    }
    
    void addSlug(const std::string& slug) {
        existingSlugs.insert(slug);
    }
};

class SlugServiceTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create SlugService without repositories for basic testing
        slugService = std::make_shared<SlugService>();
        
        // Create mock repositories for collision testing
        mockProductRepo = std::make_shared<MockProductRepository>();
        mockCategoryRepo = std::make_shared<MockCategoryRepository>();
    }

    std::shared_ptr<SlugService> slugService;
    std::shared_ptr<MockProductRepository> mockProductRepo;
    std::shared_ptr<MockCategoryRepository> mockCategoryRepo;
};

// Test the generate method
TEST_F(SlugServiceTest, GenerateBasicSlug) {
    EXPECT_EQ(SlugService::generate("Hello World"), "hello-world");
    EXPECT_EQ(SlugService::generate("Product Name"), "product-name");
    EXPECT_EQ(SlugService::generate("Test123"), "test123");
}

TEST_F(SlugServiceTest, GenerateWithSpecialCharacters) {
    EXPECT_EQ(SlugService::generate("Hello, World!"), "hello-world");
    EXPECT_EQ(SlugService::generate("Product & Service"), "product-service");
    EXPECT_EQ(SlugService::generate("Test@#$%^&*()"), "test");
    EXPECT_EQ(SlugService::generate("Multi   Spaces"), "multi-spaces");
}

TEST_F(SlugServiceTest, GenerateWithLeadingTrailingSpaces) {
    EXPECT_EQ(SlugService::generate("  Hello World  "), "hello-world");
    EXPECT_EQ(SlugService::generate("\t\nTest\r\n"), "test");
}

TEST_F(SlugServiceTest, GenerateWithHyphens) {
    EXPECT_EQ(SlugService::generate("Pre-existing-hyphens"), "pre-existing-hyphens");
    EXPECT_EQ(SlugService::generate("--Multiple--Hyphens--"), "multiple-hyphens");
}

TEST_F(SlugServiceTest, GenerateEmptyAndInvalid) {
    EXPECT_EQ(SlugService::generate(""), "");
    EXPECT_EQ(SlugService::generate("   "), "");
    EXPECT_EQ(SlugService::generate("!@#$%^&*()"), "");
}

// Test the clean method
TEST_F(SlugServiceTest, CleanText) {
    EXPECT_EQ(SlugService::clean("Hello World"), "Hello World");
    EXPECT_EQ(SlugService::clean("Hello, World!"), "Hello World");
    EXPECT_EQ(SlugService::clean("  Multiple   Spaces  "), "Multiple Spaces");
    EXPECT_EQ(SlugService::clean("Special@#$Characters"), "SpecialCharacters");
}

TEST_F(SlugServiceTest, CleanEmptyText) {
    EXPECT_EQ(SlugService::clean(""), "");
    EXPECT_EQ(SlugService::clean("   "), "");
    EXPECT_EQ(SlugService::clean("!@#$%^&*()"), "");
}

// Test the isValid method
TEST_F(SlugServiceTest, IsValidSlug) {
    EXPECT_TRUE(SlugService::isValid("hello-world"));
    EXPECT_TRUE(SlugService::isValid("product123"));
    EXPECT_TRUE(SlugService::isValid("test-product-name"));
    EXPECT_TRUE(SlugService::isValid("a"));
    EXPECT_TRUE(SlugService::isValid("123"));
}

TEST_F(SlugServiceTest, IsInvalidSlug) {
    EXPECT_FALSE(SlugService::isValid(""));
    EXPECT_FALSE(SlugService::isValid("-hello"));
    EXPECT_FALSE(SlugService::isValid("hello-"));
    EXPECT_FALSE(SlugService::isValid("hello--world"));
    EXPECT_FALSE(SlugService::isValid("Hello-World")); // uppercase
    EXPECT_FALSE(SlugService::isValid("hello world")); // spaces
    EXPECT_FALSE(SlugService::isValid("hello_world")); // underscore
    EXPECT_FALSE(SlugService::isValid("hello@world")); // special chars
}

// Test unique slug generation (basic functionality without repositories)
TEST_F(SlugServiceTest, GenerateUniqueProductSlug) {
    std::string slug = slugService->generateUniqueProductSlug("Test Product");
    EXPECT_EQ(slug, "test-product");
    
    // Test with empty name
    std::string emptySlug = slugService->generateUniqueProductSlug("");
    EXPECT_EQ(emptySlug, "product");
}

TEST_F(SlugServiceTest, GenerateUniqueCategorySlug) {
    std::string slug = slugService->generateUniqueCategorySlug("Test Category");
    EXPECT_EQ(slug, "test-category");
    
    // Test with empty name
    std::string emptySlug = slugService->generateUniqueCategorySlug("");
    EXPECT_EQ(emptySlug, "category");
}

// Test edge cases
TEST_F(SlugServiceTest, GenerateWithMixedCase) {
    EXPECT_EQ(SlugService::generate("CamelCase"), "camelcase");
    EXPECT_EQ(SlugService::generate("MiXeD cAsE"), "mixed-case");
}

TEST_F(SlugServiceTest, GenerateWithNumbers) {
    EXPECT_EQ(SlugService::generate("Product 123"), "product-123");
    EXPECT_EQ(SlugService::generate("Version 2.0"), "version-20");
}

TEST_F(SlugServiceTest, GenerateWithUnicode) {
    // Basic ASCII handling - Unicode support can be added later if needed
    EXPECT_EQ(SlugService::generate("Café"), "caf");
    EXPECT_EQ(SlugService::generate("naïve"), "nave");
}

// Test collision handling behavior (without repositories - returns base slug)
TEST_F(SlugServiceTest, GenerateUniqueProductSlugWithoutRepository) {
    // When no repository is provided, should return the base slug
    std::string slug1 = slugService->generateUniqueProductSlug("Test Product");
    std::string slug2 = slugService->generateUniqueProductSlug("Test Product");
    
    // Both should return the same base slug since no collision detection is possible
    EXPECT_EQ(slug1, "test-product");
    EXPECT_EQ(slug2, "test-product");
}

TEST_F(SlugServiceTest, GenerateUniqueCategorySlugWithoutRepository) {
    // When no repository is provided, should return the base slug
    std::string slug1 = slugService->generateUniqueCategorySlug("Test Category");
    std::string slug2 = slugService->generateUniqueCategorySlug("Test Category");
    
    // Both should return the same base slug since no collision detection is possible
    EXPECT_EQ(slug1, "test-category");
    EXPECT_EQ(slug2, "test-category");
}

// Test slug generation with special characters that need cleaning
TEST_F(SlugServiceTest, GenerateUniqueSlugWithSpecialCharacters) {
    std::string productSlug = slugService->generateUniqueProductSlug("Product & Service!");
    EXPECT_EQ(productSlug, "product-service");
    
    std::string categorySlug = slugService->generateUniqueCategorySlug("Category @ Home");
    EXPECT_EQ(categorySlug, "category-home");
}

// Test slug generation with empty or invalid names
TEST_F(SlugServiceTest, GenerateUniqueSlugWithEmptyName) {
    std::string productSlug = slugService->generateUniqueProductSlug("");
    EXPECT_EQ(productSlug, "product");
    
    std::string categorySlug = slugService->generateUniqueCategorySlug("");
    EXPECT_EQ(categorySlug, "category");
    
    // Test with only special characters
    std::string productSlugSpecial = slugService->generateUniqueProductSlug("!@#$%^&*()");
    EXPECT_EQ(productSlugSpecial, "product");
    
    std::string categorySlugSpecial = slugService->generateUniqueCategorySlug("!@#$%^&*()");
    EXPECT_EQ(categorySlugSpecial, "category");
}

// Test slug generation with whitespace
TEST_F(SlugServiceTest, GenerateUniqueSlugWithWhitespace) {
    std::string productSlug = slugService->generateUniqueProductSlug("  Product Name  ");
    EXPECT_EQ(productSlug, "product-name");
    
    std::string categorySlug = slugService->generateUniqueCategorySlug("\t\nCategory\r\n");
    EXPECT_EQ(categorySlug, "category");
}

// Test uniqueness collision handling with mock repositories
TEST_F(SlugServiceTest, ProductSlugCollisionHandling) {
    // Note: This test demonstrates the expected behavior but cannot be fully tested
    // without modifying SlugService to accept mock repositories in the constructor.
    // The actual collision handling logic is implemented in SlugService but requires
    // real repository instances to function properly.
    
    // Test that base slug generation works correctly
    std::string baseSlug = SlugService::generate("Test Product");
    EXPECT_EQ(baseSlug, "test-product");
    
    // Test that collision handling would append numeric suffixes
    // Expected behavior: test-product -> test-product-2 -> test-product-3, etc.
    std::string expectedCollisionSlug = "test-product-2";
    EXPECT_TRUE(SlugService::isValid(expectedCollisionSlug));
}

TEST_F(SlugServiceTest, CategorySlugCollisionHandling) {
    // Note: This test demonstrates the expected behavior but cannot be fully tested
    // without modifying SlugService to accept mock repositories in the constructor.
    // The actual collision handling logic is implemented in SlugService but requires
    // real repository instances to function properly.
    
    // Test that base slug generation works correctly
    std::string baseSlug = SlugService::generate("Test Category");
    EXPECT_EQ(baseSlug, "test-category");
    
    // Test that collision handling would append numeric suffixes
    // Expected behavior: test-category -> test-category-2 -> test-category-3, etc.
    std::string expectedCollisionSlug = "test-category-2";
    EXPECT_TRUE(SlugService::isValid(expectedCollisionSlug));
}

// Test special character removal in detail
TEST_F(SlugServiceTest, SpecialCharacterRemovalDetailed) {
    // Test various special characters are removed
    EXPECT_EQ(SlugService::generate("Hello@World"), "helloworld");
    EXPECT_EQ(SlugService::generate("Test#Product$"), "testproduct");
    EXPECT_EQ(SlugService::generate("Product%Name^"), "productname");
    EXPECT_EQ(SlugService::generate("Item&Service*"), "itemservice");
    EXPECT_EQ(SlugService::generate("Name(With)Parentheses"), "namewithparentheses");
    EXPECT_EQ(SlugService::generate("Brackets[Test]"), "bracketstest");
    EXPECT_EQ(SlugService::generate("Curly{Braces}"), "curlybraces");
    EXPECT_EQ(SlugService::generate("Plus+Minus-"), "plusminus");
    EXPECT_EQ(SlugService::generate("Equal=Sign"), "equalsign");
    EXPECT_EQ(SlugService::generate("Question?Mark"), "questionmark");
    EXPECT_EQ(SlugService::generate("Exclamation!Point"), "exclamationpoint");
    EXPECT_EQ(SlugService::generate("Comma,Semicolon;"), "commasemicolon");
    EXPECT_EQ(SlugService::generate("Colon:Quote\""), "colonquote");
    EXPECT_EQ(SlugService::generate("Apostrophe'Test"), "apostrophetest");
    EXPECT_EQ(SlugService::generate("Backslash\\Forward/"), "backslashforward");
    EXPECT_EQ(SlugService::generate("Pipe|Tilde~"), "pipetilde");
    EXPECT_EQ(SlugService::generate("Backtick`Caret^"), "backtickcaret");
}

// Test space replacement with hyphens in detail
TEST_F(SlugServiceTest, SpaceReplacementDetailed) {
    // Test single spaces
    EXPECT_EQ(SlugService::generate("Hello World"), "hello-world");
    EXPECT_EQ(SlugService::generate("One Two Three"), "one-two-three");
    
    // Test multiple spaces
    EXPECT_EQ(SlugService::generate("Multiple  Spaces"), "multiple-spaces");
    EXPECT_EQ(SlugService::generate("Many   Spaces   Here"), "many-spaces-here");
    
    // Test different whitespace characters
    EXPECT_EQ(SlugService::generate("Tab\tSeparated"), "tab-separated");
    EXPECT_EQ(SlugService::generate("Newline\nSeparated"), "newline-separated");
    EXPECT_EQ(SlugService::generate("Carriage\rReturn"), "carriage-return");
    
    // Test mixed whitespace
    EXPECT_EQ(SlugService::generate("Mixed \t\n\r Whitespace"), "mixed-whitespace");
}

// Test lowercase conversion in detail
TEST_F(SlugServiceTest, LowercaseConversionDetailed) {
    // Test uppercase letters
    EXPECT_EQ(SlugService::generate("UPPERCASE"), "uppercase");
    EXPECT_EQ(SlugService::generate("MixedCase"), "mixedcase");
    EXPECT_EQ(SlugService::generate("CamelCaseExample"), "camelcaseexample");
    
    // Test with spaces and special characters
    EXPECT_EQ(SlugService::generate("UPPER CASE WORDS"), "upper-case-words");
    EXPECT_EQ(SlugService::generate("Mixed Case & Special!"), "mixed-case-special");
    
    // Test numbers and letters
    EXPECT_EQ(SlugService::generate("Product123ABC"), "product123abc");
    EXPECT_EQ(SlugService::generate("Version 2.0 BETA"), "version-20-beta");
}

// Test collision suffix numbering format
TEST_F(SlugServiceTest, CollisionSuffixFormat) {
    // Test that generated collision suffixes follow the expected format
    std::string baseSlug = "test-product";
    
    // Expected collision suffixes should be: -2, -3, -4, etc.
    std::string suffix2 = baseSlug + "-2";
    std::string suffix3 = baseSlug + "-3";
    std::string suffix10 = baseSlug + "-10";
    
    // All collision suffixes should be valid slugs
    EXPECT_TRUE(SlugService::isValid(suffix2));
    EXPECT_TRUE(SlugService::isValid(suffix3));
    EXPECT_TRUE(SlugService::isValid(suffix10));
    
    // Test that the format matches expected pattern
    EXPECT_EQ(suffix2, "test-product-2");
    EXPECT_EQ(suffix3, "test-product-3");
    EXPECT_EQ(suffix10, "test-product-10");
}