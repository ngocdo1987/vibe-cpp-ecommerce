#include "Category.h"
#include "SlugService.h"
#include <algorithm>
#include <stdexcept>

Category::Category(const std::string& name, int parentId)
    : _id(0)
    , _name(name)
    , _parentId(parentId)
    , _position(0)
    , _active(true)
    , _deleted(false)
    , _createdAt()
    , _updatedAt()
{
    // Validate required fields
    if (name.empty()) {
        throw std::invalid_argument("Category name is required");
    }
    
    // Generate slug from name
    generateSlugFromName();
    
    // Set timestamps
    _createdAt = Poco::DateTime();
    _updatedAt = _createdAt;
}

Category::Category()
    : _id(0)
    , _parentId(0)
    , _position(0)
    , _active(true)
    , _deleted(false)
    , _createdAt()
    , _updatedAt()
{
}

// Getters
int Category::getId() const {
    return _id;
}

std::string Category::getName() const {
    return _name;
}

std::string Category::getSlug() const {
    return _slug;
}

int Category::getParentId() const {
    return _parentId;
}

int Category::getPosition() const {
    return _position;
}

bool Category::isActive() const {
    return _active;
}

bool Category::isDeleted() const {
    return _deleted;
}

Poco::DateTime Category::getCreatedAt() const {
    return _createdAt;
}

Poco::DateTime Category::getUpdatedAt() const {
    return _updatedAt;
}

// Setters with validation
void Category::setName(const std::string& name) {
    if (name.empty()) {
        throw std::invalid_argument("Category name cannot be empty");
    }
    _name = name;
    _updatedAt = Poco::DateTime();
}

void Category::setSlug(const std::string& slug) {
    _slug = slug;
    _updatedAt = Poco::DateTime();
}

void Category::setParentId(int parentId) {
    // Prevent self-reference
    if (parentId == _id && _id != 0) {
        throw std::invalid_argument("Category cannot be its own parent");
    }
    _parentId = parentId;
    _updatedAt = Poco::DateTime();
}

void Category::setPosition(int position) {
    _position = position;
    _updatedAt = Poco::DateTime();
}

void Category::setActive(bool active) {
    _active = active;
    _updatedAt = Poco::DateTime();
}

void Category::setDeleted(bool deleted) {
    _deleted = deleted;
    _updatedAt = Poco::DateTime();
}

void Category::setId(int id) {
    _id = id;
}

void Category::setCreatedAt(const Poco::DateTime& createdAt) {
    _createdAt = createdAt;
}

void Category::setUpdatedAt(const Poco::DateTime& updatedAt) {
    _updatedAt = updatedAt;
}

// Business logic methods
bool Category::isRootCategory() const {
    return _parentId == 0;
}

void Category::generateSlugFromName() {
    if (!_name.empty()) {
        _slug = SlugService::generate(_name);
    }
}

// Validation methods
std::vector<std::string> Category::validate() const {
    std::vector<std::string> errors;
    
    // Required field validation
    if (_name.empty()) {
        errors.push_back("Category name is required");
    }
    
    // Self-reference validation
    if (_parentId == _id && _id != 0) {
        errors.push_back("Category cannot be its own parent");
    }
    
    // Position validation (should be non-negative)
    if (_position < 0) {
        errors.push_back("Category position cannot be negative");
    }
    
    // Slug validation
    if (_slug.empty()) {
        errors.push_back("Category slug is required");
    } else if (!SlugService::isValid(_slug)) {
        errors.push_back("Category slug format is invalid");
    }
    
    return errors;
}

bool Category::isValid() const {
    return validate().empty();
}

// Hierarchy methods (for future use with repository)
std::shared_ptr<Category> Category::getParent() const {
    return _parent;
}

std::vector<std::shared_ptr<Category>> Category::getChildren() const {
    return _children;
}

std::vector<std::shared_ptr<Category>> Category::getAncestors() const {
    std::vector<std::shared_ptr<Category>> ancestors;
    
    auto current = _parent;
    while (current) {
        ancestors.push_back(current);
        current = current->getParent();
    }
    
    return ancestors;
}

std::vector<std::shared_ptr<Category>> Category::getDescendants() const {
    std::vector<std::shared_ptr<Category>> descendants;
    
    // Add all children
    for (const auto& child : _children) {
        if (child) {
            descendants.push_back(child);
            
            // Recursively add descendants of each child
            auto childDescendants = child->getDescendants();
            descendants.insert(descendants.end(), childDescendants.begin(), childDescendants.end());
        }
    }
    
    return descendants;
}

int Category::getLevel() const {
    int level = 0;
    auto current = _parent;
    
    while (current) {
        level++;
        current = current->getParent();
    }
    
    return level;
}

// Internal hierarchy management (used by repository)
void Category::setParent(std::shared_ptr<Category> parent) {
    _parent = parent;
    if (parent) {
        _parentId = parent->getId();
    } else {
        _parentId = 0;
    }
}

void Category::addChild(std::shared_ptr<Category> child) {
    if (!child) {
        return;
    }
    
    // Check if child is already added
    int childId = child->getId();
    auto it = std::find_if(_children.begin(), _children.end(),
        [childId](const std::shared_ptr<Category>& cat) {
            return cat && cat->getId() == childId;
        });
    
    if (it == _children.end()) {
        _children.push_back(child);
        child->setParent(shared_from_this());
    }
}

void Category::removeChild(int childId) {
    auto it = std::remove_if(_children.begin(), _children.end(),
        [childId](const std::shared_ptr<Category>& cat) {
            return cat && cat->getId() == childId;
        });
    
    if (it != _children.end()) {
        // Clear parent reference for removed children
        for (auto iter = it; iter != _children.end(); ++iter) {
            if (*iter) {
                (*iter)->setParent(nullptr);
            }
        }
        _children.erase(it, _children.end());
    }
}