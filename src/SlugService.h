#pragma once

#include <string>
#include <memory>

// Forward declarations
class ProductRepository;
class CategoryRepository;

/**
 * Service for generating and managing SEO-friendly URL slugs
 * 
 * The SlugService provides functionality to:
 * - Generate SEO-friendly slugs from text
 * - Ensure slug uniqueness for products and categories
 * - Validate slug format
 * - Clean and normalize text for slug generation
 */
class SlugService {
public:
    /**
     * Constructor for SlugService
     * 
     * @param productRepo Repository for checking product slug uniqueness
     * @param categoryRepo Repository for checking category slug uniqueness
     */
    SlugService(std::shared_ptr<ProductRepository> productRepo = nullptr, 
                std::shared_ptr<CategoryRepository> categoryRepo = nullptr);
    
    /**
     * Generate SEO-friendly slug from text
     * 
     * Converts text to lowercase, replaces spaces with hyphens,
     * and removes special characters to create a URL-safe slug.
     * 
     * @param text The input text to convert to a slug
     * @return SEO-friendly slug string
     */
    static std::string generate(const std::string& text);
    
    /**
     * Generate unique slug for products
     * 
     * Creates a slug from the product name and ensures it's unique
     * by checking against existing product slugs. If a collision is
     * detected, appends a numeric suffix (e.g., "product-name-2").
     * 
     * @param name The product name to generate slug from
     * @param excludeId Product ID to exclude from uniqueness check (for updates)
     * @return Unique product slug
     */
    std::string generateUniqueProductSlug(const std::string& name, int excludeId = 0);
    
    /**
     * Generate unique slug for categories
     * 
     * Creates a slug from the category name and ensures it's unique
     * by checking against existing category slugs. If a collision is
     * detected, appends a numeric suffix (e.g., "category-name-2").
     * 
     * @param name The category name to generate slug from
     * @param excludeId Category ID to exclude from uniqueness check (for updates)
     * @return Unique category slug
     */
    std::string generateUniqueCategorySlug(const std::string& name, int excludeId = 0);
    
    /**
     * Validate slug format
     * 
     * Checks if a slug meets the required format:
     * - Contains only lowercase letters, numbers, and hyphens
     * - Does not start or end with hyphens
     * - Does not contain consecutive hyphens
     * - Is not empty
     * 
     * @param slug The slug to validate
     * @return true if slug format is valid, false otherwise
     */
    static bool isValid(const std::string& slug);
    
    /**
     * Clean and normalize text for slug generation
     * 
     * Removes special characters, converts to lowercase,
     * and normalizes whitespace for slug generation.
     * 
     * @param text The text to clean
     * @return Cleaned and normalized text
     */
    static std::string clean(const std::string& text);

private:
    std::shared_ptr<ProductRepository> _productRepo;
    std::shared_ptr<CategoryRepository> _categoryRepo;
    
    /**
     * Remove special characters from text
     * 
     * Removes all characters except letters, numbers, spaces, and hyphens.
     * 
     * @param text The text to process
     * @return Text with special characters removed
     */
    static std::string removeSpecialChars(const std::string& text);
    
    /**
     * Convert text to lowercase
     * 
     * @param text The text to convert
     * @return Lowercase version of the text
     */
    static std::string toLowerCase(const std::string& text);
    
    /**
     * Replace spaces with specified replacement string
     * 
     * @param text The text to process
     * @param replacement The string to replace spaces with (default: "-")
     * @return Text with spaces replaced
     */
    static std::string replaceSpaces(const std::string& text, const std::string& replacement = "-");
    
    /**
     * Check if a product slug is unique
     * 
     * @param slug The slug to check
     * @param excludeId Product ID to exclude from uniqueness check (for updates)
     * @return true if slug is unique, false otherwise
     */
    bool isProductSlugUnique(const std::string& slug, int excludeId = 0);
    
    /**
     * Check if a category slug is unique
     * 
     * @param slug The slug to check
     * @param excludeId Category ID to exclude from uniqueness check (for updates)
     * @return true if slug is unique, false otherwise
     */
    bool isCategorySlugUnique(const std::string& slug, int excludeId = 0);
};