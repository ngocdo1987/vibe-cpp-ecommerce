# Design Document: Ecommerce System Phase 1

## Overview

The Ecommerce System Phase 1 provides comprehensive Product and Category management for the Poco Web Framework. It implements a complete product catalog with hierarchical categories, inventory tracking, SEO-friendly URLs, and separate admin and public interfaces. The system integrates with the existing authentication and authorization systems to provide secure access control.

The system is designed to be:
- **Scalable**: Efficient database design with proper indexing for large product catalogs
- **SEO-Friendly**: Slug-based URLs for products and categories
- **User-Friendly**: Intuitive admin interface and clean public browsing experience
- **Secure**: Proper access control and input validation
- **Maintainable**: Clean separation between admin and public functionality

## Architecture

### High-Level Architecture

```mermaid
graph TB
    subgraph "Public Interface"
        ProductList[Product Listing]
        ProductDetail[Product Detail]
        CategoryList[Category Menu]
        CategoryPage[Category Page]
    end
    
    subgraph "Admin Interface"
        AdminProduct[Product Management]
        AdminCategory[Category Management]
    end
    
    subgraph "Core Services"
        ProductService[ProductService]
        CategoryService[CategoryService]
        SlugService[SlugService]
    end
    
    subgraph "Data Layer"
        ProductRepo[ProductRepository]
        CategoryRepo[CategoryRepository]
        AuditLogger[AuditLogger]
    end
    
    subgraph "Database"
        ProductTable[(products)]
        CategoryTable[(categories)]
        ProductCategoryTable[(product_categories)]
        AuditTable[(ecommerce_audit_log)]
    end
    
    ProductList --> ProductService
    ProductDetail --> ProductService
    CategoryList --> CategoryService
    CategoryPage --> CategoryService
    
    AdminProduct --> ProductService
    AdminCategory --> CategoryService
    
    ProductService --> ProductRepo
    CategoryService --> CategoryRepo
    ProductService --> SlugService
    CategoryService --> SlugService
    
    ProductRepo --> ProductTable
    CategoryRepo --> CategoryTable
    ProductRepo --> ProductCategoryTable
    CategoryRepo --> ProductCategoryTable
    
    ProductService --> AuditLogger
    CategoryService --> AuditLogger
    AuditLogger --> AuditTable
```

### Request Flow

```mermaid
sequenceDiagram
    participant Client
    participant Router
    participant AuthzMW as AuthorizationMiddleware
    participant Controller
    participant Service
    participant Repository
    participant Database
    
    Client->>Router: GET /products/red-widget
    Router->>Controller: ProductController.show(slug)
    Controller->>Service: ProductService.findBySlug("red-widget")
    Service->>Repository: ProductRepository.findBySlug("red-widget")
    Repository->>Database: SELECT * FROM products WHERE slug = ?
    Database-->>Repository: Product data
    Repository-->>Service: Product entity
    Service-->>Controller: Product (if active)
    Controller-->>Client: Product detail page
    
    Note over Client,Database: Admin Request Flow
    Client->>Router: POST /admin/products
    Router->>AuthzMW: Check "products.create" permission
    AuthzMW->>Controller: ProductAdminController.create()
    Controller->>Service: ProductService.create(productData)
    Service->>Repository: ProductRepository.save(product)
    Repository->>Database: INSERT INTO products
    Service->>AuditLogger: Log product creation
    Controller-->>Client: Success response
```

## Components and Interfaces

### 1. Product Model

**Class**: `Product`

**Responsibilities**:
- Represent a product entity with all attributes
- Provide validation logic
- Handle slug generation

**Key Methods**:
```cpp
class Product {
public:
    Product(const std::string& name, const Poco::Decimal& price, const std::string& currency = "USD");
    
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
    
    // Business logic
    bool isInStock() const;
    std::string getStockStatus() const;  // "In Stock" or "Out of Stock"
    void generateSlugFromName();
    
    // Validation
    std::vector<std::string> validate() const;
    bool isValid() const;
    
    // Categories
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
```

### 2. Category Model

**Class**: `Category`

**Responsibilities**:
- Represent a category entity with hierarchical structure
- Provide validation logic
- Handle slug generation and hierarchy validation

**Key Methods**:
```cpp
class Category {
public:
    Category(const std::string& name, int parentId = 0);
    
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
    
    // Business logic
    bool isRootCategory() const;
    void generateSlugFromName();
    
    // Validation
    std::vector<std::string> validate() const;
    bool isValid() const;
    
    // Hierarchy
    std::shared_ptr<Category> getParent() const;
    std::vector<std::shared_ptr<Category>> getChildren() const;
    std::vector<std::shared_ptr<Category>> getAncestors() const;
    std::vector<std::shared_ptr<Category>> getDescendants() const;
    int getLevel() const;
    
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
    std::shared_ptr<Category> _parent;
    std::vector<std::shared_ptr<Category>> _children;
};
```

### 3. Product Repository

**Class**: `ProductRepository`

**Responsibilities**:
- Persist and retrieve products from database
- Handle product-category associations
- Support filtering and sorting

**Key Methods**:
```cpp
class ProductRepository {
public:
    ProductRepository(std::shared_ptr<DatabaseConnection> db);
    
    // CRUD operations
    std::shared_ptr<Product> create(const Product& product);
    std::shared_ptr<Product> findById(int id);
    std::shared_ptr<Product> findBySku(const std::string& sku);
    std::shared_ptr<Product> findBySlug(const std::string& slug);
    bool update(const Product& product);
    bool softDelete(int id);
    bool hardDelete(int id);
    
    // Listing and filtering
    std::vector<std::shared_ptr<Product>> findAll(bool includeDeleted = false);
    std::vector<std::shared_ptr<Product>> findActive();
    std::vector<std::shared_ptr<Product>> findByStatus(bool active);
    std::vector<std::shared_ptr<Product>> findByCategory(int categoryId, bool activeOnly = true);
    
    // Sorting
    std::vector<std::shared_ptr<Product>> findAllSortedByName(bool ascending = true);
    std::vector<std::shared_ptr<Product>> findAllSortedByCreatedDate(bool ascending = false);
    std::vector<std::shared_ptr<Product>> findAllSortedByPrice(bool ascending = true);
    
    // Category associations
    bool assignToCategory(int productId, int categoryId);
    bool removeFromCategory(int productId, int categoryId);
    std::vector<int> getCategoryIds(int productId);
    
    // Validation helpers
    bool isSkuUnique(const std::string& sku, int excludeId = 0);
    bool isSlugUnique(const std::string& slug, int excludeId = 0);
    
    // Pagination
    struct PageResult {
        std::vector<std::shared_ptr<Product>> products;
        int totalCount;
        int pageCount;
        int currentPage;
    };
    PageResult findPaginated(int page, int pageSize, bool activeOnly = true);
    
private:
    std::shared_ptr<DatabaseConnection> _db;
    void loadCategories(std::shared_ptr<Product> product);
};
```

### 4. Category Repository

**Class**: `CategoryRepository`

**Responsibilities**:
- Persist and retrieve categories from database
- Handle hierarchical relationships
- Support hierarchical ordering

**Key Methods**:
```cpp
class CategoryRepository {
public:
    CategoryRepository(std::shared_ptr<DatabaseConnection> db);
    
    // CRUD operations
    std::shared_ptr<Category> create(const Category& category);
    std::shared_ptr<Category> findById(int id);
    std::shared_ptr<Category> findBySlug(const std::string& slug);
    bool update(const Category& category);
    bool softDelete(int id);
    bool hardDelete(int id);
    
    // Listing and filtering
    std::vector<std::shared_ptr<Category>> findAll(bool includeDeleted = false);
    std::vector<std::shared_ptr<Category>> findActive();
    std::vector<std::shared_ptr<Category>> findRootCategories(bool activeOnly = true);
    std::vector<std::shared_ptr<Category>> findChildren(int parentId, bool activeOnly = true);
    
    // Hierarchical operations
    std::vector<std::shared_ptr<Category>> findHierarchical(bool activeOnly = true);
    std::vector<std::shared_ptr<Category>> findAncestors(int categoryId);
    std::vector<std::shared_ptr<Category>> findDescendants(int categoryId);
    bool hasCircularReference(int categoryId, int parentId);
    
    // Sorting
    std::vector<std::shared_ptr<Category>> findSortedByPosition(int parentId = 0);
    std::vector<std::shared_ptr<Category>> findSortedByName(int parentId = 0);
    
    // Validation helpers
    bool isSlugUnique(const std::string& slug, int excludeId = 0);
    bool exists(int categoryId);
    
private:
    std::shared_ptr<DatabaseConnection> _db;
    void loadHierarchy(std::shared_ptr<Category> category);
    void buildHierarchy(std::vector<std::shared_ptr<Category>>& categories);
};
```

### 5. Slug Service

**Class**: `SlugService`

**Responsibilities**:
- Generate SEO-friendly slugs from names
- Ensure slug uniqueness
- Handle slug validation

**Key Methods**:
```cpp
class SlugService {
public:
    // Generate slug from text
    static std::string generate(const std::string& text);
    
    // Generate unique slug for products
    std::string generateUniqueProductSlug(const std::string& name, int excludeId = 0);
    
    // Generate unique slug for categories
    std::string generateUniqueCategorySlug(const std::string& name, int excludeId = 0);
    
    // Validate slug format
    static bool isValid(const std::string& slug);
    
    // Clean and normalize text for slug
    static std::string clean(const std::string& text);
    
private:
    std::shared_ptr<ProductRepository> _productRepo;
    std::shared_ptr<CategoryRepository> _categoryRepo;
    
    static std::string removeSpecialChars(const std::string& text);
    static std::string toLowerCase(const std::string& text);
    static std::string replaceSpaces(const std::string& text, const std::string& replacement = "-");
};
```

### 6. Product Service

**Class**: `ProductService`

**Responsibilities**:
- Orchestrate product operations
- Handle business logic and validation
- Coordinate with audit logging

**Key Methods**:
```cpp
class ProductService {
public:
    ProductService(
        std::shared_ptr<ProductRepository> productRepo,
        std::shared_ptr<CategoryRepository> categoryRepo,
        std::shared_ptr<SlugService> slugService,
        std::shared_ptr<EcommerceAuditor> auditor
    );
    
    // CRUD operations
    std::shared_ptr<Product> create(const Product& product, int userId);
    std::shared_ptr<Product> update(int id, const Product& product, int userId);
    bool softDelete(int id, int userId);
    bool setActive(int id, bool active, int userId);
    
    // Retrieval
    std::shared_ptr<Product> findById(int id);
    std::shared_ptr<Product> findBySlug(const std::string& slug, bool activeOnly = true);
    std::shared_ptr<Product> findBySku(const std::string& sku);
    
    // Listing for admin
    std::vector<std::shared_ptr<Product>> findAll(bool includeDeleted = false);
    std::vector<std::shared_ptr<Product>> findByStatus(bool active);
    std::vector<std::shared_ptr<Product>> findSorted(const std::string& sortBy, bool ascending = true);
    
    // Listing for public
    std::vector<std::shared_ptr<Product>> findActiveProducts();
    std::vector<std::shared_ptr<Product>> findByCategory(int categoryId);
    ProductRepository::PageResult findPaginated(int page, int pageSize = 20);
    
    // Category management
    bool assignToCategory(int productId, int categoryId, int userId);
    bool removeFromCategory(int productId, int categoryId, int userId);
    std::vector<std::shared_ptr<Category>> getProductCategories(int productId);
    
    // Validation
    std::vector<std::string> validateProduct(const Product& product, int excludeId = 0);
    bool isSkuAvailable(const std::string& sku, int excludeId = 0);
    bool isSlugAvailable(const std::string& slug, int excludeId = 0);
    
private:
    std::shared_ptr<ProductRepository> _productRepo;
    std::shared_ptr<CategoryRepository> _categoryRepo;
    std::shared_ptr<SlugService> _slugService;
    std::shared_ptr<EcommerceAuditor> _auditor;
    
    void ensureUniqueSlug(Product& product);
    void validateBusinessRules(const Product& product);
};
```

### 7. Category Service

**Class**: `CategoryService`

**Responsibilities**:
- Orchestrate category operations
- Handle hierarchical business logic
- Coordinate with audit logging

**Key Methods**:
```cpp
class CategoryService {
public:
    CategoryService(
        std::shared_ptr<CategoryRepository> categoryRepo,
        std::shared_ptr<SlugService> slugService,
        std::shared_ptr<EcommerceAuditor> auditor
    );
    
    // CRUD operations
    std::shared_ptr<Category> create(const Category& category, int userId);
    std::shared_ptr<Category> update(int id, const Category& category, int userId);
    bool softDelete(int id, int userId);
    bool setActive(int id, bool active, int userId);
    
    // Retrieval
    std::shared_ptr<Category> findById(int id);
    std::shared_ptr<Category> findBySlug(const std::string& slug, bool activeOnly = true);
    
    // Listing for admin
    std::vector<std::shared_ptr<Category>> findAll(bool includeDeleted = false);
    std::vector<std::shared_ptr<Category>> findHierarchical(bool includeDeleted = false);
    
    // Listing for public
    std::vector<std::shared_ptr<Category>> findActiveHierarchical();
    std::vector<std::shared_ptr<Category>> findRootCategories();
    std::vector<std::shared_ptr<Category>> findChildren(int parentId);
    
    // Hierarchy operations
    bool moveCategory(int categoryId, int newParentId, int userId);
    std::vector<std::shared_ptr<Category>> getBreadcrumb(int categoryId);
    int getCategoryLevel(int categoryId);
    
    // Validation
    std::vector<std::string> validateCategory(const Category& category, int excludeId = 0);
    bool isSlugAvailable(const std::string& slug, int excludeId = 0);
    bool wouldCreateCircularReference(int categoryId, int parentId);
    
private:
    std::shared_ptr<CategoryRepository> _categoryRepo;
    std::shared_ptr<SlugService> _slugService;
    std::shared_ptr<EcommerceAuditor> _auditor;
    
    void ensureUniqueSlug(Category& category);
    void validateHierarchy(const Category& category);
};
```

### 8. Ecommerce Auditor

**Class**: `EcommerceAuditor`

**Responsibilities**:
- Log ecommerce operations for audit trail
- Support querying audit logs
- Handle different entity types

**Key Methods**:
```cpp
struct EcommerceAuditEntry {
    int id;
    std::string entityType;  // "product" or "category"
    int entityId;
    std::string action;      // "create", "update", "delete", "activate", "deactivate"
    int userId;
    std::string username;
    std::string changes;     // JSON of changed fields
    std::string ipAddress;
    std::string userAgent;
    Poco::DateTime timestamp;
};

class EcommerceAuditor {
public:
    EcommerceAuditor(std::shared_ptr<DatabaseConnection> db, bool enabled = true);
    
    // Logging operations
    void logProductCreate(const Product& product, int userId, const std::string& ipAddress);
    void logProductUpdate(int productId, const std::string& changes, int userId, const std::string& ipAddress);
    void logProductDelete(int productId, int userId, const std::string& ipAddress);
    void logProductStatusChange(int productId, bool active, int userId, const std::string& ipAddress);
    
    void logCategoryCreate(const Category& category, int userId, const std::string& ipAddress);
    void logCategoryUpdate(int categoryId, const std::string& changes, int userId, const std::string& ipAddress);
    void logCategoryDelete(int categoryId, int userId, const std::string& ipAddress);
    void logCategoryStatusChange(int categoryId, bool active, int userId, const std::string& ipAddress);
    
    void logProductCategoryAssignment(int productId, int categoryId, bool assigned, int userId, const std::string& ipAddress);
    
    // Querying
    std::vector<EcommerceAuditEntry> findByEntity(const std::string& entityType, int entityId);
    std::vector<EcommerceAuditEntry> findByUser(int userId, const Poco::DateTime& from, const Poco::DateTime& to);
    std::vector<EcommerceAuditEntry> findByAction(const std::string& action, const Poco::DateTime& from, const Poco::DateTime& to);
    std::vector<EcommerceAuditEntry> findRecent(int limit = 100);
    
    // Configuration
    void setEnabled(bool enabled);
    
    // Cleanup
    void deleteOlderThan(const Poco::DateTime& cutoff);
    
private:
    std::shared_ptr<DatabaseConnection> _db;
    bool _enabled;
    
    void log(const std::string& entityType, int entityId, const std::string& action,
            int userId, const std::string& changes, const std::string& ipAddress);
    std::string serializeChanges(const std::map<std::string, std::string>& changes);
};
```

### 9. Controllers

**Admin Controllers**:

```cpp
class ProductAdminController : public BaseController {
public:
    // GET /admin/products
    void index();
    
    // GET /admin/products/create
    void create();
    
    // POST /admin/products
    void store();
    
    // GET /admin/products/{id}
    void show();
    
    // GET /admin/products/{id}/edit
    void edit();
    
    // PUT /admin/products/{id}
    void update();
    
    // DELETE /admin/products/{id}
    void destroy();
    
    // POST /admin/products/{id}/activate
    void activate();
    
    // POST /admin/products/{id}/deactivate
    void deactivate();
    
    // POST /admin/products/{id}/categories
    void assignCategory();
    
    // DELETE /admin/products/{id}/categories/{categoryId}
    void removeCategory();
    
private:
    std::shared_ptr<ProductService> getProductService();
    std::shared_ptr<CategoryService> getCategoryService();
};

class CategoryAdminController : public BaseController {
public:
    // GET /admin/categories
    void index();
    
    // GET /admin/categories/create
    void create();
    
    // POST /admin/categories
    void store();
    
    // GET /admin/categories/{id}/edit
    void edit();
    
    // PUT /admin/categories/{id}
    void update();
    
    // DELETE /admin/categories/{id}
    void destroy();
    
    // POST /admin/categories/{id}/activate
    void activate();
    
    // POST /admin/categories/{id}/deactivate
    void deactivate();
    
private:
    std::shared_ptr<CategoryService> getCategoryService();
};
```

**Public Controllers**:

```cpp
class ProductController : public BaseController {
public:
    // GET /products
    void index();
    
    // GET /products/{slug}
    void show();
    
private:
    std::shared_ptr<ProductService> getProductService();
};

class CategoryController : public BaseController {
public:
    // GET /categories
    void index();
    
    // GET /categories/{slug}
    void show();
    
private:
    std::shared_ptr<CategoryService> getCategoryService();
    std::shared_ptr<ProductService> getProductService();
};
```

## Data Models

### Database Schema

**products table**:
```sql
CREATE TABLE products (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    sku VARCHAR(255) UNIQUE NOT NULL,
    name VARCHAR(255) NOT NULL,
    description TEXT,
    price DECIMAL(10,2) NOT NULL,
    currency VARCHAR(3) DEFAULT 'USD',
    stock_quantity INTEGER DEFAULT 0,
    slug VARCHAR(255) UNIQUE NOT NULL,
    is_active BOOLEAN DEFAULT 1,
    is_deleted BOOLEAN DEFAULT 0,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_sku (sku),
    INDEX idx_slug (slug),
    INDEX idx_active (is_active),
    INDEX idx_deleted (is_deleted),
    INDEX idx_created_at (created_at)
);
```

**categories table**:
```sql
CREATE TABLE categories (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(255) NOT NULL,
    slug VARCHAR(255) UNIQUE NOT NULL,
    parent_id INTEGER DEFAULT NULL,
    position INTEGER DEFAULT 0,
    is_active BOOLEAN DEFAULT 1,
    is_deleted BOOLEAN DEFAULT 0,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (parent_id) REFERENCES categories(id) ON DELETE SET NULL,
    INDEX idx_slug (slug),
    INDEX idx_parent_id (parent_id),
    INDEX idx_active (is_active),
    INDEX idx_deleted (is_deleted),
    INDEX idx_position (position)
);
```

**product_categories table**:
```sql
CREATE TABLE product_categories (
    product_id INTEGER NOT NULL,
    category_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (product_id, category_id),
    FOREIGN KEY (product_id) REFERENCES products(id) ON DELETE CASCADE,
    FOREIGN KEY (category_id) REFERENCES categories(id) ON DELETE CASCADE,
    INDEX idx_product_id (product_id),
    INDEX idx_category_id (category_id)
);
```

**ecommerce_audit_log table**:
```sql
CREATE TABLE ecommerce_audit_log (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    entity_type VARCHAR(50) NOT NULL,
    entity_id INTEGER NOT NULL,
    action VARCHAR(50) NOT NULL,
    user_id INTEGER,
    username VARCHAR(255),
    changes TEXT,
    ip_address VARCHAR(45),
    user_agent TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL,
    INDEX idx_entity (entity_type, entity_id),
    INDEX idx_user_id (user_id),
    INDEX idx_action (action),
    INDEX idx_created_at (created_at)
);
```

## Correctness Properties

*A property is a characteristic or behavior that should hold true across all valid executions of a system—essentially, a formal statement about what the system should do. Properties serve as the bridge between human-readable specifications and machine-verifiable correctness guarantees.*
### Property 1: Product unique ID generation
*For any* product creation, the system should generate a unique ID that is different from all existing product IDs.
**Validates: Requirements 1.1**

### Property 2: Product update timestamp
*For any* product update, the system should modify the existing record and update the modification timestamp to reflect the change time.
**Validates: Requirements 1.2**

### Property 3: Product soft delete preservation
*For any* product deletion, the system should set the deleted flag to true while preserving the record in the database.
**Validates: Requirements 1.3**

### Property 4: Product status flag update
*For any* product status change (enable/disable), the system should update the is_active flag accordingly.
**Validates: Requirements 1.4**

### Property 5: Soft deleted product exclusion
*For any* soft-deleted product, the system should exclude it from all public listings and searches.
**Validates: Requirements 1.5**

### Property 6: SKU uniqueness enforcement
*For any* product SKU assignment, the system should ensure the SKU is unique across all products and reject duplicates.
**Validates: Requirements 2.1, 3.1**

### Property 7: Product name requirement
*For any* product creation or update, the system should require a name field and store it.
**Validates: Requirements 2.2**

### Property 8: Product description storage
*For any* product description setting, the system should store the description text.
**Validates: Requirements 2.3**

### Property 9: Product price and currency storage
*For any* product price setting, the system should store both the price value and the specified currency.
**Validates: Requirements 2.4**

### Property 10: Product stock quantity storage
*For any* product stock quantity setting, the system should store the quantity for inventory tracking.
**Validates: Requirements 2.5**

### Property 11: Product slug SEO format
*For any* product slug setting, the system should ensure the slug is in SEO-friendly format (lowercase, hyphenated, URL-safe).
**Validates: Requirements 2.6**

### Property 12: Product validation error details
*For any* product validation failure, the system should return detailed error messages indicating the specific validation failures.
**Validates: Requirements 3.5**

### Property 13: Admin product listing completeness
*For any* admin product list request, the system should display all products including soft-deleted ones with appropriate indicators.
**Validates: Requirements 4.1**

### Property 14: Product status filtering
*For any* admin product filter by status, the system should return only products matching the selected status (active or inactive).
**Validates: Requirements 4.2, 4.3**

### Property 15: Product date sorting
*For any* admin product sort by creation date, the system should order products chronologically (newest or oldest first).
**Validates: Requirements 4.4**

### Property 16: Product name sorting
*For any* admin product sort by name, the system should order products alphabetically.
**Validates: Requirements 4.5**

### Property 17: Product-category association creation
*For any* product assignment to a category, the system should create the product-category association.
**Validates: Requirements 5.1**

### Property 18: Multiple category assignment support
*For any* product, the system should support assignment to multiple categories simultaneously.
**Validates: Requirements 5.2**

### Property 19: Specific category association removal
*For any* product removal from a category, the system should delete only that specific product-category association without affecting other associations.
**Validates: Requirements 5.3**

### Property 20: Category existence validation
*For any* product assignment to a category, the system should verify the category exists and is not soft-deleted.
**Validates: Requirements 5.4**

### Property 21: Soft deleted category association handling
*For any* soft-deleted category, the system should maintain existing product associations but exclude them from public display.
**Validates: Requirements 5.5**

### Property 22: Category unique ID generation
*For any* category creation, the system should generate a unique ID that is different from all existing category IDs.
**Validates: Requirements 6.1**

### Property 23: Category update timestamp
*For any* category update, the system should modify the existing record and update the modification timestamp.
**Validates: Requirements 6.2**

### Property 24: Category soft delete preservation
*For any* category deletion, the system should perform soft delete by setting the deleted flag while preserving the record.
**Validates: Requirements 6.3**

### Property 25: Category status flag update
*For any* category status change (enable/disable), the system should update the is_active flag accordingly.
**Validates: Requirements 6.4**

### Property 26: Soft deleted category hierarchy exclusion
*For any* soft-deleted category, the system should exclude it and its subcategories from public listings.
**Validates: Requirements 6.5**

### Property 27: Category parent relationship creation
*For any* category created with a parent, the system should set the parent_id to create the hierarchy relationship.
**Validates: Requirements 7.1**

### Property 28: Root category parent null
*For any* root category creation, the system should set parent_id to null to indicate a top-level category.
**Validates: Requirements 7.2**

### Property 29: Category parent validation
*For any* category parent assignment, the system should verify the parent exists and is not the category itself.
**Validates: Requirements 7.3**

### Property 30: Circular reference prevention
*For any* category hierarchy modification, the system should detect and reject operations that would create circular references.
**Validates: Requirements 7.4, 9.2, 9.3**

### Property 31: Parent deletion hierarchy maintenance
*For any* parent category soft deletion, the system should maintain the hierarchy structure but exclude the parent and children from public display.
**Validates: Requirements 7.5**

### Property 32: Category name requirement
*For any* category creation or update, the system should require a name field and store it.
**Validates: Requirements 8.1**

### Property 33: Category slug uniqueness and format
*For any* category slug setting, the system should ensure the slug is unique and URL-friendly.
**Validates: Requirements 8.2, 9.1**

### Property 34: Category position storage
*For any* category position setting, the system should store the position value for sorting within the same parent level.
**Validates: Requirements 8.3**

### Property 35: Category slug auto-generation
*For any* category created without a slug, the system should auto-generate a slug from the category name.
**Validates: Requirements 8.4**

### Property 36: Category default position assignment
*For any* category created without a position, the system should assign a default position value.
**Validates: Requirements 8.5**

### Property 37: Category validation error details
*For any* category validation failure, the system should return detailed error messages indicating the specific validation failures.
**Validates: Requirements 9.5**

### Property 38: Admin category listing completeness
*For any* admin category list request, the system should display all categories including soft-deleted ones with appropriate indicators.
**Validates: Requirements 10.1**

### Property 39: Category hierarchical display order
*For any* category display, the system should show categories in hierarchical order with proper indentation or nesting.
**Validates: Requirements 10.2**

### Property 40: Category position sorting
*For any* category sort by position, the system should order categories by their position value within each parent level.
**Validates: Requirements 10.3**

### Property 41: Category hierarchy indication
*For any* category display, the system should indicate the hierarchy level and parent-child relationships.
**Validates: Requirements 10.5**

### Property 42: Public product listing filtering
*For any* customer product listing request, the system should display only active products that are not soft-deleted.
**Validates: Requirements 11.1, 11.5**

### Property 43: Product display information completeness
*For any* product display, the system should show the product name, price, and stock availability status.
**Validates: Requirements 11.2**

### Property 44: In stock status display
*For any* product with stock quantity greater than zero, the system should display "In Stock" status.
**Validates: Requirements 11.3**

### Property 45: Out of stock status display
*For any* product with zero stock quantity, the system should display "Out of Stock" status.
**Validates: Requirements 11.4**

### Property 46: Product detail page information
*For any* customer product detail page access, the system should display the product name, description, and price.
**Validates: Requirements 12.1**

### Property 47: Product detail stock status
*For any* product detail page display, the system should show the current stock status.
**Validates: Requirements 12.2**

### Property 48: Product detail categories display
*For any* product detail page display, the system should show all categories the product belongs to.
**Validates: Requirements 12.3**

### Property 49: Invalid product access returns 404
*For any* customer access to inactive, non-existent, or invalid product, the system should return a 404 Not Found response.
**Validates: Requirements 12.4, 12.5, 13.2, 13.3**

### Property 50: Product slug URL access
*For any* valid product slug URL access, the system should display the corresponding product detail page.
**Validates: Requirements 13.1**

### Property 51: Product slug routing update
*For any* product slug change, the system should update the URL routing accordingly.
**Validates: Requirements 13.5**

### Property 52: Category menu active display
*For any* customer category menu view, the system should display only active categories in hierarchical order.
**Validates: Requirements 14.1**

### Property 53: Category page product display
*For any* customer category page access, the system should display all active products assigned to that category.
**Validates: Requirements 14.2**

### Property 54: Category page product filtering
*For any* category page product display, the system should exclude inactive and soft-deleted products.
**Validates: Requirements 14.3**

### Property 55: Category pagination support
*For any* category with many products, the system should support basic pagination to manage page load.
**Validates: Requirements 14.4**

### Property 56: Category slug URL access
*For any* valid category slug URL access, the system should display the corresponding category page.
**Validates: Requirements 14.5, 15.1**

### Property 57: Invalid category access returns 404
*For any* customer access to inactive, non-existent, soft-deleted, or invalid category, the system should return a 404 Not Found response.
**Validates: Requirements 15.2, 15.3, 15.5**

### Property 58: Non-admin product management access denial
*For any* non-admin user attempt to access product management, the system should deny access and return a 403 Forbidden response.
**Validates: Requirements 16.1**

### Property 59: Non-admin category management access denial
*For any* non-admin user attempt to access category management, the system should deny access and return a 403 Forbidden response.
**Validates: Requirements 16.2**

### Property 60: Admin management access allowance
*For any* admin user access to product or category management, the system should allow full CRUD operations.
**Validates: Requirements 16.3**

### Property 61: Public access without authentication
*For any* user access to public product or category pages, the system should allow read access without requiring authentication.
**Validates: Requirements 16.4**

### Property 62: Unauthorized access logging
*For any* denied access attempt, the system should log the unauthorized access attempt for security monitoring.
**Validates: Requirements 16.5**

### Property 63: Not found error response
*For any* resource not found scenario, the system should return a 404 Not Found status with an appropriate error page.
**Validates: Requirements 17.1**

### Property 64: Forbidden access error response
*For any* forbidden access scenario, the system should return a 403 Forbidden status with an appropriate error page.
**Validates: Requirements 17.2**

### Property 65: Validation error response
*For any* validation failure, the system should return a 400 Bad Request status with detailed validation errors.
**Validates: Requirements 17.3**

### Property 66: Server error response
*For any* server error occurrence, the system should return a 500 Internal Server Error status with a generic error page.
**Validates: Requirements 17.4**

### Property 67: Error logging with safe messages
*For any* error occurrence, the system should log detailed error information for debugging while showing safe messages to users.
**Validates: Requirements 17.5**

### Property 68: Product operation audit logging
*For any* product creation, update, or deletion, the system should log the action with user ID, timestamp, and changed data.
**Validates: Requirements 18.1**

### Property 69: Category operation audit logging
*For any* category creation, update, or deletion, the system should log the action with user ID, timestamp, and changed data.
**Validates: Requirements 18.2**

### Property 70: Association change audit logging
*For any* product-category association modification, the system should log the association changes.
**Validates: Requirements 18.3**

### Property 71: Audit log security information
*For any* audit log entry, the system should include the IP address and user agent for security tracking.
**Validates: Requirements 18.4**

### Property 72: Audit log filtering support
*For any* audit log query, the system should provide filtering by entity type, action, user, and date range.
**Validates: Requirements 18.5**

## Error Handling

### Ecommerce Exceptions

```cpp
class EcommerceException : public FrameworkException {
public:
    EcommerceException(const std::string& message, int statusCode = 400);
};

class ProductNotFoundException : public EcommerceException {
public:
    ProductNotFoundException(const std::string& identifier) 
        : EcommerceException("Product not found: " + identifier, 404) {}
};

class CategoryNotFoundException : public EcommerceException {
public:
    CategoryNotFoundException(const std::string& identifier) 
        : EcommerceException("Category not found: " + identifier, 404) {}
};

class DuplicateSkuException : public EcommerceException {
public:
    DuplicateSkuException(const std::string& sku) 
        : EcommerceException("SKU already exists: " + sku, 400) {}
};

class DuplicateSlugException : public EcommerceException {
public:
    DuplicateSlugException(const std::string& slug) 
        : EcommerceException("Slug already exists: " + slug, 400) {}
};

class CircularReferenceException : public EcommerceException {
public:
    CircularReferenceException() 
        : EcommerceException("Circular reference detected in category hierarchy", 400) {}
};

class ValidationException : public EcommerceException {
public:
    ValidationException(const std::vector<std::string>& errors) 
        : EcommerceException("Validation failed", 400) {
        _errors = errors;
    }
    std::vector<std::string> getErrors() const { return _errors; }
private:
    std::vector<std::string> _errors;
};
```

### Error Response Format

For validation errors:
```json
{
    "success": false,
    "error": {
        "code": "validation_failed",
        "message": "Validation failed",
        "details": [
            "Product name is required",
            "Price must be greater than 0",
            "SKU already exists"
        ]
    }
}
```

For not found errors:
```json
{
    "success": false,
    "error": {
        "code": "not_found",
        "message": "Product not found"
    }
}
```

## Testing Strategy

The ecommerce system will employ a dual testing approach combining unit tests and property-based tests.

### Unit Testing

Unit tests will be written using **Google Test (gtest)**. Unit tests will focus on:

- Specific product and category scenarios
- Edge cases (empty fields, invalid data, boundary values)
- Validation logic with specific inputs
- Slug generation and uniqueness
- Hierarchy operations with specific category structures
- Admin vs public access scenarios

Example unit test:
```cpp
TEST(ProductServiceTest, CreateProductWithValidData) {
    auto productService = createProductService();
    
    Product product("Test Product", Poco::Decimal("29.99"));
    product.setSku("TEST-001");
    product.setStockQuantity(10);
    
    auto created = productService->create(product, adminUserId);
    
    EXPECT_NE(created, nullptr);
    EXPECT_EQ(created->getName(), "Test Product");
    EXPECT_EQ(created->getSku(), "TEST-001");
    EXPECT_TRUE(created->isActive());
    EXPECT_FALSE(created->isDeleted());
}

TEST(CategoryServiceTest, PreventCircularReference) {
    auto categoryService = createCategoryService();
    
    auto parent = categoryService->create(Category("Parent"), adminUserId);
    auto child = categoryService->create(Category("Child", parent->getId()), adminUserId);
    
    // Try to make parent a child of child (circular reference)
    Category updatedParent = *parent;
    updatedParent.setParentId(child->getId());
    
    EXPECT_THROW(
        categoryService->update(parent->getId(), updatedParent, adminUserId),
        CircularReferenceException
    );
}
```

### Property-Based Testing

Property-based tests will be written using **RapidCheck**. Each property-based test will:

- Run a minimum of **100 iterations**
- Be tagged with the property number and text
- Test universal properties across random inputs

Example property-based test:
```cpp
// Feature: ecommerce-phase1, Property 6: SKU uniqueness enforcement
TEST(ProductPropertyTest, SkuUniquenessEnforcement) {
    rc::check("duplicate SKUs are rejected", [](
        std::string sku1,
        std::string sku2
    ) {
        RC_PRE(!sku1.empty() && !sku2.empty());
        RC_PRE(sku1 == sku2);  // Same SKU
        
        auto productService = createProductService();
        
        Product product1("Product 1", Poco::Decimal("10.00"));
        product1.setSku(sku1);
        
        Product product2("Product 2", Poco::Decimal("20.00"));
        product2.setSku(sku2);
        
        // First product should succeed
        auto created1 = productService->create(product1, adminUserId);
        RC_ASSERT(created1 != nullptr);
        
        // Second product with same SKU should fail
        RC_ASSERT_THROWS_AS(
            productService->create(product2, adminUserId),
            DuplicateSkuException
        );
    });
}

// Feature: ecommerce-phase1, Property 30: Circular reference prevention
TEST(CategoryPropertyTest, CircularReferencePrevention) {
    rc::check("circular references are prevented", [](
        std::string name1,
        std::string name2,
        std::string name3
    ) {
        RC_PRE(!name1.empty() && !name2.empty() && !name3.empty());
        RC_PRE(name1 != name2 && name2 != name3 && name1 != name3);
        
        auto categoryService = createCategoryService();
        
        // Create chain: A -> B -> C
        auto catA = categoryService->create(Category(name1), adminUserId);
        auto catB = categoryService->create(Category(name2, catA->getId()), adminUserId);
        auto catC = categoryService->create(Category(name3, catB->getId()), adminUserId);
        
        // Try to make A a child of C (would create circular reference)
        Category updatedA = *catA;
        updatedA.setParentId(catC->getId());
        
        RC_ASSERT_THROWS_AS(
            categoryService->update(catA->getId(), updatedA, adminUserId),
            CircularReferenceException
        );
    });
}
```

### Integration Testing

Integration tests will verify:
- Complete product lifecycle from creation to public display
- Category hierarchy operations with database persistence
- Admin vs public access control
- Slug-based URL routing
- Audit logging to database
- Product-category associations
- Pagination functionality

### Performance Testing

Performance tests will measure:
- Product listing performance with large catalogs
- Category hierarchy loading performance
- Search and filtering performance
- Database query optimization
- Slug generation performance

## Implementation Notes

### SEO Considerations

1. **Slug Generation**: Use lowercase, hyphenated slugs for better SEO
2. **URL Structure**: Use `/products/{slug}` and `/categories/{slug}` patterns
3. **Meta Tags**: Support for product/category meta descriptions
4. **Canonical URLs**: Ensure single canonical URL per product/category
5. **Sitemap**: Generate XML sitemaps for products and categories

### Performance Considerations

1. **Database Indexes**: Index SKU, slug, active status, and foreign keys
2. **Category Hierarchy**: Use efficient tree traversal algorithms
3. **Pagination**: Implement cursor-based pagination for large datasets
4. **Caching**: Cache category hierarchies and popular products
5. **Lazy Loading**: Load product categories and images on demand

### Security Considerations

1. **Input Validation**: Validate all product and category data
2. **SQL Injection**: Use parameterized queries throughout
3. **Access Control**: Strict separation between admin and public interfaces
4. **Audit Logging**: Log all administrative actions
5. **File Uploads**: Validate file types and sizes (for future image uploads)

### Integration with Framework

The ecommerce system integrates with the Poco Web Framework through:

1. **Service Container**: Register ecommerce services as singletons
2. **Authorization**: Use authorization middleware for admin routes
3. **Routing**: Register product and category routes with slug patterns
4. **Controllers**: Extend BaseController for consistent behavior
5. **Database**: Use framework's DatabaseConnection for consistency
6. **Audit**: Integrate with framework's audit logging system

### Example Usage

```cpp
// Bootstrap ecommerce in main application
void Application::bootstrap() {
    auto& container = getServiceContainer();
    
    // Register ecommerce services
    container.registerService<SlugService>("slugService", []() {
        return std::make_shared<SlugService>();
    });
    
    container.registerService<ProductRepository>("productRepository", [&]() {
        return std::make_shared<ProductRepository>(
            container.resolve<DatabaseConnection>("database")
        );
    });
    
    container.registerService<CategoryRepository>("categoryRepository", [&]() {
        return std::make_shared<CategoryRepository>(
            container.resolve<DatabaseConnection>("database")
        );
    });
    
    container.registerService<EcommerceAuditor>("ecommerceAuditor", [&]() {
        return std::make_shared<EcommerceAuditor>(
            container.resolve<DatabaseConnection>("database"),
            true  // enabled
        );
    });
    
    container.registerService<ProductService>("productService", [&]() {
        return std::make_shared<ProductService>(
            container.resolve<ProductRepository>("productRepository"),
            container.resolve<CategoryRepository>("categoryRepository"),
            container.resolve<SlugService>("slugService"),
            container.resolve<EcommerceAuditor>("ecommerceAuditor")
        );
    });
    
    container.registerService<CategoryService>("categoryService", [&]() {
        return std::make_shared<CategoryService>(
            container.resolve<CategoryRepository>("categoryRepository"),
            container.resolve<SlugService>("slugService"),
            container.resolve<EcommerceAuditor>("ecommerceAuditor")
        );
    });
    
    // Register routes
    registerEcommerceRoutes();
}

void Application::registerEcommerceRoutes() {
    auto authzMW = container.resolve<AuthorizationMiddleware>("authorizationMiddleware");
    
    // Admin routes (require admin permission)
    RoutePermissions adminPerms;
    adminPerms.requiredPermissions = {"admin.access"};
    
    router->addRoute("GET", "/admin/products", "ProductAdminController", "index")
          ->setMiddleware(authzMW)->setPermissions(adminPerms);
    router->addRoute("POST", "/admin/products", "ProductAdminController", "store")
          ->setMiddleware(authzMW)->setPermissions(adminPerms);
    router->addRoute("GET", "/admin/products/:id/edit", "ProductAdminController", "edit")
          ->setMiddleware(authzMW)->setPermissions(adminPerms);
    router->addRoute("PUT", "/admin/products/:id", "ProductAdminController", "update")
          ->setMiddleware(authzMW)->setPermissions(adminPerms);
    router->addRoute("DELETE", "/admin/products/:id", "ProductAdminController", "destroy")
          ->setMiddleware(authzMW)->setPermissions(adminPerms);
    
    router->addRoute("GET", "/admin/categories", "CategoryAdminController", "index")
          ->setMiddleware(authzMW)->setPermissions(adminPerms);
    router->addRoute("POST", "/admin/categories", "CategoryAdminController", "store")
          ->setMiddleware(authzMW)->setPermissions(adminPerms);
    
    // Public routes (no authentication required)
    router->addRoute("GET", "/products", "ProductController", "index");
    router->addRoute("GET", "/products/:slug", "ProductController", "show");
    router->addRoute("GET", "/categories", "CategoryController", "index");
    router->addRoute("GET", "/categories/:slug", "CategoryController", "show");
}
```

## Future Enhancements (Phase 2+)

Potential future additions:

1. **Product Images**: Image upload and management
2. **Product Variants**: Size, color, and other variations
3. **Inventory Management**: Stock tracking, low stock alerts
4. **Product Reviews**: Customer reviews and ratings
5. **Search**: Full-text search with filters
6. **Shopping Cart**: Cart management and persistence
7. **Orders**: Order processing and management
8. **Payments**: Payment gateway integration
9. **Shipping**: Shipping calculation and tracking
10. **Promotions**: Discounts, coupons, and sales