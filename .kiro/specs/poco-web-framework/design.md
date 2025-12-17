# Design Document: Poco Web Framework

## Overview

The Poco Web Framework is a modern C++ web application framework built on top of the Poco C++ Libraries. It provides a complete MVC architecture with routing, templating, ORM-like database access, session management, and comprehensive security features. The framework follows the front controller pattern where all HTTP requests flow through a central dispatcher that coordinates routing, controller invocation, and response generation.

The framework is designed to be:
- **Performant**: Leveraging C++ and Poco's efficient HTTP server implementation
- **Secure**: Built-in XSS filtering, CSRF protection, and input sanitization
- **Flexible**: Support for multiple configuration formats, session backends, and extensible service container
- **Developer-friendly**: Clean MVC separation, fluent query builder, and Active Record pattern

## Architecture

### High-Level Architecture

```mermaid
graph TB
    Client[HTTP Client]
    Server[Poco HTTPServer]
    FC[Front Controller]
    Router[Router]
    Controller[Controller]
    View[View Engine]
    Model[Model Layer]
    DB[(Database)]
    
    Client -->|HTTP Request| Server
    Server -->|Request| FC
    FC -->|Route Matching| Router
    Router -->|Dispatch| Controller
    Controller -->|Query Data| Model
    Model -->|SQL| DB
    DB -->|Results| Model
    Model -->|Data| Controller
    Controller -->|Render| View
    View -->|HTML| FC
    FC -->|HTTP Response| Server
    Server -->|Response| Client
```

### Component Architecture

```mermaid
graph TB
    subgraph Core Layer
        FC[FrontController]
        Router[Router]
        Config[ConfigLoader]
        SC[ServiceContainer]
    end
    
    subgraph Application Layer
        Controller[BaseController]
        Model[BaseModel]
        View[ViewEngine]
    end
    
    subgraph Infrastructure Layer
        DB[DatabaseConnection]
        QB[QueryBuilder]
        Session[SessionManager]
        Logger[Logger]
    end
    
    subgraph Security Layer
        Input[InputHandler]
        CSRF[CSRFProtection]
        XSS[XSSFilter]
    end
    
    FC --> Router
    FC --> SC
    Router --> Controller
    Controller --> Model
    Controller --> View
    Model --> QB
    QB --> DB
    Controller --> Session
    Controller --> Input
    Input --> XSS
    Input --> CSRF
    SC --> Logger
    SC --> Config
```

## Components and Interfaces

### 1. Front Controller

**Class**: `FrontController`

**Responsibilities**:
- Receive all incoming HTTP requests from Poco HTTPServer
- Initialize request context (session, input, etc.)
- Delegate to Router for route matching
- Invoke matched controller action
- Handle exceptions and error responses
- Send HTTP response back to client

**Key Methods**:
```cpp
class FrontController : public Poco::Net::HTTPRequestHandler {
public:
    void handleRequest(Poco::Net::HTTPServerRequest& request, 
                      Poco::Net::HTTPServerResponse& response) override;
    void setRouter(std::shared_ptr<Router> router);
    void setServiceContainer(std::shared_ptr<ServiceContainer> container);
private:
    std::shared_ptr<Router> _router;
    std::shared_ptr<ServiceContainer> _container;
};
```

### 2. Router

**Class**: `Router`

**Responsibilities**:
- Register routes with URL patterns, HTTP methods, and controller/action mappings
- Match incoming request URLs against registered routes
- Extract route parameters from URLs
- Return matched route information or 404 handler

**Key Methods**:
```cpp
class Router {
public:
    void addRoute(const std::string& method, const std::string& pattern,
                 const std::string& controller, const std::string& action);
    void setDefaultRoute(const std::string& controller, const std::string& action);
    void set404Handler(const std::string& controller, const std::string& action);
    
    RouteMatch match(const std::string& method, const std::string& uri);
    
private:
    std::vector<Route> _routes;
    Route _defaultRoute;
    Route _notFoundRoute;
};

struct Route {
    std::string method;
    std::regex pattern;
    std::string controller;
    std::string action;
    std::vector<std::string> paramNames;
};

struct RouteMatch {
    bool matched;
    std::string controller;
    std::string action;
    std::map<std::string, std::string> params;
};
```

### 3. Controller Layer

**Base Class**: `BaseController`

**Responsibilities**:
- Provide access to request data (GET, POST, cookies, files)
- Provide access to session
- Render views with data
- Return JSON responses
- Redirect to other URLs

**Key Methods**:
```cpp
class BaseController {
public:
    BaseController(std::shared_ptr<Request> request,
                  std::shared_ptr<Response> response,
                  std::shared_ptr<ServiceContainer> container);
    
    virtual ~BaseController() = default;
    
    // Input access
    std::string input(const std::string& key, const std::string& defaultValue = "");
    std::string get(const std::string& key, const std::string& defaultValue = "");
    std::string post(const std::string& key, const std::string& defaultValue = "");
    
    // Response methods
    void render(const std::string& viewName, const ViewData& data = {});
    void json(const Poco::JSON::Object& data);
    void redirect(const std::string& url, int statusCode = 302);
    
    // Session access
    Session& session();
    
protected:
    std::shared_ptr<Request> _request;
    std::shared_ptr<Response> _response;
    std::shared_ptr<ServiceContainer> _container;
};
```

### 4. View Engine

**Class**: `ViewEngine`

**Responsibilities**:
- Load template files from configured directory
- Parse template syntax for variable placeholders
- Inject data into templates
- Handle partial views and layouts
- Cache compiled templates for performance

**Template Syntax**:
- Variables: `{{ variableName }}`
- Partials: `{% include "partial_name" %}`
- Layouts: `{% extends "layout_name" %}` and `{% block content %}...{% endblock %}`

**Key Methods**:
```cpp
class ViewEngine {
public:
    ViewEngine(const std::string& viewsPath);
    
    std::string render(const std::string& templateName, const ViewData& data);
    void setLayout(const std::string& layoutName);
    void clearCache();
    
private:
    std::string loadTemplate(const std::string& name);
    std::string parseTemplate(const std::string& content, const ViewData& data);
    std::string renderPartial(const std::string& name, const ViewData& data);
    
    std::string _viewsPath;
    std::map<std::string, std::string> _templateCache;
};

using ViewData = std::map<std::string, std::string>;
```

### 5. Model Layer

**Base Class**: `BaseModel`

**Responsibilities**:
- Provide Active Record pattern for database operations
- Define table name and primary key
- Implement CRUD operations (create, read, update, delete)
- Support relationships between models

**Key Methods**:
```cpp
class BaseModel {
public:
    BaseModel(std::shared_ptr<DatabaseConnection> db);
    virtual ~BaseModel() = default;
    
    // Active Record methods
    bool save();
    bool remove();
    static std::shared_ptr<BaseModel> find(int id);
    static std::vector<std::shared_ptr<BaseModel>> all();
    
    // Attribute access
    void set(const std::string& key, const Poco::Dynamic::Var& value);
    Poco::Dynamic::Var get(const std::string& key) const;
    
protected:
    virtual std::string tableName() const = 0;
    virtual std::string primaryKey() const { return "id"; }
    
    std::map<std::string, Poco::Dynamic::Var> _attributes;
    std::shared_ptr<DatabaseConnection> _db;
    bool _isNew = true;
};
```

**Class**: `QueryBuilder`

**Responsibilities**:
- Provide fluent interface for building SQL queries
- Generate parameterized queries to prevent SQL injection
- Support SELECT, INSERT, UPDATE, DELETE operations
- Support WHERE conditions, JOINs, ORDER BY, LIMIT

**Key Methods**:
```cpp
class QueryBuilder {
public:
    QueryBuilder(std::shared_ptr<DatabaseConnection> db);
    
    QueryBuilder& table(const std::string& tableName);
    QueryBuilder& select(const std::vector<std::string>& columns = {"*"});
    QueryBuilder& where(const std::string& column, const std::string& op, 
                       const Poco::Dynamic::Var& value);
    QueryBuilder& orderBy(const std::string& column, const std::string& direction = "ASC");
    QueryBuilder& limit(int count);
    QueryBuilder& offset(int count);
    
    std::vector<Poco::JSON::Object> get();
    Poco::JSON::Object first();
    int insert(const std::map<std::string, Poco::Dynamic::Var>& data);
    int update(const std::map<std::string, Poco::Dynamic::Var>& data);
    int remove();
    
private:
    std::string buildSQL();
    
    std::shared_ptr<DatabaseConnection> _db;
    std::string _table;
    std::vector<std::string> _selectColumns;
    std::vector<WhereClause> _whereClauses;
    std::string _orderColumn;
    std::string _orderDirection;
    int _limitCount = -1;
    int _offsetCount = 0;
};
```

### 6. Configuration Management

**Class**: `ConfigLoader` (Singleton)

**Responsibilities**:
- Load base configuration file
- Load environment-specific configuration
- Merge configurations with override precedence
- Provide dot-notation access to config values
- Support YAML, JSON, and TOML formats

**Key Methods**:
```cpp
class ConfigLoader {
public:
    static ConfigLoader& instance();
    
    void load(const std::string& configPath, const std::string& environment = "");
    
    template<typename T>
    T get(const std::string& key, const T& defaultValue = T()) const;
    
    bool has(const std::string& key) const;
    
private:
    ConfigLoader() = default;
    ConfigLoader(const ConfigLoader&) = delete;
    ConfigLoader& operator=(const ConfigLoader&) = delete;
    
    Poco::JSON::Object parseFile(const std::string& filePath);
    void merge(Poco::JSON::Object& base, const Poco::JSON::Object& override);
    
    Poco::JSON::Object _config;
};
```

### 7. Service Container

**Class**: `ServiceContainer`

**Responsibilities**:
- Register service factories
- Lazy-load services on first access
- Maintain singleton instances
- Resolve service dependencies

**Key Methods**:
```cpp
class ServiceContainer {
public:
    template<typename T>
    void registerService(const std::string& name, 
                        std::function<std::shared_ptr<T>()> factory);
    
    template<typename T>
    std::shared_ptr<T> resolve(const std::string& name);
    
    bool has(const std::string& name) const;
    
private:
    std::map<std::string, std::function<std::shared_ptr<void>()>> _factories;
    std::map<std::string, std::shared_ptr<void>> _instances;
    std::mutex _mutex;
};
```

### 8. Input Handling & Security

**Class**: `InputHandler`

**Responsibilities**:
- Parse and provide access to GET, POST, COOKIE, FILE data
- Apply XSS filtering to input values
- Validate CSRF tokens
- Sanitize input based on rules

**Key Methods**:
```cpp
class InputHandler {
public:
    InputHandler(Poco::Net::HTTPServerRequest& request);
    
    std::string get(const std::string& key, const std::string& defaultValue = "");
    std::string post(const std::string& key, const std::string& defaultValue = "");
    std::string cookie(const std::string& key, const std::string& defaultValue = "");
    UploadedFile file(const std::string& key);
    
    std::string sanitize(const std::string& value);
    bool validateCSRF(const std::string& token);
    
private:
    void parseQueryString();
    void parsePostData();
    void parseCookies();
    void parseMultipart();
    
    std::map<std::string, std::string> _getData;
    std::map<std::string, std::string> _postData;
    std::map<std::string, std::string> _cookies;
    std::map<std::string, UploadedFile> _files;
    std::shared_ptr<XSSFilter> _xssFilter;
    std::shared_ptr<CSRFProtection> _csrfProtection;
};

struct UploadedFile {
    std::string name;
    std::string tmpPath;
    std::string mimeType;
    size_t size;
};
```

**Class**: `XSSFilter`

**Responsibilities**:
- Escape HTML special characters
- Remove dangerous tags and attributes
- Sanitize URLs

**Class**: `CSRFProtection`

**Responsibilities**:
- Generate unique CSRF tokens per session
- Validate tokens on state-changing requests
- Store tokens in session

### 9. Session Management

**Class**: `SessionManager`

**Responsibilities**:
- Generate unique session IDs
- Store and retrieve session data
- Handle session expiration
- Support multiple storage backends

**Key Methods**:
```cpp
class SessionManager {
public:
    SessionManager(std::shared_ptr<SessionStorage> storage);
    
    std::string start();
    void destroy(const std::string& sessionId);
    
    void set(const std::string& sessionId, const std::string& key, 
            const Poco::Dynamic::Var& value);
    Poco::Dynamic::Var get(const std::string& sessionId, const std::string& key);
    bool has(const std::string& sessionId, const std::string& key);
    
private:
    std::shared_ptr<SessionStorage> _storage;
    int _timeout = 3600; // seconds
};

class SessionStorage {
public:
    virtual ~SessionStorage() = default;
    virtual void save(const std::string& id, const std::string& data) = 0;
    virtual std::string load(const std::string& id) = 0;
    virtual void remove(const std::string& id) = 0;
};

class FileSessionStorage : public SessionStorage {
    // File-based implementation
};

class DatabaseSessionStorage : public SessionStorage {
    // Database-based implementation
};
```

### 10. Error Handling

**Class**: `ErrorHandler`

**Responsibilities**:
- Catch exceptions during request processing
- Log error details
- Render appropriate error pages based on environment
- Support custom error pages per status code

**Key Methods**:
```cpp
class ErrorHandler {
public:
    ErrorHandler(const std::string& environment);
    
    void handleException(const std::exception& e, 
                        Poco::Net::HTTPServerResponse& response);
    void setCustomErrorPage(int statusCode, const std::string& templatePath);
    
private:
    std::string renderErrorPage(int statusCode, const std::string& message, 
                                const std::string& details = "");
    
    std::string _environment;
    std::map<int, std::string> _customErrorPages;
    std::shared_ptr<Logger> _logger;
};
```

### 11. Logging System

**Class**: `Logger`

**Responsibilities**:
- Write log messages with timestamps and levels
- Support multiple log levels (DEBUG, INFO, WARNING, ERROR, CRITICAL)
- Write to files with rotation support
- Allow custom logger implementations

**Key Methods**:
```cpp
enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

class Logger {
public:
    Logger(const std::string& logPath, LogLevel minLevel = LogLevel::INFO);
    
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
    void critical(const std::string& message);
    
    void setLevel(LogLevel level);
    
private:
    void log(LogLevel level, const std::string& message);
    void rotate();
    
    std::string _logPath;
    LogLevel _minLevel;
    std::ofstream _logFile;
    std::mutex _mutex;
};
```

### 12. File Upload Handler

**Class**: `FileUploadHandler`

**Responsibilities**:
- Validate file size against limits
- Verify MIME types
- Move uploaded files to permanent storage
- Generate safe filenames

**Key Methods**:
```cpp
class FileUploadHandler {
public:
    FileUploadHandler(const std::string& uploadPath);
    
    void setMaxSize(size_t bytes);
    void setAllowedMimeTypes(const std::vector<std::string>& types);
    
    ValidationResult validate(const UploadedFile& file);
    std::string move(const UploadedFile& file, const std::string& destination = "");
    
private:
    std::string generateSafeFilename(const std::string& originalName);
    std::string detectMimeType(const std::string& filePath);
    
    std::string _uploadPath;
    size_t _maxSize = 10 * 1024 * 1024; // 10MB default
    std::vector<std::string> _allowedMimeTypes;
};

struct ValidationResult {
    bool valid;
    std::string error;
};
```

## Data Models

### Configuration File Structure

**config/app.yaml**:
```yaml
app:
  name: "My Poco App"
  environment: "development"
  debug: true

server:
  host: "0.0.0.0"
  port: 8080
  threads: 4

database:
  driver: "mysql"
  host: "localhost"
  port: 3306
  database: "myapp"
  username: "root"
  password: ""

session:
  driver: "file"  # or "database"
  lifetime: 3600
  path: "./storage/sessions"

security:
  csrf_protection: true
  xss_filtering: true

logging:
  level: "info"
  path: "./storage/logs/app.log"
  rotation: "daily"

views:
  path: "./resources/views"
  cache: true
```

### Route Definition

Routes are typically defined in application code:

```cpp
router->addRoute("GET", "/", "HomeController", "index");
router->addRoute("GET", "/users", "UserController", "index");
router->addRoute("GET", "/users/:id", "UserController", "show");
router->addRoute("POST", "/users", "UserController", "store");
router->addRoute("PUT", "/users/:id", "UserController", "update");
router->addRoute("DELETE", "/users/:id", "UserController", "destroy");
```

### Database Schema

**sessions table** (for database session storage):
```sql
CREATE TABLE sessions (
    id VARCHAR(255) PRIMARY KEY,
    data TEXT,
    last_activity TIMESTAMP,
    INDEX idx_last_activity (last_activity)
);
```

## Correctness Properties

*A property is a characteristic or behavior that should hold true across all valid executions of a system—essentially, a formal statement about what the system should do. Properties serve as the bridge between human-readable specifications and machine-verifiable correctness guarantees.*


### Property 1: Router delegates to matched controller
*For any* HTTP request with a matching route, the Front Controller should invoke the Router's match method and dispatch to the corresponding controller action.
**Validates: Requirements 1.2, 1.3**

### Property 2: View rendering produces HTTP response
*For any* controller action that renders a view, the View Engine should generate HTML content that is returned in the HTTP response.
**Validates: Requirements 1.4, 1.5**

### Property 3: Static routes match exact paths only
*For any* registered static route pattern, the Router should match only URLs that exactly match the pattern, rejecting partial or extended matches.
**Validates: Requirements 2.1**

### Property 4: Route parameter extraction round-trip
*For any* parameterized route with placeholders, if we construct a URL with specific parameter values, the Router should extract those exact values back from the URL.
**Validates: Requirements 2.2**

### Property 5: First matching route wins
*For any* set of overlapping route patterns, when a URL matches multiple routes, the Router should always select the first registered matching route.
**Validates: Requirements 2.3**

### Property 6: HTTP method constraints are enforced
*For any* route with an HTTP method constraint, requests with different HTTP methods should not match that route.
**Validates: Requirements 2.4**

### Property 7: Controllers access request input data
*For any* controller instance, the request input data (GET, POST, cookies, files) should be accessible through the controller's input methods.
**Validates: Requirements 3.1**

### Property 8: Route parameters passed to action methods
*For any* action method invocation, the route parameters extracted by the Router should be available to the action method.
**Validates: Requirements 3.2**

### Property 9: Action method responses are handled
*For any* action method that returns a response object, the Framework should process and send that response to the client.
**Validates: Requirements 3.3**

### Property 10: Controller render invokes view engine
*For any* controller render call with a template name and data, the View Engine should be invoked with those parameters.
**Validates: Requirements 3.4**

### Property 11: Templates loaded from configured directory
*For any* template name, the View Engine should attempt to load the template file from the configured views directory path.
**Validates: Requirements 4.1**

### Property 12: Template variable injection
*For any* template with variable placeholders and any provided data map, the rendered output should contain the injected values at the placeholder locations.
**Validates: Requirements 4.2**

### Property 13: Partial views are recursively rendered
*For any* template containing partial view references, the final rendered output should include the content of all referenced partials.
**Validates: Requirements 4.3**

### Property 14: Layout wraps template content
*For any* template that extends a layout, the rendered output should contain the template content wrapped within the layout structure.
**Validates: Requirements 4.4**

### Property 15: Query Builder generates parameterized SQL
*For any* query constructed using the Query Builder, the resulting SQL statement should use parameter placeholders rather than inline values to prevent SQL injection.
**Validates: Requirements 5.2**

### Property 16: Active Record save behavior
*For any* Active Record model, calling save() on a new model should insert a row, while calling save() on an existing model (with primary key) should update the existing row.
**Validates: Requirements 5.3**

### Property 17: Active Record delete removes row
*For any* Active Record model with a primary key, calling remove() should delete the corresponding database row.
**Validates: Requirements 5.4**

### Property 18: Query results return model objects
*For any* executed query, the results should be returned as properly instantiated model objects or collections of model objects.
**Validates: Requirements 5.5**

### Property 19: Environment config overrides base config
*For any* configuration key that exists in both base and environment-specific config files, the Config Loader should return the environment-specific value.
**Validates: Requirements 6.3**

### Property 20: Dot notation config access
*For any* valid configuration path using dot notation (e.g., "database.host"), the Config Loader should return the correct nested value.
**Validates: Requirements 6.4**

### Property 21: Config Loader singleton
*For any* multiple accesses to the Config Loader instance, the same singleton object should be returned.
**Validates: Requirements 6.5**

### Property 22: Config format parsing round-trip
*For any* valid configuration data, parsing from YAML/JSON/TOML format and then serializing back should preserve the configuration values.
**Validates: Requirements 6.6**

### Property 23: Custom helper registration and invocation
*For any* custom helper function registered with the Framework, the helper should be callable and return the expected result.
**Validates: Requirements 7.3**

### Property 24: Service registration enables resolution
*For any* service registered in the Service Container, subsequent calls to resolve that service should succeed.
**Validates: Requirements 8.1**

### Property 25: Service lazy loading
*For any* registered service, the service factory should not be invoked until the first call to resolve that service.
**Validates: Requirements 8.2**

### Property 26: Service singleton behavior
*For any* service resolved from the Service Container, multiple resolution calls should return the same shared instance.
**Validates: Requirements 8.3**

### Property 27: Service dependency resolution
*For any* service with dependencies on other services, resolving the service should automatically resolve and inject all dependencies.
**Validates: Requirements 8.4**

### Property 28: Input parsing correctness
*For any* HTTP request with GET parameters, POST data, cookies, or file uploads, the InputHandler should correctly parse and provide access to all input values.
**Validates: Requirements 9.1, 9.2, 9.3, 9.4**

### Property 29: XSS filtering escapes HTML
*For any* user input containing HTML special characters (<, >, &, ", '), when XSS filtering is enabled, the output should contain escaped versions of these characters.
**Validates: Requirements 9.5**

### Property 30: CSRF token generation and validation
*For any* session with CSRF protection enabled, a unique token should be generated, and subsequent validation should succeed only with the correct token.
**Validates: Requirements 9.6**

### Property 31: Input sanitization removes dangerous characters
*For any* input containing potentially dangerous characters, applying sanitization should remove or escape those characters according to configured rules.
**Validates: Requirements 9.8**

### Property 32: Session ID uniqueness
*For any* multiple session start operations, each should generate a unique session identifier.
**Validates: Requirements 10.1**

### Property 33: File session storage persistence
*For any* session data with file-based storage, the data should be written to a file in the configured directory.
**Validates: Requirements 10.2**

### Property 34: Database session storage persistence
*For any* session data with database-based storage, the data should be written to the configured database table.
**Validates: Requirements 10.3**

### Property 35: Session data round-trip
*For any* session data written to storage, reading the session data back should return the same values.
**Validates: Requirements 10.4, 10.5**

### Property 36: Session expiration cleanup
*For any* session that exceeds the configured timeout, the Session Manager should delete the session data and invalidate the session identifier.
**Validates: Requirements 10.6**

### Property 37: Exception handling invokes error handler
*For any* exception thrown during request processing, the Framework should catch it and invoke the error handler.
**Validates: Requirements 11.1**

### Property 38: Custom error pages are used
*For any* HTTP status code with a configured custom error page, the Framework should render that custom page when that status occurs.
**Validates: Requirements 11.4**

### Property 39: Errors are always logged
*For any* error that occurs during request processing, an entry should be written to the log regardless of environment.
**Validates: Requirements 11.5**

### Property 40: Log messages include required fields
*For any* log message written, the output should include a timestamp, log level, and the message content.
**Validates: Requirements 12.1**

### Property 41: Log level filtering
*For any* configured log level, only messages at or above that level should be written to the log output.
**Validates: Requirements 12.2**

### Property 42: File logging appends messages
*For any* log message when file logging is enabled, the message should be appended to the configured log file.
**Validates: Requirements 12.3**

### Property 43: Custom logger routing
*For any* custom logger registered with the Logging System, log messages should be routed to that custom implementation.
**Validates: Requirements 12.5**

### Property 44: File size validation
*For any* uploaded file, if the file size exceeds the configured maximum limit, validation should fail with an appropriate error.
**Validates: Requirements 13.1**

### Property 45: MIME type validation
*For any* uploaded file when MIME type restrictions are configured, files with disallowed MIME types should fail validation.
**Validates: Requirements 13.2**

### Property 46: Valid uploads can be moved
*For any* uploaded file that passes validation, the move operation should successfully relocate the file to the specified permanent location.
**Validates: Requirements 13.3**

### Property 47: Safe filename generation
*For any* uploaded filename including directory traversal attempts (../, ..\), the sanitized filename should not contain directory separators or traversal sequences.
**Validates: Requirements 13.4**

### Property 48: Validation failure provides error details
*For any* file upload validation failure, the validation result should include a descriptive error message explaining why validation failed.
**Validates: Requirements 13.5**

## Error Handling

### Exception Hierarchy

The framework defines a hierarchy of exceptions for different error scenarios:

```cpp
class FrameworkException : public std::exception {
public:
    FrameworkException(const std::string& message, int statusCode = 500);
    const char* what() const noexcept override;
    int statusCode() const;
private:
    std::string _message;
    int _statusCode;
};

class NotFoundException : public FrameworkException {
public:
    NotFoundException(const std::string& message) 
        : FrameworkException(message, 404) {}
};

class ValidationException : public FrameworkException {
public:
    ValidationException(const std::string& message) 
        : FrameworkException(message, 422) {}
};

class UnauthorizedException : public FrameworkException {
public:
    UnauthorizedException(const std::string& message) 
        : FrameworkException(message, 401) {}
};

class ForbiddenException : public FrameworkException {
public:
    ForbiddenException(const std::string& message) 
        : FrameworkException(message, 403) {}
};
```

### Error Response Format

In development mode:
```json
{
    "error": {
        "message": "Route not found: /invalid/path",
        "status": 404,
        "type": "NotFoundException",
        "file": "Router.cpp",
        "line": 145,
        "trace": [
            "Router::match() at Router.cpp:145",
            "FrontController::handleRequest() at FrontController.cpp:67"
        ]
    }
}
```

In production mode:
```json
{
    "error": {
        "message": "The requested resource was not found",
        "status": 404
    }
}
```

## Testing Strategy

The framework will employ a dual testing approach combining unit tests and property-based tests to ensure comprehensive correctness validation.

### Unit Testing

Unit tests will be written using **Google Test (gtest)** framework for C++. Unit tests will focus on:

- Specific examples demonstrating correct behavior
- Edge cases (empty inputs, null values, boundary conditions)
- Error conditions and exception handling
- Integration points between components

Example unit test structure:
```cpp
TEST(RouterTest, StaticRouteExactMatch) {
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    
    auto match = router.match("GET", "/users");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "UserController");
    EXPECT_EQ(match.action, "index");
}

TEST(RouterTest, StaticRouteNoPartialMatch) {
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    
    auto match = router.match("GET", "/users/123");
    EXPECT_FALSE(match.matched);
}
```

### Property-Based Testing

Property-based tests will be written using **RapidCheck** library for C++. Each property-based test will:

- Run a minimum of **100 iterations** with randomly generated inputs
- Be tagged with a comment explicitly referencing the correctness property from this design document
- Use the format: `// Feature: poco-web-framework, Property N: <property text>`
- Verify universal properties that should hold across all valid inputs

Example property-based test structure:
```cpp
// Feature: poco-web-framework, Property 4: Route parameter extraction round-trip
TEST(RouterPropertyTest, ParameterExtractionRoundTrip) {
    rc::check("extracted parameters match original values", [](
        const std::string& paramName,
        const std::string& paramValue
    ) {
        Router router;
        std::string pattern = "/users/:" + paramName;
        router.addRoute("GET", pattern, "UserController", "show");
        
        std::string url = "/users/" + paramValue;
        auto match = router.match("GET", url);
        
        RC_ASSERT(match.matched);
        RC_ASSERT(match.params[paramName] == paramValue);
    });
}
```

### Test Organization

Tests will be organized by component:
- `tests/router_test.cpp` - Router unit and property tests
- `tests/controller_test.cpp` - Controller unit and property tests
- `tests/view_engine_test.cpp` - View Engine unit and property tests
- `tests/model_test.cpp` - Model and Query Builder unit and property tests
- `tests/config_test.cpp` - Configuration management unit and property tests
- `tests/session_test.cpp` - Session management unit and property tests
- `tests/security_test.cpp` - Input handling and security unit and property tests
- `tests/file_upload_test.cpp` - File upload unit and property tests

### Integration Testing

Integration tests will verify end-to-end request processing:
- Full request lifecycle from HTTP request to response
- Database operations with real database connections
- Session persistence across requests
- File upload and storage operations

### Test Requirements

- Each correctness property MUST be implemented by a SINGLE property-based test
- Each property-based test MUST be tagged with the property number and text
- Property-based tests MUST run at least 100 iterations
- Unit tests and property tests are complementary and both MUST be included
- Tests MUST be written after implementing the corresponding functionality

## Implementation Notes

### Dependencies

The framework requires the following libraries:

1. **Poco C++ Libraries** (Foundation, Net, Util, JSON, XML)
   - HTTP server functionality
   - JSON parsing
   - Utilities and data structures

2. **yaml-cpp** - YAML configuration file parsing

3. **cpptoml** - TOML configuration file parsing

4. **Google Test (gtest)** - Unit testing framework

5. **RapidCheck** - Property-based testing library

6. **Database drivers** (optional, based on usage):
   - Poco::Data::MySQL
   - Poco::Data::PostgreSQL
   - Poco::Data::SQLite

### Build System

The framework will use **CMake** as the build system with the following structure:

```
CMakeLists.txt
src/
  CMakeLists.txt
  core/
  routing/
  controllers/
  views/
  models/
  config/
  security/
  session/
  logging/
tests/
  CMakeLists.txt
  router_test.cpp
  controller_test.cpp
  ...
examples/
  basic_app/
  rest_api/
```

### Performance Considerations

1. **Template Caching**: Compiled templates should be cached in memory to avoid repeated file I/O and parsing
2. **Connection Pooling**: Database connections should be pooled and reused across requests
3. **Session Storage**: File-based sessions are simpler but database sessions scale better for high-traffic applications
4. **Routing**: Route matching should use compiled regex patterns for efficiency
5. **Logging**: Asynchronous logging should be considered for high-throughput scenarios

### Security Considerations

1. **SQL Injection**: Always use parameterized queries via Query Builder
2. **XSS**: Enable XSS filtering by default, allow opt-out for trusted content
3. **CSRF**: Enable CSRF protection for all state-changing operations (POST, PUT, DELETE)
4. **File Uploads**: Validate MIME types, file sizes, and sanitize filenames
5. **Session Security**: Use secure, httpOnly cookies for session identifiers
6. **Configuration**: Never commit sensitive configuration (passwords, API keys) to version control

### Extensibility Points

The framework provides several extension points:

1. **Custom Controllers**: Extend `BaseController` to create application controllers
2. **Custom Models**: Extend `BaseModel` to create domain models
3. **Custom Session Storage**: Implement `SessionStorage` interface for custom backends
4. **Custom Loggers**: Implement custom logging backends
5. **Custom Error Handlers**: Register custom error pages and handlers
6. **Custom Helpers**: Register application-specific helper functions
7. **Middleware**: (Future enhancement) Add middleware pipeline for request/response processing

## Deployment Considerations

### Configuration Management

- Use environment variables to specify which environment config to load
- Keep sensitive data (passwords, API keys) in environment-specific configs
- Use `.gitignore` to exclude environment configs from version control

### Directory Structure

```
/app
  /controllers
  /models
  /views
    /layouts
    /partials
  /config
    app.yaml
    app.development.yaml
    app.production.yaml
  /storage
    /logs
    /sessions
    /uploads
  /public
    /css
    /js
    /images
  main.cpp
```

### Production Deployment

1. **Compile with optimizations**: Use `-O3` flag for production builds
2. **Disable debug mode**: Set `app.debug = false` in production config
3. **Configure logging**: Use appropriate log levels (INFO or WARNING in production)
4. **Session storage**: Consider database-based sessions for multi-server deployments
5. **Reverse proxy**: Deploy behind nginx or Apache for SSL termination and load balancing
6. **Process management**: Use systemd or supervisor to manage the application process

## Future Enhancements

Potential future additions to the framework:

1. **Middleware Pipeline**: Add support for middleware components that can process requests/responses
2. **Database Migrations**: Add migration system for database schema management
3. **ORM Relationships**: Enhance Active Record with has-many, belongs-to relationships
4. **Validation Library**: Add comprehensive input validation with rules
5. **Authentication System**: Built-in user authentication and authorization
6. **Caching Layer**: Add support for Redis/Memcached caching
7. **WebSocket Support**: Add WebSocket support for real-time features
8. **CLI Tool**: Command-line tool for generating controllers, models, migrations
9. **API Documentation**: Auto-generate API documentation from route definitions
10. **Internationalization**: Add i18n support for multi-language applications
