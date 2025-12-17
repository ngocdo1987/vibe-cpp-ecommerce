#include "SlugService.h"
#include <algorithm>
#include <cctype>
#include <regex>
#include <sstream>

// Forward declarations for repositories (will be included when repositories are implemented)
class ProductRepository {
public:
    virtual ~ProductRepository() = default;
    virtual bool isSlugUnique(const std::string& slug, int excludeId = 0) { return true; }
};

class CategoryRepository {
public:
    virtual ~CategoryRepository() = default;
    virtual bool isSlugUnique(const std::string& slug, int excludeId = 0) { return true; }
};

SlugService::SlugService(std::shared_ptr<ProductRepository> productRepo, 
                         std::shared_ptr<CategoryRepository> categoryRepo)
    : _productRepo(productRepo), _categoryRepo(categoryRepo) {
}

std::string SlugService::generate(const std::string& text) {
    if (text.empty()) {
        return "";
    }
    
    // Clean the text first
    std::string cleaned = clean(text);
    
    // Convert to lowercase
    std::string lowercased = toLowerCase(cleaned);
    
    // Replace spaces with hyphens
    std::string slugged = replaceSpaces(lowercased);
    
    // Remove any leading or trailing hyphens
    while (!slugged.empty() && slugged.front() == '-') {
        slugged.erase(0, 1);
    }
    while (!slugged.empty() && slugged.back() == '-') {
        slugged.pop_back();
    }
    
    // Replace multiple consecutive hyphens with single hyphen
    std::regex multipleHyphens("-+");
    slugged = std::regex_replace(slugged, multipleHyphens, "-");
    
    return slugged;
}

std::string SlugService::generateUniqueProductSlug(const std::string& name, int excludeId) {
    std::string baseSlug = generate(name);
    
    if (baseSlug.empty()) {
        baseSlug = "product";
    }
    
    // If no product repository is available, just return the base slug
    // This allows the service to work in testing scenarios
    if (!_productRepo) {
        return baseSlug;
    }
    
    // Check if the base slug is unique
    std::string candidateSlug = baseSlug;
    int suffix = 1;
    
    // Keep trying until we find a unique slug
    while (!isProductSlugUnique(candidateSlug, excludeId)) {
        suffix++;
        candidateSlug = baseSlug + "-" + std::to_string(suffix);
    }
    
    return candidateSlug;
}

std::string SlugService::generateUniqueCategorySlug(const std::string& name, int excludeId) {
    std::string baseSlug = generate(name);
    
    if (baseSlug.empty()) {
        baseSlug = "category";
    }
    
    // If no category repository is available, just return the base slug
    // This allows the service to work in testing scenarios
    if (!_categoryRepo) {
        return baseSlug;
    }
    
    // Check if the base slug is unique
    std::string candidateSlug = baseSlug;
    int suffix = 1;
    
    // Keep trying until we find a unique slug
    while (!isCategorySlugUnique(candidateSlug, excludeId)) {
        suffix++;
        candidateSlug = baseSlug + "-" + std::to_string(suffix);
    }
    
    return candidateSlug;
}

bool SlugService::isValid(const std::string& slug) {
    if (slug.empty()) {
        return false;
    }
    
    // Check if slug contains only valid characters (lowercase letters, numbers, hyphens)
    std::regex validChars("^[a-z0-9-]+$");
    if (!std::regex_match(slug, validChars)) {
        return false;
    }
    
    // Check if slug starts or ends with hyphen
    if (slug.front() == '-' || slug.back() == '-') {
        return false;
    }
    
    // Check for consecutive hyphens
    if (slug.find("--") != std::string::npos) {
        return false;
    }
    
    return true;
}

std::string SlugService::clean(const std::string& text) {
    if (text.empty()) {
        return "";
    }
    
    // Remove special characters
    std::string cleaned = removeSpecialChars(text);
    
    // Normalize whitespace (replace multiple spaces with single space)
    std::regex multipleSpaces("\\s+");
    cleaned = std::regex_replace(cleaned, multipleSpaces, " ");
    
    // Trim leading and trailing whitespace
    size_t start = cleaned.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) {
        return "";
    }
    
    size_t end = cleaned.find_last_not_of(" \t\n\r");
    return cleaned.substr(start, end - start + 1);
}

std::string SlugService::removeSpecialChars(const std::string& text) {
    std::string result;
    result.reserve(text.length());
    
    for (char c : text) {
        // Keep letters, numbers, spaces, and hyphens
        if (std::isalnum(c) || c == ' ' || c == '-') {
            result += c;
        } else if (std::isspace(c)) {
            // Convert other whitespace characters to spaces
            result += ' ';
        }
        // Skip all other special characters
    }
    
    return result;
}

std::string SlugService::toLowerCase(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(), 
                   [](unsigned char c) { return std::tolower(c); });
    return result;
}

std::string SlugService::replaceSpaces(const std::string& text, const std::string& replacement) {
    std::string result = text;
    
    // Replace all spaces with the replacement string
    size_t pos = 0;
    while ((pos = result.find(' ', pos)) != std::string::npos) {
        result.replace(pos, 1, replacement);
        pos += replacement.length();
    }
    
    return result;
}

bool SlugService::isProductSlugUnique(const std::string& slug, int excludeId) {
    if (!_productRepo) {
        // If no repository is available, assume slug is unique
        // This allows the service to work in testing scenarios
        return true;
    }
    
    // Call the repository's isSlugUnique method
    // This method will be available when ProductRepository is implemented
    // For now, we'll use a forward declaration approach
    return _productRepo->isSlugUnique(slug, excludeId);
}

bool SlugService::isCategorySlugUnique(const std::string& slug, int excludeId) {
    if (!_categoryRepo) {
        // If no repository is available, assume slug is unique
        // This allows the service to work in testing scenarios
        return true;
    }
    
    // Call the repository's isSlugUnique method
    // This method will be available when CategoryRepository is implemented
    // For now, we'll use a forward declaration approach
    return _categoryRepo->isSlugUnique(slug, excludeId);
}