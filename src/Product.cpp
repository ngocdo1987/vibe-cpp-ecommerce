#include "Product.h"
#include "Category.h"
#include "SlugService.h"
#include <algorithm>
#include <stdexcept>

Product::Product(const std::string& name, const Poco::Decimal& price, const std::string& currency)
    : _id(0)
    , _name(name)
    , _price(price)
    , _currency(currency)
    , _stockQuantity(0)
    , _active(true)
    , _deleted(false)
    , _createdAt()
    , _updatedAt()
{
    // Validate required fields
    if (name.empty()) {
        throw std::invalid_argument("Product name is required");
    }
    if (price <= 0) {
        throw std::invalid_argument("Product price must be positive");
    }
    
    // Generate slug from name
    generateSlugFromName();
    
    // Set timestamps
    _createdAt = Poco::DateTime();
    _updatedAt = _createdAt;
}

Product::Product()
    : _id(0)
    , _price(0)
    , _stockQuantity(0)
    , _active(true)
    , _deleted(false)
    , _createdAt()
    , _updatedAt()
{
}

// Getters
int Product::getId() const {
    return _id;
}

std::string Product::getSku() const {
    return _sku;
}

std::string Product::getName() const {
    return _name;
}

std::string Product::getDescription() const {
    return _description;
}

Poco::Decimal Product::getPrice() const {
    return _price;
}

std::string Product::getCurrency() const {
    return _currency;
}

int Product::getStockQuantity() const {
    return _stockQuantity;
}

std::string Product::getSlug() const {
    return _slug;
}

bool Product::isActive() const {
    return _active;
}

bool Product::isDeleted() const {
    return _deleted;
}

Poco::DateTime Product::getCreatedAt() const {
    return _createdAt;
}

Poco::DateTime Product::getUpdatedAt() const {
    return _updatedAt;
}

// Setters with validation
void Product::setSku(const std::string& sku) {
    _sku = sku;
    _updatedAt = Poco::DateTime();
}

void Product::setName(const std::string& name) {
    if (name.empty()) {
        throw std::invalid_argument("Product name cannot be empty");
    }
    _name = name;
    _updatedAt = Poco::DateTime();
}

void Product::setDescription(const std::string& description) {
    _description = description;
    _updatedAt = Poco::DateTime();
}

void Product::setPrice(const Poco::Decimal& price) {
    if (price <= 0) {
        throw std::invalid_argument("Product price must be positive");
    }
    _price = price;
    _updatedAt = Poco::DateTime();
}

void Product::setCurrency(const std::string& currency) {
    _currency = currency;
    _updatedAt = Poco::DateTime();
}

void Product::setStockQuantity(int quantity) {
    if (quantity < 0) {
        throw std::invalid_argument("Stock quantity cannot be negative");
    }
    _stockQuantity = quantity;
    _updatedAt = Poco::DateTime();
}

void Product::setSlug(const std::string& slug) {
    _slug = slug;
    _updatedAt = Poco::DateTime();
}

void Product::setActive(bool active) {
    _active = active;
    _updatedAt = Poco::DateTime();
}

void Product::setDeleted(bool deleted) {
    _deleted = deleted;
    _updatedAt = Poco::DateTime();
}

void Product::setId(int id) {
    _id = id;
}

void Product::setCreatedAt(const Poco::DateTime& createdAt) {
    _createdAt = createdAt;
}

void Product::setUpdatedAt(const Poco::DateTime& updatedAt) {
    _updatedAt = updatedAt;
}

// Business logic methods
bool Product::isInStock() const {
    return _stockQuantity > 0;
}

std::string Product::getStockStatus() const {
    return isInStock() ? "In Stock" : "Out of Stock";
}

void Product::generateSlugFromName() {
    if (!_name.empty()) {
        _slug = SlugService::generate(_name);
    }
}

// Validation methods
std::vector<std::string> Product::validate() const {
    std::vector<std::string> errors;
    
    // Required field validation
    if (_name.empty()) {
        errors.push_back("Product name is required");
    }
    
    if (_price <= 0) {
        errors.push_back("Product price must be positive");
    }
    
    // Stock quantity validation
    if (_stockQuantity < 0) {
        errors.push_back("Stock quantity cannot be negative");
    }
    
    // Currency validation (basic check)
    if (_currency.empty()) {
        errors.push_back("Currency is required");
    } else if (_currency.length() != 3) {
        errors.push_back("Currency must be a 3-character code (e.g., USD, EUR)");
    }
    
    // Slug validation
    if (_slug.empty()) {
        errors.push_back("Product slug is required");
    } else if (!SlugService::isValid(_slug)) {
        errors.push_back("Product slug format is invalid");
    }
    
    return errors;
}

bool Product::isValid() const {
    return validate().empty();
}

// Category management
void Product::addCategory(std::shared_ptr<Category> category) {
    if (!category) {
        return;
    }
    
    // Check if category is already added
    int categoryId = category->getId();
    auto it = std::find_if(_categories.begin(), _categories.end(),
        [categoryId](const std::shared_ptr<Category>& cat) {
            return cat && cat->getId() == categoryId;
        });
    
    if (it == _categories.end()) {
        _categories.push_back(category);
        _updatedAt = Poco::DateTime();
    }
}

void Product::removeCategory(int categoryId) {
    auto it = std::remove_if(_categories.begin(), _categories.end(),
        [categoryId](const std::shared_ptr<Category>& cat) {
            return cat && cat->getId() == categoryId;
        });
    
    if (it != _categories.end()) {
        _categories.erase(it, _categories.end());
        _updatedAt = Poco::DateTime();
    }
}

std::vector<std::shared_ptr<Category>> Product::getCategories() const {
    return _categories;
}