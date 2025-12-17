# Poco Web Framework - API Documentation

## Table of Contents

1. [Introduction](#introduction)
2. [Getting Started](#getting-started)
3. [Core Components](#core-components)
   - [Application](#application)
   - [FrontController](#frontcontroller)
   - [Router](#router)
4. [Controllers](#controllers)
   - [BaseController](#basecontroller)
   - [Request & Response](#request--response)
5. [Views](#views)
   - [ViewEngine](#viewengine)
   - [Template Syntax](#template-syntax)
6. [Models & Database](#models--database)
   - [DatabaseConnection](#databaseconnection)
   - [QueryBuilder](#querybuilder)
   - [BaseModel](#basemodel)
7. [Configuration](#configuration)
   - [ConfigLoader](#configloader)
8. [Services](#services)
   - [ServiceContainer](#servicecontainer)
9. [Security](#security)
   - [InputHandler](#inputhandler)
   - [XSSFilter](#xssfilter)
   - [CSRFProtection](#csrfprotection)
10. [Session Management](#session-management)
    - [SessionManager](#sessionmanager)
    - [SessionStorage](#sessionstorage)
11. [Error Handling](#error-handling)
    - [ErrorHandler](#errorhandler)
    - [FrameworkException](#frameworkexception)
12. [Logging](#logging)
    - [Logger](#logger)
13. [File Uploads](#file-uploads)
    - [FileUploadHandler](#fileuploadhandler)
14. [Helpers](#helpers)
    - [HelperRegistry](#helperregistry)

---

## Introduction

The Poco Web Framework is a modern C++ web application framework built on top of the Poco C++ Libraries.
It provides a complete MVC architecture with routing, templating, ORM-like database access, session management, and comprehensive security features.

This documentation covers all public classes, methods, and their usage patterns.

## Getting Started

### Basic Application Setup

```cpp
#include "Application.h"
#include "Router.h"
#include "controllers/HomeController.h"

int main() {
    // Create application instance
    Application app;
    
    // Load configuration
    app.loadConfig("config/app.yaml", "development");
    
    // Register routes
    auto router = app.getRouter();
    router->addRoute("GET", "/", "HomeController", "index");
    router->addRoute("GET", "/about", "HomeController", "about");
    
    // Start server
    app.start();
    
    return 0;
}
```

---

## Core Components

### Application

The `Application` class is the main entry point for bootstrapping and running your web application.

#### Class Definition

```cpp
class Application {
public:
    Application();
    ~Application();
    
    void loadConfig(const std::string& configPath, const std::string& environment = "");
    void start();
    void stop();
    
    std::shared_ptr<Router> getRouter();
    std::shared_ptr<ServiceContainer> getContainer();
};
```

#### Methods

##### `loadConfig(configPath, environment)`

Loads application configuration from the specified file.

**Parameters:**
- `configPath` (string): Path to the base configuration file
- `environment` (string, optional): Environment name (e.g., "development", "production")

**Example:**
```cpp
app.loadConfig("config/app.yaml", "development");
```

##### `start()`

Starts the HTTP server and begins listening for requests.

**Example:**
```cpp
app.start();  // Blocks until server is stopped
```

##### `stop()`

Stops the HTTP server gracefully.

**Example:**
```cpp
app.stop();
```

##### `getRouter()`

Returns the application's router instance for route registration.

**Returns:** `std::shared_ptr<Router>`

**Example:**
```cpp
auto router = app.getRouter();
router->addRoute("GET", "/users", "UserController", "index");
```

##### `getContainer()`

Returns the service container for dependency injection.

**Returns:** `std::shared_ptr<ServiceContainer>`

**Example:**
```cpp
auto container = app.getContainer();
container->registerService<Logger>("logger", []() {
    return std::make_shared<Logger>("logs/app.log");
});
```

---

### FrontController

The `FrontController` is the central request handler that processes all incoming HTTP requests.

#### Class Definition

```cpp
class FrontController : public Poco::Net::HTTPRequestHandler {
public:
    void handleRequest(Poco::Net::HTTPServerRequest& request,
                      Poco::Net::HTTPServerResponse& response) override;
    void setRouter(std::shared_ptr<Router> router);
    void setServiceContainer(std::shared_ptr<ServiceContainer> container);
};
```

**Note:** The FrontController is typically managed by the Application class and doesn't need direct instantiation.

---

### Router

The `Router` class maps URLs to controller actions and extracts route parameters.

#### Class Definition

```cpp
class Router {
public:
    void addRoute(const std::string& method, const std::string& pattern,
                 const std::string& controller, const std::string& action);
    void setDefaultRoute(const std::string& controller, const std::string& action);
    void set404Handler(const std::string& controller, const std::string& action);
    
    RouteMatch match(const std::string& method, const std::string& uri);
};

struct RouteMatch {
    bool matched;
    std::string controller;
    std::string action;
    std::map<std::string, std::string> params;
};
```

#### Methods

##### `addRoute(method, pattern, controller, action)`

Registers a new route with the router.

**Parameters:**
- `method` (string): HTTP method (GET, POST, PUT, DELETE, etc.)
- `pattern` (string): URL pattern with optional parameters (e.g., "/users/:id")
- `controller` (string): Controller class name
- `action` (string): Action method name

**Example:**
```cpp
router->addRoute("GET", "/users", "UserController", "index");
router->addRoute("GET", "/users/:id", "UserController", "show");
router->addRoute("POST", "/users", "UserController", "store");
router->addRoute("PUT", "/users/:id", "UserController", "update");
router->addRoute("DELETE", "/users/:id", "UserController", "destroy");
```

##### `setDefaultRoute(controller, action)`

Sets the default route when no routes match.

**Parameters:**
- `controller` (string): Controller class name
- `action` (string): Action method name

**Example:**
```cpp
router->setDefaultRoute("HomeController", "index");
```

##### `set404Handler(controller, action)`

Sets a custom 404 handler for unmatched routes.

**Parameters:**
- `controller` (string): Controller class name
- `action` (string): Action method name

**Example:**
```cpp
router->set404Handler("ErrorController", "notFound");
```

#### Routing Patterns

**Static Routes:**
```cpp
router->addRoute("GET", "/about", "HomeController", "about");
// Matches: /about
// Does not match: /about/team, /about/
```

**Parameterized Routes:**
```cpp
router->addRoute("GET", "/users/:id", "UserController", "show");
// Matches: /users/123, /users/abc
// Extracts: params["id"] = "123" or "abc"

router->addRoute("GET", "/posts/:year/:month/:slug", "PostController", "show");
// Matches: /posts/2024/12/hello-world
// Extracts: params["year"] = "2024", params["month"] = "12", params["slug"] = "hello-world"
```

**Route Priority:**
Routes are matched in the order they are registered. The first matching route wins.

```cpp
router->addRoute("GET", "/users/new", "UserController", "create");  // More specific
router->addRoute("GET", "/users/:id", "UserController", "show");    // Less specific
// Request to /users/new will match the first route
```

---

## Controllers

### BaseController

The `BaseController` is the base class for all application controllers.

#### Class Definition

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
};
```

#### Methods

##### `input(key, defaultValue)`

Gets input from GET or POST data (POST takes precedence).

**Parameters:**
- `key` (string): Input field name
- `defaultValue` (string, optional): Default value if key not found

**Returns:** string

**Example:**
```cpp
std::string username = input("username", "guest");
```

##### `get(key, defaultValue)`

Gets input from GET parameters (query string).

**Parameters:**
- `key` (string): Parameter name
- `defaultValue` (string, optional): Default value if key not found

**Returns:** string

**Example:**
```cpp
std::string page = get("page", "1");
std::string search = get("q", "");
```

##### `post(key, defaultValue)`

Gets input from POST data.

**Parameters:**
- `key` (string): Field name
- `defaultValue` (string, optional): Default value if key not found

**Returns:** string

**Example:**
```cpp
std::string email = post("email");
std::string password = post("password");
```

##### `render(viewName, data)`

Renders a view template with data.

**Parameters:**
- `viewName` (string): Template name (without extension)
- `data` (ViewData, optional): Map of variable names to values

**Example:**
```cpp
ViewData data;
data["title"] = "Welcome";
data["username"] = "John Doe";
render("home/index", data);
```

##### `json(data)`

Sends a JSON response.

**Parameters:**
- `data` (Poco::JSON::Object): JSON object to send

**Example:**
```cpp
Poco::JSON::Object response;
response.set("success", true);
response.set("message", "User created successfully");
response.set("userId", 123);
json(response);
```

##### `redirect(url, statusCode)`

Redirects to another URL.

**Parameters:**
- `url` (string): Target URL
- `statusCode` (int, optional): HTTP status code (default: 302)

**Example:**
```cpp
redirect("/users");
redirect("/login", 301);  // Permanent redirect
```

##### `session()`

Returns the session object for the current request.

**Returns:** Session&

**Example:**
```cpp
session().set("user_id", 123);
int userId = session().get("user_id").convert<int>();
```

#### Creating Custom Controllers

```cpp
#include "BaseController.h"

class UserController : public BaseController {
public:
    using BaseController::BaseController;
    
    void index() {
        // Get all users from database
        auto users = User::all();
        
        ViewData data;
        data["title"] = "Users List";
        render("users/index", data);
    }
    
    void show(const std::map<std::string, std::string>& params) {
        int id = std::stoi(params.at("id"));
        auto user = User::find(id);
        
        ViewData data;
        data["username"] = user->get("username").toString();
        data["email"] = user->get("email").toString();
        render("users/show", data);
    }
    
    void store() {
        std::string username = post("username");
        std::string email = post("email");
        
        auto user = std::make_shared<User>(_container->resolve<DatabaseConnection>("db"));
        user->set("username", username);
        user->set("email", email);
        user->save();
        
        redirect("/users");
    }
};
```

---

### Request & Response

Wrapper classes for Poco HTTP request and response objects.

#### Request Class

```cpp
class Request {
public:
    Request(Poco::Net::HTTPServerRequest& request);
    
    std::string getMethod() const;
    std::string getURI() const;
    std::string getHeader(const std::string& name) const;
    bool hasHeader(const std::string& name) const;
};
```

#### Response Class

```cpp
class Response {
public:
    Response(Poco::Net::HTTPServerResponse& response);
    
    void setStatus(int code);
    void setHeader(const std::string& name, const std::string& value);
    void setContentType(const std::string& type);
    void send(const std::string& content);
};
```

---

## Views

### ViewEngine

The `ViewEngine` class handles template loading, parsing, and rendering.

#### Class Definition

```cpp
class ViewEngine {
public:
    ViewEngine(const std::string& viewsPath);
    
    std::string render(const std::string& templateName, const ViewData& data);
    void setLayout(const std::string& layoutName);
    void clearCache();
};

using ViewData = std::map<std::string, std::string>;
```

#### Methods

##### `ViewEngine(viewsPath)`

Constructor that sets the views directory path.

**Parameters:**
- `viewsPath` (string): Path to the views directory

**Example:**
```cpp
ViewEngine engine("resources/views");
```

##### `render(templateName, data)`

Renders a template with the provided data.

**Parameters:**
- `templateName` (string): Template name (without extension)
- `data` (ViewData): Map of variable names to values

**Returns:** string (rendered HTML)

**Example:**
```cpp
ViewData data;
data["title"] = "Home Page";
data["content"] = "Welcome to our site!";
std::string html = engine.render("home", data);
```

##### `setLayout(layoutName)`

Sets a default layout for all templates.

**Parameters:**
- `layoutName` (string): Layout template name

**Example:**
```cpp
engine.setLayout("layouts/main");
```

##### `clearCache()`

Clears the template cache (useful in development).

**Example:**
```cpp
engine.clearCache();
```

---

### Template Syntax

#### Variable Interpolation

Use double curly braces to output variables:

```html
<h1>{{ title }}</h1>
<p>Welcome, {{ username }}!</p>
```

#### Partial Views

Include partial templates using the `include` directive:

```html
{% include "partials/header" %}

<main>
    <h1>{{ title }}</h1>
    <p>{{ content }}</p>
</main>

{% include "partials/footer" %}
```

**Partial file:** `views/partials/header.html`
```html
<header>
    <nav>
        <a href="/">Home</a>
        <a href="/about">About</a>
    </nav>
</header>
```

#### Layouts

Extend a layout template and define content blocks:

**Layout file:** `views/layouts/main.html`
```html
<!DOCTYPE html>
<html>
<head>
    <title>{{ title }}</title>
</head>
<body>
    {% block content %}{% endblock %}
</body>
</html>
```

**Page template:** `views/home/index.html`
```html
{% extends "layouts/main" %}

{% block content %}
<h1>Welcome Home</h1>
<p>This is the home page content.</p>
{% endblock %}
```

---

## Models & Database

### DatabaseConnection

The `DatabaseConnection` class manages database connectivity and connection pooling.

#### Class Definition

```cpp
class DatabaseConnection {
public:
    DatabaseConnection(const std::string& connectionString);
    
    Poco::Data::Session& getSession();
    void execute(const std::string& sql);
    
    template<typename T>
    std::vector<T> query(const std::string& sql);
};
```

#### Methods

##### `DatabaseConnection(connectionString)`

Constructor that establishes a database connection.

**Parameters:**
- `connectionString` (string): Database connection string

**Example:**
```cpp
DatabaseConnection db("mysql://host=localhost;user=root;password=secret;db=myapp");
```

##### `getSession()`

Returns the Poco Data Session for direct database access.

**Returns:** Poco::Data::Session&

**Example:**
```cpp
auto& session = db.getSession();
session << "SELECT * FROM users", Poco::Data::Keywords::into(results);
```

---

### QueryBuilder

The `QueryBuilder` provides a fluent interface for constructing SQL queries.

#### Class Definition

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
};
```

#### Usage Examples

**SELECT Queries:**
```cpp
QueryBuilder qb(db);

// Simple select
auto users = qb.table("users").select({"id", "name", "email"}).get();

// With WHERE clause
auto user = qb.table("users")
              .where("id", "=", 123)
              .first();

// Multiple conditions
auto results = qb.table("posts")
                 .where("status", "=", "published")
                 .where("author_id", "=", 5)
                 .orderBy("created_at", "DESC")
                 .limit(10)
                 .get();

// Pagination
auto page2 = qb.table("users")
               .orderBy("name", "ASC")
               .limit(20)
               .offset(20)
               .get();
```

**INSERT Queries:**
```cpp
QueryBuilder qb(db);

std::map<std::string, Poco::Dynamic::Var> data;
data["name"] = "John Doe";
data["email"] = "john@example.com";
data["created_at"] = "2024-12-16 10:00:00";

int newId = qb.table("users").insert(data);
```

**UPDATE Queries:**
```cpp
QueryBuilder qb(db);

std::map<std::string, Poco::Dynamic::Var> data;
data["name"] = "Jane Doe";
data["updated_at"] = "2024-12-16 11:00:00";

int affected = qb.table("users")
                 .where("id", "=", 123)
                 .update(data);
```

**DELETE Queries:**
```cpp
QueryBuilder qb(db);

int deleted = qb.table("users")
                .where("status", "=", "inactive")
                .remove();
```

---

### BaseModel

The `BaseModel` class provides Active Record pattern for database operations.

#### Class Definition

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
};
```

#### Creating Custom Models

```cpp
#include "BaseModel.h"

class User : public BaseModel {
public:
    using BaseModel::BaseModel;
    
protected:
    std::string tableName() const override {
        return "users";
    }
    
    std::string primaryKey() const override {
        return "id";
    }
};
```

#### Usage Examples

**Creating and Saving:**
```cpp
auto user = std::make_shared<User>(db);
user->set("name", "John Doe");
user->set("email", "john@example.com");
user->set("password", hashedPassword);
user->save();  // INSERT

int userId = user->get("id").convert<int>();
```

**Finding by ID:**
```cpp
auto user = User::find(123);
if (user) {
    std::string name = user->get("name").toString();
    std::string email = user->get("email").toString();
}
```

**Updating:**
```cpp
auto user = User::find(123);
user->set("email", "newemail@example.com");
user->save();  // UPDATE
```

**Deleting:**
```cpp
auto user = User::find(123);
user->remove();  // DELETE
```

**Getting All Records:**
```cpp
auto users = User::all();
for (auto& user : users) {
    std::cout << user->get("name").toString() << std::endl;
}
```

---

## Configuration

### ConfigLoader

The `ConfigLoader` is a singleton class that manages application configuration.

#### Class Definition

```cpp
class ConfigLoader {
public:
    static ConfigLoader& instance();
    
    void load(const std::string& configPath, const std::string& environment = "");
    
    template<typename T>
    T get(const std::string& key, const T& defaultValue = T()) const;
    
    bool has(const std::string& key) const;
};
```

#### Methods

##### `instance()`

Returns the singleton instance of ConfigLoader.

**Returns:** ConfigLoader&

**Example:**
```cpp
auto& config = ConfigLoader::instance();
```

##### `load(configPath, environment)`

Loads configuration from file(s).

**Parameters:**
- `configPath` (string): Path to base config file
- `environment` (string, optional): Environment name for override config

**Example:**
```cpp
config.load("config/app.yaml", "development");
// Loads: config/app.yaml and config/app.development.yaml
```

##### `get(key, defaultValue)`

Gets a configuration value using dot notation.

**Parameters:**
- `key` (string): Configuration key in dot notation
- `defaultValue` (T, optional): Default value if key not found

**Returns:** T (template type)

**Example:**
```cpp
std::string dbHost = config.get<std::string>("database.host", "localhost");
int dbPort = config.get<int>("database.port", 3306);
bool debug = config.get<bool>("app.debug", false);
```

##### `has(key)`

Checks if a configuration key exists.

**Parameters:**
- `key` (string): Configuration key in dot notation

**Returns:** bool

**Example:**
```cpp
if (config.has("cache.redis.host")) {
    // Redis is configured
}
```

#### Configuration File Formats

**YAML (config/app.yaml):**
```yaml
app:
  name: "My Application"
  debug: true

database:
  host: "localhost"
  port: 3306
  name: "myapp"
```

**JSON (config/app.json):**
```json
{
  "app": {
    "name": "My Application",
    "debug": true
  },
  "database": {
    "host": "localhost",
    "port": 3306,
    "name": "myapp"
  }
}
```

**TOML (config/app.toml):**
```toml
[app]
name = "My Application"
debug = true

[database]
host = "localhost"
port = 3306
name = "myapp"
```

#### Environment-Specific Configuration

Create environment-specific files that override base configuration:

- `config/app.yaml` - Base configuration
- `config/app.development.yaml` - Development overrides
- `config/app.production.yaml` - Production overrides

**Example:**

`config/app.yaml`:
```yaml
app:
  name: "My App"
  debug: false

database:
  host: "localhost"
  port: 3306
```

`config/app.development.yaml`:
```yaml
app:
  debug: true

database:
  host: "localhost"
  name: "myapp_dev"
```

When loaded with environment "development", the final configuration will be:
```yaml
app:
  name: "My App"
  debug: true  # Overridden

database:
  host: "localhost"
  port: 3306
  name: "myapp_dev"  # Added
```

---

## Services

### ServiceContainer

The `ServiceContainer` manages dependency injection with lazy loading.

#### Class Definition

```cpp
class ServiceContainer {
public:
    template<typename T>
    void registerService(const std::string& name,
                        std::function<std::shared_ptr<T>()> factory);
    
    template<typename T>
    std::shared_ptr<T> resolve(const std::string& name);
    
    bool has(const std::string& name) const;
};
```

#### Methods

##### `registerService(name, factory)`

Registers a service with a factory function.

**Parameters:**
- `name` (string): Service identifier
- `factory` (function): Factory function that creates the service instance

**Example:**
```cpp
container->registerService<DatabaseConnection>("db", []() {
    return std::make_shared<DatabaseConnection>("mysql://localhost/myapp");
});

container->registerService<Logger>("logger", []() {
    return std::make_shared<Logger>("logs/app.log", LogLevel::INFO);
});

container->registerService<ViewEngine>("view", []() {
    return std::make_shared<ViewEngine>("resources/views");
});
```

##### `resolve(name)`

Resolves and returns a service instance (lazy-loaded on first call).

**Parameters:**
- `name` (string): Service identifier

**Returns:** std::shared_ptr<T>

**Example:**
```cpp
auto db = container->resolve<DatabaseConnection>("db");
auto logger = container->resolve<Logger>("logger");
auto view = container->resolve<ViewEngine>("view");
```

##### `has(name)`

Checks if a service is registered.

**Parameters:**
- `name` (string): Service identifier

**Returns:** bool

**Example:**
```cpp
if (container->has("cache")) {
    auto cache = container->resolve<CacheService>("cache");
}
```

#### Service Dependencies

Services can depend on other services:

```cpp
container->registerService<DatabaseConnection>("db", []() {
    auto& config = ConfigLoader::instance();
    std::string connStr = config.get<std::string>("database.connection");
    return std::make_shared<DatabaseConnection>(connStr);
});

container->registerService<UserRepository>("userRepo", [container]() {
    auto db = container->resolve<DatabaseConnection>("db");
    return std::make_shared<UserRepository>(db);
});
```

---

## Security

### InputHandler

The `InputHandler` class provides secure access to request input data.

#### Class Definition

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
};

struct UploadedFile {
    std::string name;
    std::string tmpPath;
    std::string mimeType;
    size_t size;
};
```

#### Usage Examples

**Accessing Input:**
```cpp
InputHandler input(request);

// GET parameters
std::string search = input.get("q");
std::string page = input.get("page", "1");

// POST data
std::string username = input.post("username");
std::string password = input.post("password");

// Cookies
std::string sessionId = input.cookie("session_id");

// File uploads
UploadedFile avatar = input.file("avatar");
if (!avatar.name.empty()) {
    std::cout << "Uploaded: " << avatar.name << std::endl;
    std::cout << "Size: " << avatar.size << " bytes" << std::endl;
    std::cout << "Type: " << avatar.mimeType << std::endl;
}
```

**Sanitizing Input:**
```cpp
std::string userInput = input.post("comment");
std::string safe = input.sanitize(userInput);
// HTML special characters are escaped
```

**CSRF Validation:**
```cpp
std::string token = input.post("csrf_token");
if (!input.validateCSRF(token)) {
    throw ForbiddenException("Invalid CSRF token");
}
```

---

### XSSFilter

The `XSSFilter` class provides XSS protection by escaping HTML.

#### Class Definition

```cpp
class XSSFilter {
public:
    static std::string escape(const std::string& input);
    static std::string clean(const std::string& input);
};
```

#### Methods

##### `escape(input)`

Escapes HTML special characters.

**Parameters:**
- `input` (string): Input string

**Returns:** string (escaped)

**Example:**
```cpp
std::string userInput = "<script>alert('XSS')</script>";
std::string safe = XSSFilter::escape(userInput);
// Result: "&lt;script&gt;alert('XSS')&lt;/script&gt;"
```

**Character Escaping:**
- `<` → `&lt;`
- `>` → `&gt;`
- `&` → `&amp;`
- `"` → `&quot;`
- `'` → `&#39;`

##### `clean(input)`

Removes dangerous HTML tags and attributes.

**Parameters:**
- `input` (string): Input string

**Returns:** string (cleaned)

**Example:**
```cpp
std::string html = "<p>Hello</p><script>alert('XSS')</script>";
std::string clean = XSSFilter::clean(html);
// Result: "<p>Hello</p>"
```

---

### CSRFProtection

The `CSRFProtection` class provides CSRF token generation and validation.

#### Class Definition

```cpp
class CSRFProtection {
public:
    CSRFProtection(std::shared_ptr<SessionManager> session);
    
    std::string generateToken();
    bool validateToken(const std::string& token);
};
```

#### Methods

##### `generateToken()`

Generates a new CSRF token and stores it in the session.

**Returns:** string (token)

**Example:**
```cpp
CSRFProtection csrf(sessionManager);
std::string token = csrf.generateToken();

// In your view:
// <input type="hidden" name="csrf_token" value="{{ csrf_token }}">
```

##### `validateToken(token)`

Validates a CSRF token against the session.

**Parameters:**
- `token` (string): Token to validate

**Returns:** bool

**Example:**
```cpp
std::string token = input.post("csrf_token");
if (!csrf.validateToken(token)) {
    throw ForbiddenException("Invalid CSRF token");
}

// Process the form...
```

#### Usage in Forms

**Controller (generating form):**
```cpp
void UserController::create() {
    CSRFProtection csrf(sessionManager);
    
    ViewData data;
    data["csrf_token"] = csrf.generateToken();
    render("users/create", data);
}
```

**View (users/create.html):**
```html
<form method="POST" action="/users">
    <input type="hidden" name="csrf_token" value="{{ csrf_token }}">
    
    <input type="text" name="username" required>
    <input type="email" name="email" required>
    <button type="submit">Create User</button>
</form>
```

**Controller (processing form):**
```cpp
void UserController::store() {
    CSRFProtection csrf(sessionManager);
    std::string token = post("csrf_token");
    
    if (!csrf.validateToken(token)) {
        throw ForbiddenException("Invalid CSRF token");
    }
    
    // Process form data...
}
```

---

## Session Management

### SessionManager

The `SessionManager` class handles user session storage and retrieval.

#### Class Definition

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
};
```

#### Methods

##### `start()`

Starts a new session and returns the session ID.

**Returns:** string (session ID)

**Example:**
```cpp
std::string sessionId = sessionManager->start();
// Set session ID as cookie in response
```

##### `destroy(sessionId)`

Destroys a session and removes all data.

**Parameters:**
- `sessionId` (string): Session identifier

**Example:**
```cpp
sessionManager->destroy(sessionId);
```

##### `set(sessionId, key, value)`

Sets a session value.

**Parameters:**
- `sessionId` (string): Session identifier
- `key` (string): Data key
- `value` (Poco::Dynamic::Var): Value to store

**Example:**
```cpp
sessionManager->set(sessionId, "user_id", 123);
sessionManager->set(sessionId, "username", "john_doe");
sessionManager->set(sessionId, "is_admin", true);
```

##### `get(sessionId, key)`

Gets a session value.

**Parameters:**
- `sessionId` (string): Session identifier
- `key` (string): Data key

**Returns:** Poco::Dynamic::Var

**Example:**
```cpp
auto userId = sessionManager->get(sessionId, "user_id");
if (!userId.isEmpty()) {
    int id = userId.convert<int>();
}
```

##### `has(sessionId, key)`

Checks if a session key exists.

**Parameters:**
- `sessionId` (string): Session identifier
- `key` (string): Data key

**Returns:** bool

**Example:**
```cpp
if (sessionManager->has(sessionId, "user_id")) {
    // User is logged in
}
```

---

### SessionStorage

The `SessionStorage` interface defines session persistence backends.

#### Interface Definition

```cpp
class SessionStorage {
public:
    virtual ~SessionStorage() = default;
    virtual void save(const std::string& id, const std::string& data) = 0;
    virtual std::string load(const std::string& id) = 0;
    virtual void remove(const std::string& id) = 0;
};
```

#### FileSessionStorage

File-based session storage implementation.

```cpp
class FileSessionStorage : public SessionStorage {
public:
    FileSessionStorage(const std::string& storagePath);
    
    void save(const std::string& id, const std::string& data) override;
    std::string load(const std::string& id) override;
    void remove(const std::string& id) override;
};
```

**Example:**
```cpp
auto storage = std::make_shared<FileSessionStorage>("storage/sessions");
auto sessionManager = std::make_shared<SessionManager>(storage);
```

#### DatabaseSessionStorage

Database-based session storage implementation.

```cpp
class DatabaseSessionStorage : public SessionStorage {
public:
    DatabaseSessionStorage(std::shared_ptr<DatabaseConnection> db);
    
    void save(const std::string& id, const std::string& data) override;
    std::string load(const std::string& id) override;
    void remove(const std::string& id) override;
};
```

**Example:**
```cpp
auto storage = std::make_shared<DatabaseSessionStorage>(db);
auto sessionManager = std::make_shared<SessionManager>(storage);
```

**Database Schema:**
```sql
CREATE TABLE sessions (
    id VARCHAR(255) PRIMARY KEY,
    data TEXT,
    last_activity TIMESTAMP,
    INDEX idx_last_activity (last_activity)
);
```

---

## Error Handling

### ErrorHandler

The `ErrorHandler` class manages exception handling and error page rendering.

#### Class Definition

```cpp
class ErrorHandler {
public:
    ErrorHandler(const std::string& environment);
    
    void handleException(const std::exception& e,
                        Poco::Net::HTTPServerResponse& response);
    void setCustomErrorPage(int statusCode, const std::string& templatePath);
};
```

#### Methods

##### `ErrorHandler(environment)`

Constructor that sets the environment mode.

**Parameters:**
- `environment` (string): "development" or "production"

**Example:**
```cpp
ErrorHandler handler("development");
```

##### `handleException(exception, response)`

Handles an exception and sends appropriate error response.

**Parameters:**
- `exception` (std::exception&): The exception to handle
- `response` (HTTPServerResponse&): Response object

**Example:**
```cpp
try {
    // Process request...
} catch (const std::exception& e) {
    errorHandler->handleException(e, response);
}
```

##### `setCustomErrorPage(statusCode, templatePath)`

Sets a custom error page template for a status code.

**Parameters:**
- `statusCode` (int): HTTP status code
- `templatePath` (string): Path to error template

**Example:**
```cpp
errorHandler->setCustomErrorPage(404, "errors/404");
errorHandler->setCustomErrorPage(500, "errors/500");
```

---

### FrameworkException

Base exception class for framework errors.

#### Class Hierarchy

```cpp
class FrameworkException : public std::exception {
public:
    FrameworkException(const std::string& message, int statusCode = 500);
    const char* what() const noexcept override;
    int statusCode() const;
};

class NotFoundException : public FrameworkException {
public:
    NotFoundException(const std::string& message);
};

class ValidationException : public FrameworkException {
public:
    ValidationException(const std::string& message);
};

class UnauthorizedException : public FrameworkException {
public:
    UnauthorizedException(const std::string& message);
};

class ForbiddenException : public FrameworkException {
public:
    ForbiddenException(const std::string& message);
};
```

#### Usage Examples

```cpp
// 404 Not Found
if (!user) {
    throw NotFoundException("User not found");
}

// 422 Validation Error
if (email.empty()) {
    throw ValidationException("Email is required");
}

// 401 Unauthorized
if (!isAuthenticated) {
    throw UnauthorizedException("Authentication required");
}

// 403 Forbidden
if (!hasPermission) {
    throw ForbiddenException("You don't have permission to access this resource");
}

// 500 Internal Server Error
throw FrameworkException("Database connection failed", 500);
```

---

## Logging

### Logger

The `Logger` class provides structured logging with multiple levels.

#### Class Definition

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
};
```

#### Methods

##### `Logger(logPath, minLevel)`

Constructor that creates a logger instance.

**Parameters:**
- `logPath` (string): Path to log file
- `minLevel` (LogLevel, optional): Minimum log level (default: INFO)

**Example:**
```cpp
Logger logger("logs/app.log", LogLevel::DEBUG);
```

##### `debug(message)`, `info(message)`, `warning(message)`, `error(message)`, `critical(message)`

Logs a message at the specified level.

**Parameters:**
- `message` (string): Log message

**Example:**
```cpp
logger.debug("Debugging information");
logger.info("User logged in: john_doe");
logger.warning("High memory usage detected");
logger.error("Failed to connect to database");
logger.critical("System is shutting down");
```

##### `setLevel(level)`

Sets the minimum log level.

**Parameters:**
- `level` (LogLevel): Minimum level to log

**Example:**
```cpp
logger.setLevel(LogLevel::WARNING);  // Only WARNING, ERROR, CRITICAL
```

#### Log Output Format

```
[2024-12-16 10:30:45] [INFO] User logged in: john_doe
[2024-12-16 10:31:12] [ERROR] Failed to connect to database: Connection refused
[2024-12-16 10:31:15] [CRITICAL] System is shutting down
```

#### Usage in Application

```cpp
// Register logger as a service
container->registerService<Logger>("logger", []() {
    auto& config = ConfigLoader::instance();
    std::string logPath = config.get<std::string>("logging.path", "logs/app.log");
    std::string levelStr = config.get<std::string>("logging.level", "info");
    
    LogLevel level = LogLevel::INFO;
    if (levelStr == "debug") level = LogLevel::DEBUG;
    else if (levelStr == "warning") level = LogLevel::WARNING;
    else if (levelStr == "error") level = LogLevel::ERROR;
    else if (levelStr == "critical") level = LogLevel::CRITICAL;
    
    return std::make_shared<Logger>(logPath, level);
});

// Use in controllers
auto logger = _container->resolve<Logger>("logger");
logger->info("Processing user request");
```

---

## File Uploads

### FileUploadHandler

The `FileUploadHandler` class manages file upload validation and storage.

#### Class Definition

```cpp
class FileUploadHandler {
public:
    FileUploadHandler(const std::string& uploadPath);
    
    void setMaxSize(size_t bytes);
    void setAllowedMimeTypes(const std::vector<std::string>& types);
    
    ValidationResult validate(const UploadedFile& file);
    std::string move(const UploadedFile& file, const std::string& destination = "");
};

struct ValidationResult {
    bool valid;
    std::string error;
};
```

#### Methods

##### `FileUploadHandler(uploadPath)`

Constructor that sets the upload directory.

**Parameters:**
- `uploadPath` (string): Path to upload directory

**Example:**
```cpp
FileUploadHandler uploader("storage/uploads");
```

##### `setMaxSize(bytes)`

Sets the maximum allowed file size.

**Parameters:**
- `bytes` (size_t): Maximum size in bytes

**Example:**
```cpp
uploader.setMaxSize(10 * 1024 * 1024);  // 10 MB
```

##### `setAllowedMimeTypes(types)`

Sets allowed MIME types for uploads.

**Parameters:**
- `types` (vector<string>): List of allowed MIME types

**Example:**
```cpp
uploader.setAllowedMimeTypes({
    "image/jpeg",
    "image/png",
    "image/gif"
});
```

##### `validate(file)`

Validates an uploaded file.

**Parameters:**
- `file` (UploadedFile): File to validate

**Returns:** ValidationResult

**Example:**
```cpp
UploadedFile file = input.file("avatar");
ValidationResult result = uploader.validate(file);

if (!result.valid) {
    throw ValidationException(result.error);
}
```

##### `move(file, destination)`

Moves an uploaded file to permanent storage.

**Parameters:**
- `file` (UploadedFile): File to move
- `destination` (string, optional): Destination filename (auto-generated if empty)

**Returns:** string (final file path)

**Example:**
```cpp
std::string path = uploader.move(file);
// Returns: "storage/uploads/abc123_avatar.jpg"

// Or with custom destination:
std::string path = uploader.move(file, "avatars/user_123.jpg");
// Returns: "storage/uploads/avatars/user_123.jpg"
```

#### Complete Upload Example

```cpp
void UserController::uploadAvatar() {
    // Get uploaded file
    UploadedFile avatar = input.file("avatar");
    
    if (avatar.name.empty()) {
        throw ValidationException("No file uploaded");
    }
    
    // Configure uploader
    FileUploadHandler uploader("storage/uploads/avatars");
    uploader.setMaxSize(5 * 1024 * 1024);  // 5 MB
    uploader.setAllowedMimeTypes({
        "image/jpeg",
        "image/png",
        "image/gif"
    });
    
    // Validate
    ValidationResult result = uploader.validate(avatar);
    if (!result.valid) {
        throw ValidationException(result.error);
    }
    
    // Move to permanent storage
    std::string path = uploader.move(avatar);
    
    // Save path to database
    int userId = session().get("user_id").convert<int>();
    auto user = User::find(userId);
    user->set("avatar_path", path);
    user->save();
    
    redirect("/profile");
}
```

---

## Helpers

### HelperRegistry

The `HelperRegistry` class manages custom helper functions.

#### Class Definition

```cpp
class HelperRegistry {
public:
    static HelperRegistry& instance();
    
    void registerHelper(const std::string& name,
                       std::function<std::string(const std::vector<std::string>&)> func);
    
    std::string call(const std::string& name,
                    const std::vector<std::string>& args);
    
    bool has(const std::string& name) const;
};
```

#### Methods

##### `instance()`

Returns the singleton instance.

**Returns:** HelperRegistry&

**Example:**
```cpp
auto& helpers = HelperRegistry::instance();
```

##### `registerHelper(name, func)`

Registers a custom helper function.

**Parameters:**
- `name` (string): Helper name
- `func` (function): Helper function

**Example:**
```cpp
helpers.registerHelper("uppercase", [](const std::vector<std::string>& args) {
    if (args.empty()) return std::string("");
    std::string result = args[0];
    std::transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
});

helpers.registerHelper("formatDate", [](const std::vector<std::string>& args) {
    if (args.empty()) return std::string("");
    // Format date logic...
    return formattedDate;
});

helpers.registerHelper("truncate", [](const std::vector<std::string>& args) {
    if (args.size() < 2) return std::string("");
    std::string text = args[0];
    int length = std::stoi(args[1]);
    if (text.length() > length) {
        return text.substr(0, length) + "...";
    }
    return text;
});
```

##### `call(name, args)`

Calls a registered helper function.

**Parameters:**
- `name` (string): Helper name
- `args` (vector<string>): Arguments to pass

**Returns:** string

**Example:**
```cpp
std::string result = helpers.call("uppercase", {"hello world"});
// Returns: "HELLO WORLD"

std::string truncated = helpers.call("truncate", {"Long text here", "10"});
// Returns: "Long text ..."
```

##### `has(name)`

Checks if a helper is registered.

**Parameters:**
- `name` (string): Helper name

**Returns:** bool

**Example:**
```cpp
if (helpers.has("uppercase")) {
    // Helper exists
}
```

#### Using Helpers in Templates

While the current template engine doesn't have built-in helper syntax, you can prepare data in controllers:

```cpp
void PostController::index() {
    auto posts = Post::all();
    
    ViewData data;
    auto& helpers = HelperRegistry::instance();
    
    for (size_t i = 0; i < posts.size(); i++) {
        std::string title = posts[i]->get("title").toString();
        std::string content = posts[i]->get("content").toString();
        
        data["post_" + std::to_string(i) + "_title"] = title;
        data["post_" + std::to_string(i) + "_excerpt"] = 
            helpers.call("truncate", {content, "200"});
    }
    
    render("posts/index", data);
}
```

---

## Configuration Options Reference

### Application Configuration

```yaml
app:
  name: "My Application"           # Application name
  environment: "development"       # Environment: development, production, testing
  debug: true                      # Enable debug mode (detailed errors)
  timezone: "UTC"                  # Application timezone
```

### Server Configuration

```yaml
server:
  host: "0.0.0.0"                  # Server bind address
  port: 8080                       # Server port
  threads: 4                       # Number of worker threads
  max_queued: 100                  # Maximum queued connections
  timeout: 60                      # Request timeout in seconds
```

### Database Configuration

```yaml
database:
  driver: "mysql"                  # Database driver: mysql, postgresql, sqlite
  host: "localhost"                # Database host
  port: 3306                       # Database port
  database: "myapp"                # Database name
  username: "root"                 # Database username
  password: ""                     # Database password
  charset: "utf8mb4"               # Character set
  pool_size: 10                    # Connection pool size
```

### Session Configuration

```yaml
session:
  driver: "file"                   # Session driver: file, database
  lifetime: 3600                   # Session lifetime in seconds
  path: "./storage/sessions"       # File storage path (for file driver)
  table: "sessions"                # Table name (for database driver)
  cookie_name: "session_id"        # Session cookie name
  cookie_secure: false             # Require HTTPS for cookie
  cookie_httponly: true            # HTTP-only cookie flag
```

### Security Configuration

```yaml
security:
  csrf_protection: true            # Enable CSRF protection
  xss_filtering: true              # Enable XSS filtering
  input_sanitization: true         # Enable input sanitization
  allowed_hosts: []                # List of allowed hosts (empty = all)
```

### Logging Configuration

```yaml
logging:
  level: "info"                    # Log level: debug, info, warning, error, critical
  path: "./storage/logs/app.log"   # Log file path
  rotation: "daily"                # Rotation: daily, weekly, size
  max_size: 10485760              # Max file size in bytes (for size rotation)
  max_files: 10                    # Maximum number of log files to keep
```

### Views Configuration

```yaml
views:
  path: "./resources/views"        # Views directory path
  cache: true                      # Enable template caching
  extension: ".html"               # Template file extension
```

### File Upload Configuration

```yaml
uploads:
  path: "./storage/uploads"        # Upload directory path
  max_size: 10485760              # Maximum file size in bytes (10 MB)
  allowed_types:                   # Allowed MIME types
    - "image/jpeg"
    - "image/png"
    - "image/gif"
    - "application/pdf"
```

---

## Routing Syntax Reference

### Basic Routes

```cpp
// Static route
router->addRoute("GET", "/", "HomeController", "index");
router->addRoute("GET", "/about", "HomeController", "about");
router->addRoute("GET", "/contact", "HomeController", "contact");
```

### Parameterized Routes

```cpp
// Single parameter
router->addRoute("GET", "/users/:id", "UserController", "show");
// Matches: /users/123, /users/abc
// params["id"] = "123" or "abc"

// Multiple parameters
router->addRoute("GET", "/posts/:year/:month/:slug", "PostController", "show");
// Matches: /posts/2024/12/hello-world
// params["year"] = "2024", params["month"] = "12", params["slug"] = "hello-world"

// Mixed static and dynamic
router->addRoute("GET", "/api/v1/users/:id/posts/:postId", "ApiController", "userPost");
// Matches: /api/v1/users/123/posts/456
// params["id"] = "123", params["postId"] = "456"
```

### HTTP Method Routes

```cpp
// RESTful resource routes
router->addRoute("GET", "/users", "UserController", "index");          // List all
router->addRoute("GET", "/users/:id", "UserController", "show");       // Show one
router->addRoute("POST", "/users", "UserController", "store");         // Create
router->addRoute("PUT", "/users/:id", "UserController", "update");     // Update
router->addRoute("DELETE", "/users/:id", "UserController", "destroy"); // Delete
```

### Route Priority

Routes are matched in registration order. More specific routes should be registered first:

```cpp
// CORRECT ORDER
router->addRoute("GET", "/users/new", "UserController", "create");     // Specific
router->addRoute("GET", "/users/:id", "UserController", "show");       // General

// WRONG ORDER (will never match /users/new)
router->addRoute("GET", "/users/:id", "UserController", "show");       // General
router->addRoute("GET", "/users/new", "UserController", "create");     // Specific
```

### Default and 404 Routes

```cpp
// Default route (when no routes match)
router->setDefaultRoute("HomeController", "index");

// Custom 404 handler
router->set404Handler("ErrorController", "notFound");
```

### Route Patterns

**Valid parameter names:**
- Alphanumeric: `:id`, `:userId`, `:post123`
- Underscores: `:user_id`, `:post_slug`

**Invalid patterns:**
- Hyphens in parameter names: `:user-id` (not supported)
- Special characters: `:user@id`, `:post#id` (not supported)

**URL matching:**
- Case-sensitive by default
- No trailing slash matching (configure in router if needed)
- Query strings are ignored during matching

---

## Complete Application Example

Here's a complete example showing how all components work together:

### main.cpp

```cpp
#include "Application.h"
#include "controllers/HomeController.h"
#include "controllers/UserController.h"
#include "models/User.h"

int main() {
    try {
        // Create application
        Application app;
        
        // Load configuration
        app.loadConfig("config/app.yaml", "development");
        
        // Get service container
        auto container = app.getContainer();
        
        // Register services
        container->registerService<DatabaseConnection>("db", []() {
            auto& config = ConfigLoader::instance();
            std::string connStr = config.get<std::string>("database.connection");
            return std::make_shared<DatabaseConnection>(connStr);
        });
```

        
        container->registerService<Logger>("logger", []() {
            auto& config = ConfigLoader::instance();
            std::string logPath = config.get<std::string>("logging.path");
            return std::make_shared<Logger>(logPath, LogLevel::INFO);
        });
        
        container->registerService<ViewEngine>("view", []() {
            auto& config = ConfigLoader::instance();
            std::string viewsPath = config.get<std::string>("views.path");
            return std::make_shared<ViewEngine>(viewsPath);
        });
        
        // Register routes
        auto router = app.getRouter();
        
        // Home routes
        router->addRoute("GET", "/", "HomeController", "index");
        router->addRoute("GET", "/about", "HomeController", "about");
        
        // User routes
        router->addRoute("GET", "/users", "UserController", "index");
        router->addRoute("GET", "/users/create", "UserController", "create");
        router->addRoute("GET", "/users/:id", "UserController", "show");
        router->addRoute("POST", "/users", "UserController", "store");
        router->addRoute("GET", "/users/:id/edit", "UserController", "edit");
        router->addRoute("PUT", "/users/:id", "UserController", "update");
        router->addRoute("DELETE", "/users/:id", "UserController", "destroy");
        
        // Error handlers
        router->set404Handler("ErrorController", "notFound");
        
        // Start server
        auto logger = container->resolve<Logger>("logger");
        logger->info("Starting server...");
        
        app.start();
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
}
```

### controllers/UserController.h

```cpp
#pragma once
#include "BaseController.h"
#include "models/User.h"

class UserController : public BaseController {
public:
    using BaseController::BaseController;
    
    void index();
    void show(const std::map<std::string, std::string>& params);
    void create();
    void store();
    void edit(const std::map<std::string, std::string>& params);
    void update(const std::map<std::string, std::string>& params);
    void destroy(const std::map<std::string, std::string>& params);
};
```

### controllers/UserController.cpp

```cpp
#include "UserController.h"

void UserController::index() {
    auto db = _container->resolve<DatabaseConnection>("db");
    auto users = User::all(db);
    
    ViewData data;
    data["title"] = "Users List";
    // Prepare user data for view...
    
    render("users/index", data);
}

void UserController::show(const std::map<std::string, std::string>& params) {
    int id = std::stoi(params.at("id"));
    auto db = _container->resolve<DatabaseConnection>("db");
    auto user = User::find(db, id);
    
    if (!user) {
        throw NotFoundException("User not found");
    }
    
    ViewData data;
    data["title"] = "User Details";
    data["username"] = user->get("username").toString();
    data["email"] = user->get("email").toString();
    
    render("users/show", data);
}
```

void UserController::create() {
    CSRFProtection csrf(_container->resolve<SessionManager>("session"));
    
    ViewData data;
    data["title"] = "Create User";
    data["csrf_token"] = csrf.generateToken();
    
    render("users/create", data);
}

void UserController::store() {
    // Validate CSRF token
    CSRFProtection csrf(_container->resolve<SessionManager>("session"));
    if (!csrf.validateToken(post("csrf_token"))) {
        throw ForbiddenException("Invalid CSRF token");
    }
    
    // Validate input
    std::string username = post("username");
    std::string email = post("email");
    
    if (username.empty() || email.empty()) {
        throw ValidationException("Username and email are required");
    }
    
    // Create user
    auto db = _container->resolve<DatabaseConnection>("db");
    auto user = std::make_shared<User>(db);
    user->set("username", username);
    user->set("email", email);
    user->save();
    
    // Log action
    auto logger = _container->resolve<Logger>("logger");
    logger->info("User created: " + username);
    
    // Redirect
    redirect("/users");
}

void UserController::edit(const std::map<std::string, std::string>& params) {
    int id = std::stoi(params.at("id"));
    auto db = _container->resolve<DatabaseConnection>("db");
    auto user = User::find(db, id);
    
    if (!user) {
        throw NotFoundException("User not found");
    }
    
    CSRFProtection csrf(_container->resolve<SessionManager>("session"));
    
    ViewData data;
    data["title"] = "Edit User";
    data["csrf_token"] = csrf.generateToken();
    data["user_id"] = std::to_string(id);
    data["username"] = user->get("username").toString();
    data["email"] = user->get("email").toString();
    
    render("users/edit", data);
}

void UserController::update(const std::map<std::string, std::string>& params) {
    // Validate CSRF
    CSRFProtection csrf(_container->resolve<SessionManager>("session"));
    if (!csrf.validateToken(post("csrf_token"))) {
        throw ForbiddenException("Invalid CSRF token");
    }
    
    // Find and update user
    int id = std::stoi(params.at("id"));
    auto db = _container->resolve<DatabaseConnection>("db");
    auto user = User::find(db, id);
    
    if (!user) {
        throw NotFoundException("User not found");
    }
    
    user->set("username", post("username"));
    user->set("email", post("email"));
    user->save();
    
    // Log action
    auto logger = _container->resolve<Logger>("logger");
    logger->info("User updated: " + std::to_string(id));
    
    redirect("/users/" + std::to_string(id));
}

void UserController::destroy(const std::map<std::string, std::string>& params) {
    int id = std::stoi(params.at("id"));
    auto db = _container->resolve<DatabaseConnection>("db");
    auto user = User::find(db, id);
    
    if (!user) {
        throw NotFoundException("User not found");
    }
    
    user->remove();
    
    // Log action
    auto logger = _container->resolve<Logger>("logger");
    logger->info("User deleted: " + std::to_string(id));
    
    redirect("/users");
}
```

### models/User.h

```cpp
#pragma once
#include "BaseModel.h"

class User : public BaseModel {
public:
    using BaseModel::BaseModel;
    
protected:
    std::string tableName() const override {
        return "users";
    }
    
    std::string primaryKey() const override {
        return "id";
    }
};
```

### views/users/index.html

```html
{% extends "layouts/main" %}

{% block content %}
<div class="container">
    <h1>{{ title }}</h1>
    
    <a href="/users/create" class="btn btn-primary">Create New User</a>
    
    <table class="table">
        <thead>
            <tr>
                <th>ID</th>
                <th>Username</th>
                <th>Email</th>
                <th>Actions</th>
            </tr>
        </thead>
        <tbody>
            <!-- User rows would be dynamically generated -->
        </tbody>
    </table>
</div>
{% endblock %}
```

### views/users/create.html

```html
{% extends "layouts/main" %}

{% block content %}
<div class="container">
    <h1>{{ title }}</h1>
    
    <form method="POST" action="/users">
        <input type="hidden" name="csrf_token" value="{{ csrf_token }}">
        
        <div class="form-group">
            <label for="username">Username</label>
            <input type="text" id="username" name="username" class="form-control" required>
        </div>
        
        <div class="form-group">
            <label for="email">Email</label>
            <input type="email" id="email" name="email" class="form-control" required>
        </div>
        
        <button type="submit" class="btn btn-primary">Create User</button>
        <a href="/users" class="btn btn-secondary">Cancel</a>
    </form>
</div>
{% endblock %}
```

### views/layouts/main.html

```html
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>{{ title }} - My Application</title>
    <link rel="stylesheet" href="/css/style.css">
</head>
<body>
    {% include "partials/header" %}
    
    <main>
        {% block content %}{% endblock %}
    </main>
    
    {% include "partials/footer" %}
    
    <script src="/js/app.js"></script>
</body>
</html>
```

---

## Best Practices

### Security

1. **Always use CSRF protection** for state-changing operations (POST, PUT, DELETE)
2. **Enable XSS filtering** by default for all user input
3. **Use parameterized queries** via QueryBuilder to prevent SQL injection
4. **Validate file uploads** with size and MIME type restrictions
5. **Use HTTPS** in production with secure cookies
6. **Never commit sensitive data** (passwords, API keys) to version control

### Performance

1. **Enable template caching** in production
2. **Use database connection pooling** for better performance
3. **Implement query result caching** for frequently accessed data
4. **Use appropriate log levels** (INFO or WARNING in production)
5. **Optimize database queries** with proper indexing

### Code Organization

1. **Keep controllers thin** - move business logic to service classes
2. **Use models for data access** - avoid raw SQL in controllers
3. **Create reusable services** and register them in the service container
4. **Organize views** in subdirectories by controller
5. **Use environment-specific configs** for different deployment environments

### Error Handling

1. **Use specific exception types** (NotFoundException, ValidationException, etc.)
2. **Log all errors** regardless of environment
3. **Show detailed errors** only in development mode
4. **Create custom error pages** for better user experience
5. **Handle exceptions at the controller level** when appropriate

### Testing

1. **Write unit tests** for business logic and models
2. **Write property-based tests** for universal properties
3. **Test edge cases** (empty inputs, null values, boundary conditions)
4. **Use integration tests** for full request lifecycle testing
5. **Run tests before deployment** to catch regressions

---

## Troubleshooting

### Common Issues

**Issue: Routes not matching**
- Check route registration order (more specific routes first)
- Verify HTTP method matches
- Check for trailing slashes in URLs

**Issue: Templates not found**
- Verify views path in configuration
- Check template file extension (.html by default)
- Ensure template files exist in the views directory

**Issue: Database connection failed**
- Verify database credentials in configuration
- Check database server is running
- Ensure database driver is installed

**Issue: Session not persisting**
- Check session storage configuration
- Verify session directory exists and is writable (for file storage)
- Check session table exists (for database storage)

**Issue: CSRF validation failing**
- Ensure CSRF token is included in forms
- Verify session is working correctly
- Check token is being generated before form display

---

## Additional Resources

- [Poco C++ Libraries Documentation](https://pocoproject.org/docs/)
- [CMake Documentation](https://cmake.org/documentation/)
- [Google Test Documentation](https://google.github.io/googletest/)
- [RapidCheck Documentation](https://github.com/emil-e/rapidcheck)

---

## Support and Contributing

For issues, questions, or contributions, please refer to the project repository.

---

**Last Updated:** December 16, 2024  
**Framework Version:** 1.0.0
