# Implementation Plan

- [x] 1. Set up project structure and build system





  - Create CMake build configuration with Poco, yaml-cpp, cpptoml, gtest, and RapidCheck dependencies
  - Set up directory structure (src/, tests/, examples/, config/)
  - Create main CMakeLists.txt and subdirectory CMake files
  - Configure compiler flags for C++17 or later
  - _Requirements: All (foundational)_

- [x] 2. Implement core configuration management




  - _Requirements: 6.1, 6.2, 6.3, 6.4, 6.5, 6.6_

- [x] 2.1 Create ConfigLoader singleton class


  - Implement singleton pattern with thread-safe instance access
  - Add methods for loading YAML, JSON, and TOML files based on extension
  - Implement configuration merging with environment override logic
  - Add dot-notation path parsing for nested config access
  - _Requirements: 6.1, 6.2, 6.3, 6.4, 6.5, 6.6_

- [x] 2.2 Write property test for environment config override


  - **Property 19: Environment config overrides base config**
  - **Validates: Requirements 6.3**

- [x] 2.3 Write property test for dot notation access


  - **Property 20: Dot notation config access**
  - **Validates: Requirements 6.4**

- [x] 2.4 Write property test for singleton behavior


  - **Property 21: Config Loader singleton**
  - **Validates: Requirements 6.5**

- [x] 2.5 Write property test for config format parsing


  - **Property 22: Config format parsing round-trip**
  - **Validates: Requirements 6.6**


- [x] 3. Implement logging system




  - _Requirements: 12.1, 12.2, 12.3, 12.5_

- [x] 3.1 Create Logger class with file output


  - Implement log level enumeration (DEBUG, INFO, WARNING, ERROR, CRITICAL)
  - Add methods for each log level (debug, info, warning, error, critical)
  - Implement file appending with timestamp and level formatting
  - Add thread-safe logging with mutex protection
  - _Requirements: 12.1, 12.2, 12.3_

- [x] 3.2 Write property test for log message format


  - **Property 40: Log messages include required fields**
  - **Validates: Requirements 12.1**

- [x] 3.3 Write property test for log level filtering


  - **Property 41: Log level filtering**
  - **Validates: Requirements 12.2**

- [x] 3.4 Write property test for file logging


  - **Property 42: File logging appends messages**
  - **Validates: Requirements 12.3**

- [ ] 4. Implement service container
  - _Requirements: 8.1, 8.2, 8.3, 8.4_

- [x] 4.1 Create ServiceContainer class





  - Implement service registration with factory functions
  - Add lazy loading mechanism that instantiates on first resolve
  - Implement singleton instance caching
  - Add thread-safe resolution with mutex protection
  - _Requirements: 8.1, 8.2, 8.3, 8.4_

- [ ] 4.2 Write property test for service registration and resolution
  - **Property 24: Service registration enables resolution**
  - **Validates: Requirements 8.1**

- [ ] 4.3 Write property test for lazy loading
  - **Property 25: Service lazy loading**
  - **Validates: Requirements 8.2**

- [ ] 4.4 Write property test for singleton behavior
  - **Property 26: Service singleton behavior**
  - **Validates: Requirements 8.3**

- [ ] 5. Implement routing system
  - _Requirements: 2.1, 2.2, 2.3, 2.4, 2.5, 2.6_

- [x] 5.1 Create Route and RouteMatch structures





  - Define Route struct with method, pattern (regex), controller, action, and parameter names
  - Define RouteMatch struct with matched flag, controller, action, and extracted parameters
  - _Requirements: 2.1, 2.2_

- [x] 5.2 Create Router class with route registration





  - Implement addRoute method that compiles URL patterns to regex
  - Add support for parameter placeholders (e.g., :id, :name)
  - Implement setDefaultRoute and set404Handler methods
  - _Requirements: 2.1, 2.2, 2.5, 2.6_

- [x] 5.3 Implement route matching logic





  - Create match method that tests URL against registered routes in order
  - Extract parameter values from matched URLs using regex capture groups
  - Implement HTTP method filtering
  - Return first matching route or default/404 handler
  - _Requirements: 2.1, 2.2, 2.3, 2.4, 2.5_

- [ ] 5.4 Write property test for static route matching
  - **Property 3: Static routes match exact paths only**
  - **Validates: Requirements 2.1**

- [ ] 5.5 Write property test for parameter extraction
  - **Property 4: Route parameter extraction round-trip**
  - **Validates: Requirements 2.2**

- [ ] 5.6 Write property test for first match selection
  - **Property 5: First matching route wins**
  - **Validates: Requirements 2.3**

- [ ] 5.7 Write property test for HTTP method constraints
  - **Property 6: HTTP method constraints are enforced**
  - **Validates: Requirements 2.4**

- [x] 5.8 Write unit tests for default and 404 handlers





  - Test default route invocation when no routes match
  - Test custom 404 handler invocation
  - _Requirements: 2.5, 2.6_

- [ ] 6. Implement security components
  - _Requirements: 9.5, 9.6, 9.8_

- [x] 6.1 Create XSSFilter class





  - Implement HTML entity escaping for special characters (<, >, &, ", ')
  - Add method to sanitize strings for safe HTML output
  - _Requirements: 9.5_

- [x] 6.2 Create CSRFProtection class





  - Implement token generation using secure random values
  - Add token storage in session
  - Implement token validation method
  - _Requirements: 9.6_

- [ ] 6.3 Write property test for XSS filtering
  - **Property 29: XSS filtering escapes HTML**
  - **Validates: Requirements 9.5**

- [ ] 6.4 Write property test for CSRF token validation
  - **Property 30: CSRF token generation and validation**
  - **Validates: Requirements 9.6**

- [ ] 6.5 Write property test for input sanitization
  - **Property 31: Input sanitization removes dangerous characters**
  - **Validates: Requirements 9.8**

- [ ] 7. Implement input handling
  - _Requirements: 9.1, 9.2, 9.3, 9.4_

- [x] 7.1 Create UploadedFile structure





  - Define struct with name, tmpPath, mimeType, and size fields
  - _Requirements: 9.4_

- [x] 7.2 Create InputHandler class





  - Implement constructor that parses Poco HTTPServerRequest
  - Add parseQueryString method for GET parameters
  - Add parsePostData method for POST form data
  - Add parseCookies method for cookie values
  - Add parseMultipart method for file uploads
  - Implement get, post, cookie, and file accessor methods
  - Integrate XSSFilter for automatic sanitization
  - _Requirements: 9.1, 9.2, 9.3, 9.4_

- [ ] 7.3 Write property test for input parsing
  - **Property 28: Input parsing correctness**
  - **Validates: Requirements 9.1, 9.2, 9.3, 9.4**

- [ ] 8. Implement session management
  - _Requirements: 10.1, 10.2, 10.3, 10.4, 10.5, 10.6_

- [x] 8.1 Create SessionStorage interface and implementations





  - Define SessionStorage abstract base class with save, load, remove methods
  - Implement FileSessionStorage with file-based persistence
  - Implement DatabaseSessionStorage with database table persistence
  - _Requirements: 10.2, 10.3_

- [x] 8.2 Create SessionManager class





  - Implement session ID generation using UUIDs or secure random strings
  - Add start method that generates ID and creates session
  - Add destroy method that removes session data
  - Implement set, get, has methods for session data access
  - Add session expiration checking based on timeout
  - Integrate with SessionStorage for persistence
  - _Requirements: 10.1, 10.4, 10.5, 10.6_

- [ ] 8.3 Write property test for session ID uniqueness
  - **Property 32: Session ID uniqueness**
  - **Validates: Requirements 10.1**

- [ ] 8.4 Write property test for file session storage
  - **Property 33: File session storage persistence**
  - **Validates: Requirements 10.2**

- [ ] 8.5 Write property test for database session storage
  - **Property 34: Database session storage persistence**
  - **Validates: Requirements 10.3**

- [ ] 8.6 Write property test for session data round-trip
  - **Property 35: Session data round-trip**
  - **Validates: Requirements 10.4, 10.5**

- [ ] 8.7 Write property test for session expiration
  - **Property 36: Session expiration cleanup**
  - **Validates: Requirements 10.6**

- [ ] 9. Implement view engine
  - _Requirements: 4.1, 4.2, 4.3, 4.4, 4.5_

- [x] 9.1 Create ViewEngine class





  - Implement constructor with views path configuration
  - Add loadTemplate method that reads template files
  - Implement template caching with map storage
  - _Requirements: 4.1_

- [x] 9.2 Implement template parsing and variable injection





  - Add parseTemplate method that finds {{ variable }} placeholders
  - Implement variable substitution from ViewData map
  - Handle missing variables gracefully
  - _Requirements: 4.2_

- [x] 9.3 Implement partial view support




  - Add renderPartial method for recursive partial rendering
  - Parse {% include "partial_name" %} syntax
  - Inject partial content into parent template
  - _Requirements: 4.3_

- [x] 9.4 Implement layout support





  - Parse {% extends "layout_name" %} syntax
  - Parse {% block content %}...{% endblock %} syntax
  - Render template content within layout structure
  - _Requirements: 4.4_

- [x] 9.5 Add template error handling




  - Throw exception with template path when file not found
  - _Requirements: 4.5_

- [ ] 9.6 Write property test for template loading
  - **Property 11: Templates loaded from configured directory**
  - **Validates: Requirements 4.1**

- [ ] 9.7 Write property test for variable injection
  - **Property 12: Template variable injection**
  - **Validates: Requirements 4.2**

- [ ] 9.8 Write property test for partial rendering
  - **Property 13: Partial views are recursively rendered**
  - **Validates: Requirements 4.3**

- [ ] 9.9 Write property test for layout wrapping
  - **Property 14: Layout wraps template content**
  - **Validates: Requirements 4.4**

- [x] 9.10 Write unit test for missing template exception





  - Test that exception is thrown with correct template path
  - _Requirements: 4.5_

- [ ] 10. Implement database layer
  - _Requirements: 5.2, 5.3, 5.4, 5.5_

- [x] 10.1 Create DatabaseConnection class





  - Wrap Poco::Data::Session for database connectivity
  - Implement connection pooling
  - Add execute method for running SQL statements
  - _Requirements: 5.1_

- [x] 10.2 Create QueryBuilder class





  - Implement fluent interface with table, select, where, orderBy, limit, offset methods
  - Add buildSQL method that generates parameterized SQL
  - Implement get, first methods for SELECT queries
  - Implement insert, update, remove methods for data modification
  - Ensure all queries use parameter binding to prevent SQL injection
  - _Requirements: 5.2_

- [x] 10.3 Create BaseModel class




  - Implement Active Record pattern with attributes map
  - Add save method that inserts if new, updates if existing
  - Add remove method that deletes database row
  - Implement static find and all methods for querying
  - Add get and set methods for attribute access
  - Define virtual tableName and primaryKey methods
  - _Requirements: 5.3, 5.4, 5.5_

- [ ] 10.4 Write property test for parameterized SQL generation
  - **Property 15: Query Builder generates parameterized SQL**
  - **Validates: Requirements 5.2**

- [ ] 10.5 Write property test for Active Record save
  - **Property 16: Active Record save behavior**
  - **Validates: Requirements 5.3**

- [ ] 10.6 Write property test for Active Record delete
  - **Property 17: Active Record delete removes row**
  - **Validates: Requirements 5.4**

- [ ] 10.7 Write property test for query result objects
  - **Property 18: Query results return model objects**
  - **Validates: Requirements 5.5**

- [ ] 11. Implement controller layer
  - _Requirements: 3.1, 3.2, 3.3, 3.4_

- [x] 11.1 Create Request and Response wrapper classes




  - Wrap Poco::Net::HTTPServerRequest and HTTPServerResponse
  - Provide convenient access to request data and response methods
  - _Requirements: 3.1, 3.3_

- [x] 11.2 Create BaseController class




  - Implement constructor accepting Request, Response, and ServiceContainer
  - Add input, get, post methods for accessing request data
  - Add session method for accessing session
  - Implement render method that invokes ViewEngine
  - Implement json method for JSON responses
  - Implement redirect method for HTTP redirects
  - _Requirements: 3.1, 3.2, 3.3, 3.4_

- [ ] 11.3 Write property test for controller input access
  - **Property 7: Controllers access request input data**
  - **Validates: Requirements 3.1**

- [ ] 11.4 Write property test for route parameter passing
  - **Property 8: Route parameters passed to action methods**
  - **Validates: Requirements 3.2**

- [ ] 11.5 Write property test for response handling
  - **Property 9: Action method responses are handled**
  - **Validates: Requirements 3.3**

- [ ] 11.6 Write property test for view rendering
  - **Property 10: Controller render invokes view engine**
  - **Validates: Requirements 3.4**

- [ ] 12. Implement error handling
  - _Requirements: 11.1, 11.2, 11.3, 11.4, 11.5_

- [x] 12.1 Create exception hierarchy




  - Define FrameworkException base class with message and status code
  - Create NotFoundException, ValidationException, UnauthorizedException, ForbiddenException subclasses
  - _Requirements: 11.1_

- [x] 12.2 Create ErrorHandler class




  - Implement handleException method that catches exceptions
  - Add environment-based error page rendering (detailed for dev, generic for prod)
  - Implement custom error page support per status code
  - Integrate with Logger to log all errors
  - _Requirements: 11.1, 11.2, 11.3, 11.4, 11.5_

- [ ] 12.3 Write property test for exception handling
  - **Property 37: Exception handling invokes error handler**
  - **Validates: Requirements 11.1**

- [x] 12.4 Write unit tests for environment-based error pages





  - Test development mode shows detailed errors
  - Test production mode shows generic errors
  - _Requirements: 11.2, 11.3_

- [ ] 12.5 Write property test for custom error pages
  - **Property 38: Custom error pages are used**
  - **Validates: Requirements 11.4**

- [ ] 12.6 Write property test for error logging
  - **Property 39: Errors are always logged**
  - **Validates: Requirements 11.5**

- [ ] 13. Implement file upload handling
  - _Requirements: 13.1, 13.2, 13.3, 13.4, 13.5_

- [x] 13.1 Create ValidationResult structure




  - Define struct with valid flag and error message
  - _Requirements: 13.5_

- [x] 13.2 Create FileUploadHandler class




  - Implement constructor with upload path configuration
  - Add setMaxSize and setAllowedMimeTypes configuration methods
  - Implement validate method that checks size and MIME type
  - Implement move method that relocates file to permanent storage
  - Add generateSafeFilename method that sanitizes filenames
  - Add detectMimeType method using file content inspection
  - _Requirements: 13.1, 13.2, 13.3, 13.4, 13.5_

- [ ] 13.3 Write property test for file size validation
  - **Property 44: File size validation**
  - **Validates: Requirements 13.1**

- [ ] 13.4 Write property test for MIME type validation
  - **Property 45: MIME type validation**
  - **Validates: Requirements 13.2**

- [ ] 13.5 Write property test for file move operation
  - **Property 46: Valid uploads can be moved**
  - **Validates: Requirements 13.3**

- [ ] 13.6 Write property test for safe filename generation
  - **Property 47: Safe filename generation**
  - **Validates: Requirements 13.4**

- [ ] 13.7 Write property test for validation error messages
  - **Property 48: Validation failure provides error details**
  - **Validates: Requirements 13.5**

- [ ] 14. Implement front controller
  - _Requirements: 1.2, 1.3, 1.4, 1.5_

- [x] 14.1 Create FrontController class





  - Extend Poco::Net::HTTPRequestHandler
  - Implement handleRequest method as main entry point
  - Initialize request context (InputHandler, SessionManager)
  - Delegate to Router for route matching
  - Instantiate and invoke matched controller action
  - Handle exceptions using ErrorHandler
  - Send HTTP response back to client
  - _Requirements: 1.2, 1.3, 1.4, 1.5_

- [ ] 14.2 Write property test for router delegation
  - **Property 1: Router delegates to matched controller**
  - **Validates: Requirements 1.2, 1.3**

- [ ] 14.3 Write property test for view rendering response
  - **Property 2: View rendering produces HTTP response**
  - **Validates: Requirements 1.4, 1.5**

- [ ] 15. Implement helper functions system
  - _Requirements: 7.1, 7.2, 7.3_

- [x] 15.1 Create HelperRegistry class





  - Implement helper function registration with name and function pointer
  - Add call method to invoke registered helpers
  - Provide global access to helper registry
  - _Requirements: 7.1, 7.2, 7.3_

- [ ] 15.2 Write property test for custom helper registration
  - **Property 23: Custom helper registration and invocation**
  - **Validates: Requirements 7.3**

- [ ] 16. Create application bootstrap and server setup
  - _Requirements: All (integration)_

- [x] 16.1 Create Application class





  - Implement initialization that loads config, sets up services, and registers routes
  - Create Poco HTTPServer with FrontController factory
  - Add start and stop methods for server lifecycle
  - _Requirements: All_

- [x] 16.2 Create example application





  - Set up example directory structure with controllers, models, views
  - Create sample HomeController with index action
  - Create sample User model
  - Create sample view templates with layout and partials
  - Create configuration files (app.yaml, app.development.yaml)
  - Create main.cpp that bootstraps and runs the application
  - _Requirements: All_

- [x] 16.3 Write integration tests for full request lifecycle





  - Test complete flow from HTTP request to response
  - Test routing, controller invocation, view rendering
  - Test session persistence across requests
  - Test error handling and custom error pages
  - _Requirements: 1.1, 1.2, 1.3, 1.4, 1.5_

- [ ] 17. Create documentation
  - _Requirements: All_

- [x] 17.1 Write README with getting started guide




  - Document installation and dependencies
  - Provide quick start example
  - Explain directory structure
  - Link to detailed documentation
  - _Requirements: All_

- [x] 17.2 Write API documentation




  - Document all public classes and methods
  - Provide usage examples for each component
  - Document configuration options
  - Explain routing syntax and patterns
  - _Requirements: All_

- [ ] 18. Final checkpoint - Ensure all tests pass
  - Ensure all tests pass, ask the user if questions arise.
