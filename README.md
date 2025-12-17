# Poco Web Framework

A modern, high-performance C++ web application framework built on top of the Poco C++ Libraries. The framework provides a complete MVC architecture with routing, templating, ORM-like database access, session management, and comprehensive security features—all designed to leverage C++'s performance characteristics while maintaining developer-friendly APIs.

## Features

- **MVC Architecture**: Clean separation of concerns with Models, Views, and Controllers
- **Flexible Routing**: URL pattern matching with parameter extraction and HTTP method constraints
- **Template Engine**: Simple yet powerful view rendering with layouts, partials, and variable injection
- **Database Abstraction**: Fluent Query Builder and Active Record patterns with SQL injection protection
- **Session Management**: Multiple storage backends (file, database) with automatic expiration
- **Security**: Built-in XSS filtering, CSRF protection, and input sanitization
- **Configuration Management**: Support for YAML, JSON, and TOML with environment-based overrides
- **Service Container**: Dependency injection with lazy loading and singleton management
- **Comprehensive Logging**: Multiple log levels with file rotation and custom logger support
- **Error Handling**: Environment-based error pages with custom error handlers
- **File Upload Handling**: Validation, MIME type checking, and secure file storage
- **Helper Functions**: Extensible helper system for common tasks

## Table of Contents

- [Getting Started](#getting-started)
  - [Prerequisites](#prerequisites)
  - [Installation](#installation)
  - [Quick Start](#quick-start)
- [Project Structure](#project-structure)
- [Usage Examples](#usage-examples)
- [Configuration](#configuration)
- [Documentation](#documentation)
- [Testing](#testing)
- [Contributing](#contributing)
- [License](#license)

## Getting Started

### Prerequisites

Before installing the Poco Web Framework, ensure you have the following:

**Required Tools:**
- C++17 or later compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- CMake 3.15 or later
- Git

**Required Libraries:**
- Poco C++ Libraries (1.9.0 or later)
  - Foundation, Net, NetSSL, Util, Data, DataSQLite, JSON
- yaml-cpp (0.6.0 or later)
- Google Test (1.10.0 or later) - for testing

**External Dependencies (Included):**
- cpptoml (header-only, automatically cloned)
- RapidCheck (automatically cloned) - for property-based testing

### Installation

#### Ubuntu/Debian

```bash
# Install system dependencies
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    git \
    libpoco-dev \
    libyaml-cpp-dev \
    libgtest-dev

# Clone the repository
git clone <repository-url>
cd poco-web-framework

# Set up external dependencies
chmod +x setup_external.sh
./setup_external.sh

# Build the framework
mkdir build && cd build
cmake ..
cmake --build . -j$(nproc)

# Run tests to verify installation
ctest --output-on-failure
```

#### macOS

```bash
# Install Homebrew (if not already installed)
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Install dependencies
brew install cmake poco yaml-cpp googletest

# Clone the repository
git clone <repository-url>
cd poco-web-framework

# Set up external dependencies
chmod +x setup_external.sh
./setup_external.sh

# Build the framework
mkdir build && cd build
cmake ..
cmake --build . -j$(sysctl -n hw.ncpu)

# Run tests to verify installation
ctest --output-on-failure
```

#### Windows

```cmd
# Install vcpkg (if not already installed)
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
bootstrap-vcpkg.bat

# Install dependencies
vcpkg install poco:x64-windows yaml-cpp:x64-windows gtest:x64-windows

# Clone the repository
git clone <repository-url>
cd poco-web-framework

# Set up external dependencies
setup_external.bat

# Build the framework
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=[path-to-vcpkg]\scripts\buildsystems\vcpkg.cmake
cmake --build . --config Release

# Run tests to verify installation
ctest -C Release --output-on-failure
```

For detailed build instructions and troubleshooting, see [BUILDING.md](BUILDING.md).

### Quick Start

The fastest way to get started is to run the included example application:

```bash
# From the build directory
cd build

# Run the example application
./examples/ExampleApp

# Or specify production mode
./examples/ExampleApp production
```

Open your browser and navigate to **http://localhost:8080**

You should see the Poco Web Framework welcome page with several example routes:
- **GET /** - Home page with session tracking
- **GET /about** - About page
- **GET /contact** - Contact form
- **POST /contact/submit** - Form submission handler
- **GET /api/info** - JSON API endpoint

## Project Structure

```
poco-web-framework/
├── src/                          # Framework source code
│   ├── Application.h/cpp         # Main application bootstrap
│   ├── FrontController.h/cpp     # Central request dispatcher
│   ├── Router.h/cpp              # URL routing system
│   ├── BaseController.h/cpp      # Controller base class
│   ├── ViewEngine.h/cpp          # Template rendering engine
│   ├── BaseModel.h/cpp           # Active Record base class
│   ├── QueryBuilder.h/cpp        # Fluent SQL query builder
│   ├── DatabaseConnection.h/cpp  # Database abstraction
│   ├── ConfigLoader.h/cpp        # Configuration management
│   ├── ServiceContainer.h/cpp    # Dependency injection container
│   ├── SessionManager.h/cpp      # Session handling
│   ├── InputHandler.h/cpp        # Request input parsing
│   ├── XSSFilter.h/cpp           # XSS protection
│   ├── CSRFProtection.h/cpp      # CSRF token management
│   ├── Logger.h/cpp              # Logging system
│   ├── ErrorHandler.h/cpp        # Exception handling
│   ├── FileUploadHandler.h/cpp   # File upload validation
│   └── ...                       # Additional framework components
│
├── tests/                        # Test suite
│   ├── *Test.cpp                 # Unit tests for each component
│   ├── IntegrationTest.cpp       # Full request lifecycle tests
│   └── CMakeLists.txt            # Test build configuration
│
├── examples/                     # Example application
│   ├── controllers/              # Example controllers
│   │   ├── HomeController.cpp    # Controller header
│   │   └── HomeController_impl.cpp # Controller implementation
│   ├── models/                   # Example models
│   │   └── User.cpp              # User model with Active Record
│   ├── views/                    # HTML templates
│   │   ├── layout.html           # Main layout template
│   │   ├── header.html           # Header partial
│   │   ├── footer.html           # Footer partial
│   │   ├── home.html             # Home page view
│   │   ├── about.html            # About page view
│   │   ├── contact.html          # Contact form view
│   │   └── error.html            # Error page view
│   ├── config/                   # Configuration files
│   │   ├── app.yaml              # Base configuration
│   │   └── app.development.yaml  # Development overrides
│   ├── storage/                  # Runtime data
│   │   ├── logs/                 # Application logs
│   │   ├── sessions/             # Session files
│   │   └── uploads/              # Uploaded files
│   ├── main.cpp                  # Application entry point
│   ├── schema.sql                # Database schema
│   ├── README.md                 # Example documentation
│   └── QUICKSTART.md             # Quick start guide
│
├── config/                       # Framework configuration
├── external/                     # External dependencies
│   ├── cpptoml/                  # TOML parser (cloned)
│   └── rapidcheck/               # Property-based testing (cloned)
│
├── .kiro/specs/                  # Specification documents
│   └── poco-web-framework/
│       ├── requirements.md       # Requirements specification
│       ├── design.md             # Architecture and design
│       └── tasks.md              # Implementation plan
│
├── CMakeLists.txt                # Main CMake configuration
├── CMakePresets.json             # CMake presets
├── README.md                     # This file
├── BUILDING.md                   # Detailed build instructions
├── setup_external.sh             # Linux/macOS dependency setup
└── setup_external.bat            # Windows dependency setup
```

## Usage Examples

### Creating a Simple Application

Here's a minimal example of creating a web application with the framework:

```cpp
#include "Application.h"
#include "BaseController.h"

// Define a controller
class MyController : public BaseController {
public:
    using BaseController::BaseController;
    
    void index(const std::map<std::string, std::string>& params) {
        ViewData data;
        data["title"] = "Welcome";
        data["message"] = "Hello from Poco Web Framework!";
        render("index", data);
    }
    
    void apiEndpoint(const std::map<std::string, std::string>& params) {
        Poco::JSON::Object json;
        json.set("status", "success");
        json.set("data", "API response");
        this->json(json);
    }
};

int main() {
    Application app;
    
    // Initialize with configuration
    app.initialize("config/app.yaml", "development");
    
    // Register controller
    app.registerController("MyController", 
        [](auto req, auto res, auto container) {
            return std::make_shared<MyController>(req, res, container);
        });
    
    // Register routes
    app.route("GET", "/", "MyController", "index");
    app.route("GET", "/api/data", "MyController", "apiEndpoint");
    
    // Register actions
    app.registerAction("MyController", "index",
        [](void* ctrl, const auto& params) {
            static_cast<MyController*>(ctrl)->index(params);
        });
    
    app.registerAction("MyController", "apiEndpoint",
        [](void* ctrl, const auto& params) {
            static_cast<MyController*>(ctrl)->apiEndpoint(params);
        });
    
    // Start the server
    app.start();
    
    return 0;
}
```

### Working with Database Models

```cpp
#include "BaseModel.h"

class User : public BaseModel {
public:
    using BaseModel::BaseModel;
    
    std::string tableName() const override {
        return "users";
    }
    
    // Getters
    std::string getUsername() const {
        return get("username").convert<std::string>();
    }
    
    std::string getEmail() const {
        return get("email").convert<std::string>();
    }
    
    // Setters
    void setUsername(const std::string& username) {
        set("username", username);
    }
    
    void setEmail(const std::string& email) {
        set("email", email);
    }
};

// Usage in controller
void UserController::create(const std::map<std::string, std::string>& params) {
    auto db = _container->resolve<DatabaseConnection>("database");
    User user(db);
    
    user.setUsername(post("username"));
    user.setEmail(post("email"));
    
    if (user.save()) {
        redirect("/users");
    } else {
        // Handle error
    }
}
```

### Template Rendering

Create a view template at `views/index.html`:

```html
{% extends "layout" %}

{% block content %}
<div class="container">
    <h1>{{ title }}</h1>
    <p>{{ message }}</p>
    
    {% include "partials/user_info" %}
</div>
{% endblock %}
```

Render it from a controller:

```cpp
void MyController::index(const std::map<std::string, std::string>& params) {
    ViewData data;
    data["title"] = "Welcome";
    data["message"] = "Hello, World!";
    render("index", data);
}
```

For more examples, see the [examples/](examples/) directory and [examples/README.md](examples/README.md).

## Configuration

The framework uses YAML, JSON, or TOML configuration files with environment-based overrides.

**Example configuration** (`config/app.yaml`):

```yaml
app:
  name: "My Application"
  environment: "production"
  debug: false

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
  password: "secret"

session:
  driver: "file"
  lifetime: 3600
  path: "./storage/sessions"

security:
  csrf_protection: true
  xss_filtering: true

logging:
  level: "info"
  path: "./storage/logs/app.log"

views:
  path: "./views"
  cache: true
```

**Environment-specific overrides** (`config/app.development.yaml`):

```yaml
app:
  debug: true

logging:
  level: "debug"

views:
  cache: false
```

Access configuration in code:

```cpp
auto& config = ConfigLoader::instance();
std::string dbHost = config.get<std::string>("database.host");
int serverPort = config.get<int>("server.port", 8080);
```

## Documentation

Comprehensive documentation is available:

- **[requirements.md](.kiro/specs/poco-web-framework/requirements.md)** - Complete requirements specification with acceptance criteria
- **[design.md](.kiro/specs/poco-web-framework/design.md)** - Architecture, component design, and correctness properties
- **[tasks.md](.kiro/specs/poco-web-framework/tasks.md)** - Implementation plan and task breakdown
- **[BUILDING.md](BUILDING.md)** - Detailed build instructions for all platforms
- **[examples/README.md](examples/README.md)** - Example application documentation
- **[examples/QUICKSTART.md](examples/QUICKSTART.md)** - Quick start guide

### Component Documentation

Individual component usage guides:
- [APPLICATION_USAGE.md](APPLICATION_USAGE.md) - Application bootstrap and lifecycle
- [FRONTCONTROLLER_USAGE.md](FRONTCONTROLLER_USAGE.md) - Front controller pattern
- [HELPERREGISTRY_USAGE.md](HELPERREGISTRY_USAGE.md) - Helper function system
- [LAYOUT_IMPLEMENTATION.md](LAYOUT_IMPLEMENTATION.md) - Template layout system

### Testing Documentation

- [TESTING_ROUTER.md](TESTING_ROUTER.md) - Router testing guide
- [TESTING_LOGGER.md](TESTING_LOGGER.md) - Logger testing guide
- [TESTING_SERVICECONTAINER.md](TESTING_SERVICECONTAINER.md) - Service container testing
- [TESTING_CONFIGLOADER.md](TESTING_CONFIGLOADER.md) - Configuration testing
- [tests/INTEGRATION_TEST_COVERAGE.md](tests/INTEGRATION_TEST_COVERAGE.md) - Integration test coverage

## Testing

The framework includes comprehensive unit tests and property-based tests.

### Running Tests

```bash
# From the build directory
cd build

# Run all tests
ctest --output-on-failure

# Run tests with verbose output
ctest -V

# Run specific test
./tests/framework_tests --gtest_filter=RouterTest.*
```

### Test Coverage

The test suite includes:
- **Unit Tests**: Test individual components in isolation
- **Property-Based Tests**: Verify universal properties across random inputs using RapidCheck
- **Integration Tests**: Test complete request lifecycle from HTTP request to response

Example property-based test:

```cpp
// Property: Route parameter extraction round-trip
RC_GTEST_PROP(RouterTest, ParameterExtractionRoundTrip, 
              (const std::string& userId, const std::string& postId)) {
    Router router;
    router.addRoute("GET", "/users/:userId/posts/:postId", "Controller", "action");
    
    std::string url = "/users/" + userId + "/posts/" + postId;
    auto match = router.match("GET", url);
    
    RC_ASSERT(match.matched);
    RC_ASSERT(match.params["userId"] == userId);
    RC_ASSERT(match.params["postId"] == postId);
}
```

## Contributing

Contributions are welcome! Please follow these guidelines:

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Write tests for your changes
4. Ensure all tests pass (`ctest --output-on-failure`)
5. Commit your changes (`git commit -m 'Add amazing feature'`)
6. Push to the branch (`git push origin feature/amazing-feature`)
7. Open a Pull Request

Please ensure your code:
- Follows the existing code style
- Includes appropriate tests (unit and property-based where applicable)
- Updates documentation as needed
- Passes all existing tests

## License

[Add your license here]

---

**Built with ❤️ using C++ and Poco Libraries**
