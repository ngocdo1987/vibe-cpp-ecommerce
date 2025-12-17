# Implementation Plan

- [x] 1. Set up ecommerce database schema









  - Create products table with id, sku, name, description, price, currency, stock_quantity, slug, is_active, is_deleted, timestamps
  - Create categories table with id, name, slug, parent_id, position, is_active, is_deleted, timestamps
  - Create product_categories junction table for many-to-many relationships
  - Create ecommerce_audit_log table for audit trail
  - Add appropriate indexes for performance (sku, slug, active status, parent_id)
  - Add foreign key constraints with proper cascade rules
  - _Requirements: 1.1, 2.1, 6.1, 8.2, 18.1_

- [ ] 2. Implement slug service
  - _Requirements: 2.6, 8.2, 8.4, 13.1, 14.5_

- [x] 2.1 Create SlugService class





  - Implement generate method that creates SEO-friendly slugs from text
  - Add clean method that removes special characters and normalizes text
  - Implement isValid method for slug format validation
  - Add toLowerCase and replaceSpaces helper methods
  - _Requirements: 2.6, 8.2_

- [x] 2.2 Add unique slug generation methods





  - Implement generateUniqueProductSlug method with collision handling
  - Implement generateUniqueCategorySlug method with collision handling
  - Add suffix numbering for duplicate slugs (e.g., "product-name-2")
  - _Requirements: 8.4_

- [ ] 2.3 Write property test for slug SEO format
  - **Property 11: Product slug SEO format**
  - **Validates: Requirements 2.6**

- [ ] 2.4 Write property test for category slug auto-generation
  - **Property 35: Category slug auto-generation**
  - **Validates: Requirements 8.4**

- [x] 2.5 Write unit tests for slug generation





  - Test special character removal
  - Test space replacement with hyphens
  - Test lowercase conversion
  - Test uniqueness collision handling
  - _Requirements: 2.6, 8.2, 8.4_

- [ ] 3. Implement product model
  - _Requirements: 1.1, 2.1, 2.2, 2.3, 2.4, 2.5, 2.6, 3.2, 3.3, 11.3, 11.4_

- [x] 3.1 Create Product class





  - Implement constructor with required fields (name, price)
  - Add all getter methods for product attributes
  - Add setter methods with validation
  - Implement isInStock and getStockStatus business logic methods
  - Add generateSlugFromName method
  - _Requirements: 1.1, 2.1, 2.2, 2.3, 2.4, 2.5, 2.6, 11.3, 11.4_

- [x] 3.2 Add product validation





  - Implement validate method that returns list of validation errors
  - Add isValid method for quick validation check
  - Validate required fields (name, price)
  - Validate price > 0 and stock quantity >= 0
  - _Requirements: 2.2, 2.4, 3.2, 3.3_

- [x] 3.3 Add category management to Product





  - Implement addCategory and removeCategory methods
  - Add getCategories method
  - Store categories as vector of shared_ptr
  - _Requirements: 5.1, 5.2, 5.3_

- [ ] 3.4 Write property test for product name requirement
  - **Property 7: Product name requirement**
  - **Validates: Requirements 2.2**

- [ ] 3.5 Write property test for price and currency storage
  - **Property 9: Product price and currency storage**
  - **Validates: Requirements 2.4**

- [ ] 3.6 Write property test for stock quantity storage
  - **Property 10: Product stock quantity storage**
  - **Validates: Requirements 2.5**

- [ ] 3.7 Write property test for in stock status
  - **Property 44: In stock status display**
  - **Validates: Requirements 11.3**

- [ ] 3.8 Write property test for out of stock status
  - **Property 45: Out of stock status display**
  - **Validates: Requirements 11.4**

- [x] 3.9 Write unit tests for product validation edge cases





  - Test zero and negative price rejection
  - Test negative stock quantity rejection
  - Test missing required fields
  - _Requirements: 3.2, 3.3, 3.4_

- [ ] 4. Implement category model
  - _Requirements: 6.1, 7.1, 7.2, 7.3, 8.1, 8.2, 8.3, 8.5_

- [ ] 4.1 Create Category class




  - Implement constructor with required fields (name, optional parent_id)
  - Add all getter methods for category attributes
  - Add setter methods with validation
  - Implement isRootCategory method
  - Add generateSlugFromName method
  - _Requirements: 6.1, 7.1, 7.2, 8.1, 8.2_

- [ ] 4.2 Add category hierarchy methods
  - Implement getParent, getChildren, getAncestors, getDescendants methods
  - Add getLevel method to determine hierarchy depth
  - Store parent and children as shared_ptr relationships
  - _Requirements: 7.1, 7.2, 7.3_

- [ ] 4.3 Add category validation
  - Implement validate method that returns list of validation errors
  - Add isValid method for quick validation check
  - Validate required name field
  - Validate parent_id references (prevent self-reference)
  - _Requirements: 8.1, 7.3_

- [ ] 4.4 Write property test for category name requirement
  - **Property 32: Category name requirement**
  - **Validates: Requirements 8.1**

- [ ] 4.5 Write property test for parent relationship creation
  - **Property 27: Category parent relationship creation**
  - **Validates: Requirements 7.1**

- [ ] 4.6 Write property test for root category parent null
  - **Property 28: Root category parent null**
  - **Validates: Requirements 7.2**

- [ ] 4.7 Write property test for category parent validation
  - **Property 29: Category parent validation**
  - **Validates: Requirements 7.3**

- [ ] 4.8 Write property test for default position assignment
  - **Property 36: Category default position assignment**
  - **Validates: Requirements 8.5**

- [ ] 4.9 Write unit test for category validation edge cases
  - Test missing name field rejection
  - Test self-parent prevention
  - _Requirements: 8.1, 7.3, 9.4_

- [ ] 5. Implement product repository
  - _Requirements: 1.1, 1.2, 1.3, 1.4, 2.1, 4.1, 4.2, 4.4, 4.5, 5.1, 5.2, 5.3_

- [ ] 5.1 Create ProductRepository class - CRUD operations
  - Implement create method with database insertion
  - Implement findById, findBySku, findBySlug methods
  - Implement update method with timestamp update
  - Implement softDelete and hardDelete methods
  - _Requirements: 1.1, 1.2, 1.3, 2.1_

- [ ] 5.2 Add product listing and filtering methods
  - Implement findAll method with optional deleted inclusion
  - Implement findActive method for public listings
  - Implement findByStatus method for admin filtering
  - Implement findByCategory method for category pages
  - _Requirements: 4.1, 4.2, 11.1_

- [ ] 5.3 Add product sorting methods
  - Implement findAllSortedByName method
  - Implement findAllSortedByCreatedDate method
  - Implement findAllSortedByPrice method
  - Support ascending and descending order
  - _Requirements: 4.4, 4.5_

- [ ] 5.4 Add category association methods
  - Implement assignToCategory method
  - Implement removeFromCategory method
  - Implement getCategoryIds method
  - Handle product_categories junction table
  - _Requirements: 5.1, 5.2, 5.3_

- [ ] 5.5 Add validation helper methods
  - Implement isSkuUnique method with optional exclude ID
  - Implement isSlugUnique method with optional exclude ID
  - _Requirements: 2.1, 3.1_

- [ ] 5.6 Add pagination support
  - Create PageResult structure
  - Implement findPaginated method
  - Support page size and current page parameters
  - Return total count and page count
  - _Requirements: 14.4_

- [ ] 5.7 Add category loading helper
  - Implement loadCategories private method
  - Load associated categories for products
  - _Requirements: 5.1, 12.3_

- [ ] 5.8 Write property test for product unique ID generation
  - **Property 1: Product unique ID generation**
  - **Validates: Requirements 1.1**

- [ ] 5.9 Write property test for product update timestamp
  - **Property 2: Product update timestamp**
  - **Validates: Requirements 1.2**

- [ ] 5.10 Write property test for product soft delete
  - **Property 3: Product soft delete preservation**
  - **Validates: Requirements 1.3**

- [ ] 5.11 Write property test for product status flag update
  - **Property 4: Product status flag update**
  - **Validates: Requirements 1.4**

- [ ] 5.12 Write property test for SKU uniqueness enforcement
  - **Property 6: SKU uniqueness enforcement**
  - **Validates: Requirements 2.1, 3.1**

- [ ] 5.13 Write property test for product status filtering
  - **Property 14: Product status filtering**
  - **Validates: Requirements 4.2, 4.3**

- [ ] 5.14 Write property test for product date sorting
  - **Property 15: Product date sorting**
  - **Validates: Requirements 4.4**

- [ ] 5.15 Write property test for product name sorting
  - **Property 16: Product name sorting**
  - **Validates: Requirements 4.5**

- [ ] 5.16 Write property test for pagination support
  - **Property 55: Category pagination support**
  - **Validates: Requirements 14.4**

- [ ] 6. Implement category repository
  - _Requirements: 6.1, 6.2, 6.3, 6.4, 7.4, 8.2, 9.1, 10.1, 10.2, 10.3_

- [ ] 6.1 Create CategoryRepository class - CRUD operations
  - Implement create method with database insertion
  - Implement findById and findBySlug methods
  - Implement update method with timestamp update
  - Implement softDelete and hardDelete methods
  - _Requirements: 6.1, 6.2, 6.3_

- [ ] 6.2 Add category listing and filtering methods
  - Implement findAll method with optional deleted inclusion
  - Implement findActive method for public listings
  - Implement findRootCategories method
  - Implement findChildren method for hierarchy
  - _Requirements: 6.4, 10.1, 14.1_

- [ ] 6.3 Add hierarchical operation methods
  - Implement findHierarchical method with tree structure
  - Implement findAncestors method
  - Implement findDescendants method
  - Implement hasCircularReference method for validation
  - _Requirements: 7.4, 9.3, 10.2_

- [ ] 6.4 Add category sorting methods
  - Implement findSortedByPosition method
  - Implement findSortedByName method
  - Support parent-level sorting
  - _Requirements: 10.3_

- [ ] 6.5 Add validation helper methods
  - Implement isSlugUnique method with optional exclude ID
  - Implement exists method for parent validation
  - _Requirements: 8.2, 9.1_

- [ ] 6.6 Add hierarchy building helpers
  - Implement loadHierarchy private method
  - Implement buildHierarchy private method
  - Build parent-child relationships from flat data
  - _Requirements: 10.2_

- [ ] 6.7 Write property test for category unique ID generation
  - **Property 22: Category unique ID generation**
  - **Validates: Requirements 6.1**

- [ ] 6.8 Write property test for category update timestamp
  - **Property 23: Category update timestamp**
  - **Validates: Requirements 6.2**

- [ ] 6.9 Write property test for category soft delete
  - **Property 24: Category soft delete preservation**
  - **Validates: Requirements 6.3**

- [ ] 6.10 Write property test for category status flag update
  - **Property 25: Category status flag update**
  - **Validates: Requirements 6.4**

- [ ] 6.11 Write property test for circular reference prevention
  - **Property 30: Circular reference prevention**
  - **Validates: Requirements 7.4, 9.2, 9.3**

- [ ] 6.12 Write property test for category slug uniqueness
  - **Property 33: Category slug uniqueness and format**
  - **Validates: Requirements 8.2, 9.1**

- [ ] 6.13 Write property test for hierarchical display order
  - **Property 39: Category hierarchical display order**
  - **Validates: Requirements 10.2**

- [ ] 6.14 Write property test for position sorting
  - **Property 40: Category position sorting**
  - **Validates: Requirements 10.3**

- [ ] 7. Implement ecommerce auditor
  - _Requirements: 18.1, 18.2, 18.3, 18.4, 18.5_

- [ ] 7.1 Create EcommerceAuditEntry structure
  - Define struct with all audit fields (entity_type, entity_id, action, user_id, username, changes, ip_address, user_agent, timestamp)
  - _Requirements: 18.1, 18.4_

- [ ] 7.2 Create EcommerceAuditor class
  - Implement product logging methods (logProductCreate, logProductUpdate, logProductDelete, logProductStatusChange)
  - Implement category logging methods (logCategoryCreate, logCategoryUpdate, logCategoryDelete, logCategoryStatusChange)
  - Implement logProductCategoryAssignment method
  - Add private log method for common logging logic
  - _Requirements: 18.1, 18.2, 18.3_

- [ ] 7.3 Add audit querying methods
  - Implement findByEntity method
  - Implement findByUser method with date range
  - Implement findByAction method with date range
  - Implement findRecent method with limit
  - _Requirements: 18.5_

- [ ] 7.4 Add audit configuration and cleanup
  - Implement setEnabled method
  - Implement deleteOlderThan method for cleanup
  - Add serializeChanges helper method for JSON formatting
  - _Requirements: 18.1_

- [ ] 7.5 Write property test for product operation audit logging
  - **Property 68: Product operation audit logging**
  - **Validates: Requirements 18.1**

- [ ] 7.6 Write property test for category operation audit logging
  - **Property 69: Category operation audit logging**
  - **Validates: Requirements 18.2**

- [ ] 7.7 Write property test for association change audit logging
  - **Property 70: Association change audit logging**
  - **Validates: Requirements 18.3**

- [ ] 7.8 Write property test for audit log security information
  - **Property 71: Audit log security information**
  - **Validates: Requirements 18.4**

- [ ] 7.9 Write property test for audit log filtering
  - **Property 72: Audit log filtering support**
  - **Validates: Requirements 18.5**

- [ ] 8. Implement product service
  - _Requirements: 1.1, 1.2, 1.3, 1.4, 1.5, 3.5, 4.1, 4.2, 5.1, 5.2, 5.3, 5.4, 11.1, 12.1, 12.4, 12.5, 13.1, 13.5_

- [ ] 8.1 Create ProductService class - CRUD operations
  - Implement create method with validation and audit logging
  - Implement update method with validation and audit logging
  - Implement softDelete method with audit logging
  - Implement setActive method with audit logging
  - Coordinate with ProductRepository, SlugService, and EcommerceAuditor
  - _Requirements: 1.1, 1.2, 1.3, 1.4_

- [ ] 8.2 Add product retrieval methods
  - Implement findById method
  - Implement findBySlug method with activeOnly parameter
  - Implement findBySku method
  - _Requirements: 13.1, 12.4, 12.5_

- [ ] 8.3 Add admin listing methods
  - Implement findAll method with includeDeleted parameter
  - Implement findByStatus method for filtering
  - Implement findSorted method with sortBy parameter
  - _Requirements: 4.1, 4.2_

- [ ] 8.4 Add public listing methods
  - Implement findActiveProducts method
  - Implement findByCategory method
  - Implement findPaginated method
  - Exclude inactive and soft-deleted products
  - _Requirements: 11.1, 1.5_

- [ ] 8.5 Add category management methods
  - Implement assignToCategory method with audit logging
  - Implement removeFromCategory method with audit logging
  - Implement getProductCategories method
  - _Requirements: 5.1, 5.2, 5.3_

- [ ] 8.6 Add validation methods
  - Implement validateProduct method
  - Implement isSkuAvailable method
  - Implement isSlugAvailable method
  - Add ensureUniqueSlug private method
  - _Requirements: 3.5_

- [ ] 8.7 Write property test for soft deleted product exclusion
  - **Property 5: Soft deleted product exclusion**
  - **Validates: Requirements 1.5**

- [ ] 8.8 Write property test for product validation error details
  - **Property 12: Product validation error details**
  - **Validates: Requirements 3.5**

- [ ] 8.9 Write property test for admin product listing completeness
  - **Property 13: Admin product listing completeness**
  - **Validates: Requirements 4.1**

- [ ] 8.10 Write property test for product-category association creation
  - **Property 17: Product-category association creation**
  - **Validates: Requirements 5.1**

- [ ] 8.11 Write property test for multiple category assignment
  - **Property 18: Multiple category assignment support**
  - **Validates: Requirements 5.2**

- [ ] 8.12 Write property test for specific association removal
  - **Property 19: Specific category association removal**
  - **Validates: Requirements 5.3**

- [ ] 8.13 Write property test for category existence validation
  - **Property 20: Category existence validation**
  - **Validates: Requirements 5.4**

- [ ] 8.14 Write property test for public product listing filtering
  - **Property 42: Public product listing filtering**
  - **Validates: Requirements 11.1, 11.5**

- [ ] 8.15 Write property test for invalid product access
  - **Property 49: Invalid product access returns 404**
  - **Validates: Requirements 12.4, 12.5, 13.2, 13.3**

- [ ] 8.16 Write property test for product slug URL access
  - **Property 50: Product slug URL access**
  - **Validates: Requirements 13.1**

- [ ] 8.17 Write property test for slug routing update
  - **Property 51: Product slug routing update**
  - **Validates: Requirements 13.5**

- [ ] 9. Implement category service
  - _Requirements: 6.1, 6.2, 6.3, 6.4, 6.5, 7.5, 9.5, 10.1, 10.2, 14.1, 15.2, 15.3, 15.5_

- [ ] 9.1 Create CategoryService class - CRUD operations
  - Implement create method with validation and audit logging
  - Implement update method with validation and audit logging
  - Implement softDelete method with audit logging
  - Implement setActive method with audit logging
  - Coordinate with CategoryRepository, SlugService, and EcommerceAuditor
  - _Requirements: 6.1, 6.2, 6.3, 6.4_

- [ ] 9.2 Add category retrieval methods
  - Implement findById method
  - Implement findBySlug method with activeOnly parameter
  - _Requirements: 15.2, 15.3_

- [ ] 9.3 Add admin listing methods
  - Implement findAll method with includeDeleted parameter
  - Implement findHierarchical method with includeDeleted parameter
  - _Requirements: 10.1, 10.2_

- [ ] 9.4 Add public listing methods
  - Implement findActiveHierarchical method
  - Implement findRootCategories method
  - Implement findChildren method
  - Exclude inactive and soft-deleted categories
  - _Requirements: 14.1, 6.5_

- [ ] 9.5 Add hierarchy operation methods
  - Implement moveCategory method with audit logging
  - Implement getBreadcrumb method
  - Implement getCategoryLevel method
  - _Requirements: 7.5_

- [ ] 9.6 Add validation methods
  - Implement validateCategory method
  - Implement isSlugAvailable method
  - Implement wouldCreateCircularReference method
  - Add ensureUniqueSlug and validateHierarchy private methods
  - _Requirements: 9.5_

- [ ] 9.7 Write property test for soft deleted category hierarchy exclusion
  - **Property 26: Soft deleted category hierarchy exclusion**
  - **Validates: Requirements 6.5**

- [ ] 9.8 Write property test for parent deletion hierarchy maintenance
  - **Property 31: Parent deletion hierarchy maintenance**
  - **Validates: Requirements 7.5**

- [ ] 9.9 Write property test for category validation error details
  - **Property 37: Category validation error details**
  - **Validates: Requirements 9.5**

- [ ] 9.10 Write property test for admin category listing completeness
  - **Property 38: Admin category listing completeness**
  - **Validates: Requirements 10.1**

- [ ] 9.11 Write property test for category hierarchy indication
  - **Property 41: Category hierarchy indication**
  - **Validates: Requirements 10.5**

- [ ] 9.12 Write property test for category menu active display
  - **Property 52: Category menu active display**
  - **Validates: Requirements 14.1**

- [ ] 9.13 Write property test for invalid category access
  - **Property 57: Invalid category access returns 404**
  - **Validates: Requirements 15.2, 15.3, 15.5**

- [ ] 10. Implement exception classes
  - _Requirements: 3.1, 7.4, 9.1, 12.4, 12.5, 15.2, 15.3, 17.1, 17.2, 17.3_

- [ ] 10.1 Create ecommerce exception hierarchy
  - Define EcommerceException base class
  - Create ProductNotFoundException
  - Create CategoryNotFoundException
  - Create DuplicateSkuException
  - Create DuplicateSlugException
  - Create CircularReferenceException
  - Create ValidationException with error list
  - _Requirements: 3.1, 7.4, 9.1, 12.4, 12.5, 15.2, 15.3_

- [ ] 10.2 Write unit tests for exception classes
  - Test exception messages and status codes
  - Test ValidationException error list functionality
  - _Requirements: 17.1, 17.2, 17.3_

- [ ] 11. Implement admin controllers
  - _Requirements: 1.1, 1.2, 1.3, 1.4, 4.1, 4.2, 5.1, 5.3, 6.1, 6.2, 6.3, 6.4, 16.1, 16.2, 16.3_

- [ ] 11.1 Create ProductAdminController class
  - Implement index method for product listing with filtering and sorting
  - Implement create method for product creation form
  - Implement store method for product creation processing
  - Implement show method for product details
  - Implement edit method for product editing form
  - Implement update method for product update processing
  - Implement destroy method for product soft deletion
  - Implement activate and deactivate methods for status changes
  - _Requirements: 1.1, 1.2, 1.3, 1.4, 4.1, 4.2_

- [ ] 11.2 Add category assignment methods to ProductAdminController
  - Implement assignCategory method for product-category association
  - Implement removeCategory method for association removal
  - _Requirements: 5.1, 5.3_

- [ ] 11.3 Create CategoryAdminController class
  - Implement index method for category listing in hierarchical order
  - Implement create method for category creation form
  - Implement store method for category creation processing
  - Implement edit method for category editing form
  - Implement update method for category update processing
  - Implement destroy method for category soft deletion
  - Implement activate and deactivate methods for status changes
  - _Requirements: 6.1, 6.2, 6.3, 6.4_

- [ ] 11.4 Add service resolution helpers
  - Add getProductService and getCategoryService private methods
  - Use service container for dependency resolution
  - _Requirements: 16.3_

- [ ] 11.5 Write property test for admin management access allowance
  - **Property 60: Admin management access allowance**
  - **Validates: Requirements 16.3**

- [ ] 11.6 Write integration test for admin product CRUD
  - Test complete product lifecycle through admin interface
  - _Requirements: 1.1, 1.2, 1.3, 1.4_

- [ ] 11.7 Write integration test for admin category CRUD
  - Test complete category lifecycle through admin interface
  - _Requirements: 6.1, 6.2, 6.3, 6.4_

- [ ] 12. Implement public controllers
  - _Requirements: 11.1, 11.2, 12.1, 12.2, 12.3, 13.1, 14.1, 14.2, 14.3, 14.5, 16.4_

- [ ] 12.1 Create ProductController class
  - Implement index method for public product listing
  - Implement show method for product detail page by slug
  - Use ProductService with activeOnly filtering
  - Handle ProductNotFoundException with 404 response
  - _Requirements: 11.1, 12.1, 12.2, 12.3, 13.1_

- [ ] 12.2 Create CategoryController class
  - Implement index method for category menu display
  - Implement show method for category page with products by slug
  - Use CategoryService and ProductService with activeOnly filtering
  - Handle CategoryNotFoundException with 404 response
  - Support pagination for category product listings
  - _Requirements: 14.1, 14.2, 14.3, 14.5_

- [ ] 12.3 Add service resolution helpers
  - Add getProductService and getCategoryService private methods
  - Use service container for dependency resolution
  - _Requirements: 16.4_

- [ ] 12.4 Write property test for product display information
  - **Property 43: Product display information completeness**
  - **Validates: Requirements 11.2**

- [ ] 12.5 Write property test for product detail page information
  - **Property 46: Product detail page information**
  - **Validates: Requirements 12.1**

- [ ] 12.6 Write property test for product detail stock status
  - **Property 47: Product detail stock status**
  - **Validates: Requirements 12.2**

- [ ] 12.7 Write property test for product detail categories display
  - **Property 48: Product detail categories display**
  - **Validates: Requirements 12.3**

- [ ] 12.8 Write property test for category page product display
  - **Property 53: Category page product display**
  - **Validates: Requirements 14.2**

- [ ] 12.9 Write property test for category page product filtering
  - **Property 54: Category page product filtering**
  - **Validates: Requirements 14.3**

- [ ] 12.10 Write property test for category slug URL access
  - **Property 56: Category slug URL access**
  - **Validates: Requirements 14.5, 15.1**

- [ ] 12.11 Write property test for public access without authentication
  - **Property 61: Public access without authentication**
  - **Validates: Requirements 16.4**

- [ ] 13. Implement authorization and error handling
  - _Requirements: 16.1, 16.2, 16.5, 17.1, 17.2, 17.3, 17.4, 17.5_

- [ ] 13.1 Configure authorization middleware for admin routes
  - Apply authorization middleware to all admin routes
  - Require "admin.access" permission for product and category management
  - _Requirements: 16.1, 16.2_

- [ ] 13.2 Implement error response formatting
  - Add method to format ecommerce errors as JSON
  - Handle validation errors with detailed messages
  - Handle not found errors with appropriate messages
  - Handle forbidden access errors
  - _Requirements: 17.1, 17.2, 17.3_

- [ ] 13.3 Add error logging
  - Log detailed error information for debugging
  - Log unauthorized access attempts
  - Show safe error messages to users
  - _Requirements: 16.5, 17.5_

- [ ] 13.4 Write property test for non-admin product management denial
  - **Property 58: Non-admin product management access denial**
  - **Validates: Requirements 16.1**

- [ ] 13.5 Write property test for non-admin category management denial
  - **Property 59: Non-admin category management access denial**
  - **Validates: Requirements 16.2**

- [ ] 13.6 Write property test for unauthorized access logging
  - **Property 62: Unauthorized access logging**
  - **Validates: Requirements 16.5**

- [ ] 13.7 Write property test for not found error response
  - **Property 63: Not found error response**
  - **Validates: Requirements 17.1**

- [ ] 13.8 Write property test for forbidden access error response
  - **Property 64: Forbidden access error response**
  - **Validates: Requirements 17.2**

- [ ] 13.9 Write property test for validation error response
  - **Property 65: Validation error response**
  - **Validates: Requirements 17.3**

- [ ] 13.10 Write property test for server error response
  - **Property 66: Server error response**
  - **Validates: Requirements 17.4**

- [ ] 13.11 Write property test for error logging with safe messages
  - **Property 67: Error logging with safe messages**
  - **Validates: Requirements 17.5**

- [ ] 14. Create ecommerce views and templates
  - _Requirements: 4.1, 6.4, 11.1, 12.1, 14.1, 14.2_

- [ ] 14.1 Create admin product templates
  - Create product listing template with filtering and sorting
  - Create product creation form template
  - Create product editing form template
  - Create product detail template
  - Include category assignment interface
  - _Requirements: 4.1_

- [ ] 14.2 Create admin category templates
  - Create category listing template with hierarchical display
  - Create category creation form template
  - Create category editing form template
  - Include parent category selection
  - _Requirements: 6.4_

- [ ] 14.3 Create public product templates
  - Create product listing template
  - Create product detail template with categories
  - Include stock status display
  - _Requirements: 11.1, 12.1_

- [ ] 14.4 Create public category templates
  - Create category menu template with hierarchy
  - Create category page template with product listings
  - Include pagination controls
  - _Requirements: 14.1, 14.2_

- [ ] 14.5 Create error page templates
  - Create 404 not found template
  - Create 403 forbidden template
  - Create generic error template
  - _Requirements: 17.1, 17.2_

- [ ] 15. Integrate ecommerce with framework
  - _Requirements: All_

- [ ] 15.1 Register ecommerce services in service container
  - Register SlugService as singleton
  - Register ProductRepository as singleton
  - Register CategoryRepository as singleton
  - Register EcommerceAuditor as singleton
  - Register ProductService as singleton
  - Register CategoryService as singleton
  - Load configuration and pass to services
  - _Requirements: All_

- [ ] 15.2 Register ecommerce routes
  - Register admin routes with authorization middleware
  - Register public routes without authentication
  - Use slug-based patterns for SEO URLs
  - Configure route permissions for admin access
  - _Requirements: 13.4, 15.4, 16.1, 16.2_

- [ ] 15.3 Create ecommerce configuration
  - Add ecommerce section to application config
  - Configure pagination settings
  - Configure audit logging settings
  - Configure default currency and other settings
  - _Requirements: All_

- [ ] 15.4 Write unit test for URL format examples
  - Test product URL format "/products/{slug}"
  - Test category URL format "/categories/{slug}"
  - _Requirements: 13.4, 15.4_

- [ ] 16. Write integration tests for complete ecommerce system
  - _Requirements: All_

- [ ] 16.1 Write integration test for product lifecycle
  - Test product creation, update, category assignment, public display, soft deletion
  - _Requirements: 1.1, 1.2, 1.3, 5.1, 11.1, 12.1_

- [ ] 16.2 Write integration test for category hierarchy
  - Test category creation, hierarchy building, product assignment, public display
  - _Requirements: 6.1, 7.1, 7.2, 5.1, 14.1, 14.2_

- [ ] 16.3 Write integration test for slug-based routing
  - Test product and category access via slug URLs
  - Test 404 handling for invalid slugs
  - _Requirements: 13.1, 14.5, 13.2, 15.2_

- [ ] 16.4 Write integration test for admin vs public access
  - Test admin CRUD operations with authorization
  - Test public read-only access without authentication
  - Test access denial for non-admin users
  - _Requirements: 16.1, 16.2, 16.3, 16.4_

- [ ] 16.5 Write integration test for audit logging
  - Test audit log creation for all operations
  - Test audit log querying and filtering
  - _Requirements: 18.1, 18.2, 18.3, 18.5_

- [ ] 16.6 Write integration test for validation and error handling
  - Test validation errors with detailed messages
  - Test duplicate SKU and slug handling
  - Test circular reference prevention
  - _Requirements: 3.1, 3.5, 7.4, 9.1, 9.5_

- [ ] 17. Create ecommerce documentation
  - _Requirements: All_

- [ ] 17.1 Write ecommerce setup guide
  - Document database schema setup
  - Explain configuration options
  - Provide example service registration code
  - Show how to set up admin and public routes
  - _Requirements: All_

- [ ] 17.2 Write ecommerce API documentation
  - Document all public classes and methods
  - Provide usage examples for each service
  - Document admin and public controller endpoints
  - Explain slug generation and SEO features
  - _Requirements: All_

- [ ] 17.3 Write ecommerce user guide
  - Document admin interface usage
  - Explain product and category management
  - Document hierarchy management
  - Provide best practices for SEO
  - _Requirements: All_

- [ ] 17.4 Create ecommerce examples
  - Create example product catalog setup
  - Create example category hierarchy
  - Provide sample data and migration scripts
  - Show integration with authentication/authorization
  - _Requirements: All_

- [ ] 18. Performance testing and optimization
  - _Requirements: 4.4, 4.5, 10.3, 11.1, 14.2_

- [ ] 18.1 Write performance tests for product operations
  - Measure product listing performance with large catalogs
  - Test product search and filtering performance
  - Measure slug generation performance
  - Test pagination performance
  - _Requirements: 4.4, 4.5, 11.1_

- [ ] 18.2 Write performance tests for category operations
  - Measure category hierarchy loading performance
  - Test category tree traversal performance
  - Measure hierarchical display performance
  - _Requirements: 10.3, 14.2_

- [ ] 18.3 Optimize database queries
  - Add database indexes for performance
  - Optimize category hierarchy queries
  - Optimize product-category association queries
  - Consider query result caching
  - _Requirements: All_

- [ ] 19. Final checkpoint - Ensure all tests pass
  - Ensure all tests pass, ask the user if questions arise.