#ifndef CATEGORY_H
#define CATEGORY_H

#include <string>
#include <vector>
#include <memory>
#include <Poco/DateTime.h>

/**
 * Category class
 * 
 * Represents a category entity with hierarchical structure for ecommerce functionality.
 * Provides validation logic, business methods, and hierarchy management.
 * 
 * Key features:
 * - Required field: name
 * - Hierarchical parent-child relationships
 * - SEO-friendly slug generation
 * - Position-based ordering within parent level
 * - Soft delete support
 * - Active/inactive status
 * - Circular reference prevention
 */
class Category : public std::enable_shared_from_this<Category> {
public:
    /**
     * Constructor with required fields
     * 
     * @param name Category name (required)
     * @param parentId Parent category ID (0 for root categories)
     */
    Category(const std::string& name, int parentId = 0);
    
    /**
     * Default constructor for database loading
     */
    Category();
    
    /**
     * Virtual destructor
     */
    virtual ~Category() = default;
    
    // Getters
    int getId() const;
    std::string getName() const;
    std::string getSlug() const;
    int getParentId() const;
    int getPosition() const;
    bool isActive() const;
    bool isDeleted() const;
    Poco::DateTime getCreatedAt() const;
    Poco::DateTime getUpdatedAt() const;
    
    // Setters with validation
    void setName(const std::string& name);
    void setSlug(const std::string& slug);
    void setParentId(int parentId);
    void setPosition(int position);
    void setActive(bool active);
    void setDeleted(bool deleted);
    void setId(int id);
    void setCreatedAt(const Poco::DateTime& createdAt);
    void setUpdatedAt(const Poco::DateTime& updatedAt);
    
    // Business logic methods
    bool isRootCategory() const;
    void generateSlugFromName();
    
    // Validation methods
    std::vector<std::string> validate() const;
    bool isValid() const;
    
    // Hierarchy methods (for future use with repository)
    std::shared_ptr<Category> getParent() const;
    std::vector<std::shared_ptr<Category>> getChildren() const;
    std::vector<std::shared_ptr<Category>> getAncestors() const;
    std::vector<std::shared_ptr<Category>> getDescendants() const;
    int getLevel() const;
    
    // Internal hierarchy management (used by repository)
    void setParent(std::shared_ptr<Category> parent);
    void addChild(std::shared_ptr<Category> child);
    void removeChild(int childId);
    
private:
    int _id;
    std::string _name;
    std::string _slug;
    int _parentId;
    int _position;
    bool _active;
    bool _deleted;
    Poco::DateTime _createdAt;
    Poco::DateTime _updatedAt;
    
    // Hierarchy relationships (managed by repository)
    std::shared_ptr<Category> _parent;
    std::vector<std::shared_ptr<Category>> _children;
};

#endif // CATEGORY_H