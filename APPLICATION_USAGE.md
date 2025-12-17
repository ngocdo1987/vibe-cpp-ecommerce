# Application Class Usage Guide

## Overview

The `Application` class is the main entry point for applications built with the Poco Web Framework. It provides initialization, configuration management, service setup, route registration, and server lifecycle management.

## Features

- **Configuration Management**: Loads configuration from YAML, JSON, or TOML files with environment-based overrides
- **Service Container**: Automatically sets up core framework services (Logger, ErrorHandler, ViewEngine, SessionManager)
- **Routing**: Provides convenient methods to register routes, default routes, and 404 handlers
- **Server Lifecycle**: Manages Poco HTTPServer creation, startup, and shutdown
- **Dependency Injection**: Integrates with the ServiceContainer for dependency management

## Basic Usage

### 1. Create and Initialize Application

```cpp
#include "Application.h"

int main() {
    Application app;
    
    // Initialize with configuration file and environment
    app.initialize("config/app.yaml", "development");
    
    // ... register routes and controllers ...
    
    // Start the server
    app.start();
    
    return 0;
}
```

### 2. Register Routes

```cpp
// Simple route
app.route("GET", "/", "HomeController", "index");

// Parameterized route
app.route("GET", "/users/:id", "UserController", "show");
app.route("POST", "/users", "UserController", "store");
app.route("PUT", "/users/:id", "UserController", "update");
app.route("DELETE", "/users/:id", "UserController", "destroy");

// Set default route (when no routes match)
app.setDefaultRoute("HomeController", "index");

// Set custom 404 handler
app.set404Handler("ErrorController", "notFound");
```

### 3. Access Framework Components

```cpp
// Get the router for advanced configuration
auto router = app.getRouter();

// Get the service container to register custom services
auto container = app.getServiceContainer();
container->registerService<MyService>("myService", []() {
    return std::make_shared<MyService>();
});

// Get the logger
auto logger = app.getLogger();
logger->info("Application started");

// Get the error handler
auto errorHandler = app.getErrorHandler();
errorHandler->setCustomErrorPage(404, "errors/404.html");
```

### 4. Server Lifecycle Management

```cpp
// Start the server (blocks until stopped)
app.start();

// Check if server is running
if (app.isRunning()) {
    // Server is running
}

// Stop the server
app.stop();
```

## Configuration File Structure

The Application class expects a configuration file in YAML, JSON, or TOML format:

### app.yaml (Base Configuration)

```yaml
app:
  name: "My Application"
  environment: "production"
  debug: false

server:
  host: "0.0.0.0"
  port: 8080
  threads: 4
  maxQueued: 100
  timeout: 60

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

### app.development.yaml (Environment Override)

```yaml
app:
  environment: "development"
  debug: true

server:
  port: 8080

logging:
  level: "debug"
  path: "./storage/logs/app.dev.log"

views:
  cache: false
```

## Complete Example

```cpp
#include "Application.h"
#include "BaseController.h"
#include <iostream>
#include <csignal>

// Global application instance for signal handling
Application* g_app = nullptr;

// Signal handler for graceful shutdown
void signalHandler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\nShutting down server..." << std::endl;
        if (g_app) {
            g_app->stop();
        }
        exit(0);
    }
}

int main(int argc, char** argv) {
    try {
        // Create application
        Application app;
        g_app = &app;
        
        // Set up signal handlers
        std::signal(SIGINT, signalHandler);
        std::signal(SIGTERM, signalHandler);
        
        // Determine environment
        std::string environment = (argc > 1) ? argv[1] : "development";
        
        // Initialize
        app.initialize("config/app.yaml", environment);
        
        // Register routes
        app.route("GET", "/", "HomeController", "index");
        app.route("GET", "/about", "HomeController", "about");
        app.route("GET", "/users/:id", "UserController", "show");
        
        // Set 404 handler
        app.set404Handler("HomeController", "notFound");
        
        // Start server
        std::cout << "Starting server..." << std::endl;
        app.start();
        
        // Keep running
        while (app.isRunning()) {
            Poco::Thread::sleep(1000);
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
```

## Automatic Service Setup

The Application class automatically sets up the following services in the ServiceContainer:

1. **Logger** - Configured from `logging.*` settings
2. **ErrorHandler** - Configured with environment and logger
3. **ViewEngine** - Configured from `views.path` setting
4. **SessionManager** - Configured from `session.*` settings with appropriate storage backend
5. **Router** - The routing system
6. **ConfigLoader** - The configuration singleton
7. **DatabaseConnection** - If database session storage is configured

These services can be accessed through the ServiceContainer:

```cpp
auto container = app.getServiceContainer();
auto logger = container->resolve<PocoWebFramework::Logger>("logger");
auto viewEngine = container->resolve<PocoWebFramework::ViewEngine>("viewEngine");
```

## Error Handling

The Application class throws `std::runtime_error` exceptions in the following cases:

- Calling methods before `initialize()` is called
- Calling `initialize()` multiple times
- Calling `start()` when server is already running
- Server startup failures (port already in use, etc.)

Always wrap Application usage in try-catch blocks:

```cpp
try {
    Application app;
    app.initialize("config/app.yaml", "development");
    app.start();
} catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << std::endl;
    return 1;
}
```

## Thread Safety

The Application class is designed to be used from a single thread (typically the main thread). The underlying components (ServiceContainer, SessionManager, Logger) are thread-safe and can be safely accessed from multiple request handler threads.

## Requirements Satisfied

The Application class satisfies the following requirements:

- **Requirement 6.1, 6.2, 6.3**: Configuration loading with environment overrides
- **Requirement 2.1, 2.2**: Route registration
- **Requirement 2.5, 2.6**: Default route and 404 handler
- **All Requirements**: Server lifecycle management and framework initialization
