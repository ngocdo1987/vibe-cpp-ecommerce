#ifndef PRODUCT_H
#define PRODUCT_H

#include <string>
#include <vector>
#include <memory>
#include <Poco/Decimal.h>
#include <Poco/DateTime.h>

// Forward declaration
class Category;

/**
 * Product class
 * 
 * Represents a product entity with all attributes for ecommerce functionality.
 * Provides validation logic, business methods, and category management.
 * 
 * Key features:
 * - Required fields: name and price
 * - SKU uniqueness validation
 * - Stock quantity tracking
 * - SEO-friendly slug generation
 * - Category associations
 * - Soft delete support
 * - Active/inactive status
 */
class Product {
public:
    /**
     * Constructor with required fields
     * 
     * @param name Product name (required)
     * @param price Product price (required, must be positive)
     * @param currency Currency code (default: "USD")
     */
    Product(const std::string& name, const Poco::Decimal& price, const std::string& currency = "USD");
    
    /**
     * Default constructor for database loading
     */
    Product();
    
    /**
     * Virtual destructor
     */
    virtual ~Product() = default;
    
    // Getters
    int getId() const;
    std::string getSku() const;
    std::string getName() const;
    std::string getDescription() const;
    Poco::Decimal getPrice() const;
    std::string getCurrency() const;
    int getStockQuantity() const;
    std::string getSlug() const;
    bool isActive() const;
    bool isDeleted() const;
    Poco::DateTime getCreatedAt() const;
    Poco::DateTime getUpdatedAt() const;
    
    // Setters with validation
    void setSku(const std::string& sku);
    void setName(const std::string& name);
    void setDescription(const std::string& description);
    void setPrice(const Poco::Decimal& price);
    void setCurrency(const std::string& currency);
    void setStockQuantity(int quantity);
    void setSlug(const std::string& slug);
    void setActive(bool active);
    void setDeleted(bool deleted);
    void setId(int id);
    void setCreatedAt(const Poco::DateTime& createdAt);
    void setUpdatedAt(const Poco::DateTime& updatedAt);
    
    // Business logic methods
    bool isInStock() const;
    std::string getStockStatus() const;  // "In Stock" or "Out of Stock"
    void generateSlugFromName();
    
    // Validation methods
    std::vector<std::string> validate() const;
    bool isValid() const;
    
    // Category management
    void addCategory(std::shared_ptr<Category> category);
    void removeCategory(int categoryId);
    std::vector<std::shared_ptr<Category>> getCategories() const;
    
private:
    int _id;
    std::string _sku;
    std::string _name;
    std::string _description;
    Poco::Decimal _price;
    std::string _currency;
    int _stockQuantity;
    std::string _slug;
    bool _active;
    bool _deleted;
    Poco::DateTime _createdAt;
    Poco::DateTime _updatedAt;
    std::vector<std::shared_ptr<Category>> _categories;
};

#endif // PRODUCT_H