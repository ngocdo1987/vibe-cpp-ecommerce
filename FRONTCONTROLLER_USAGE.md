# FrontController Usage Guide

## Overview

The FrontController is the central entry point for all HTTP requests in the Poco Web Framework. It implements the Front Controller pattern, coordinating routing, controller invocation, and response generation.

## Basic Setup

```cpp
#include "FrontController.h"
#include "Router.h"
#include "ServiceContainer.h"
#include "Logger.h"
#include "ErrorHandler.h"

// 1. Create router and register routes
auto router = std::make_shared<Router>();
router->addRoute("GET", "/", "HomeController", "index");
router->addRoute("GET", "/users/:id", "UserController", "show");

// 2. Create service container and register services
auto container = std::make_shared<ServiceContainer>();

// Register logger
container->registerService<Logger>("Logger", []() {
    return std::make_shared<Logger>("./logs/app.log", LogLevel::INFO);
});

// Register error handler
container->registerService<ErrorHandler>("ErrorHandler", [container]() {
    auto logger = container->resolve<Logger>("Logger");
    return std::make_shared<ErrorHandler>("development", logger);
});

// 3. Create FrontController
auto frontController = std::make_shared<FrontController>(router, container);

// 4. Register controllers
frontController->registerController("HomeController", [](
    std::shared_ptr<Request> req,
    std::shared_ptr<Response> res,
    std::shared_ptr<ServiceContainer> cont
) {
    return std::make_shared<HomeController>(req, res, cont);
});

// 5. Register controller actions
frontController->registerAction("HomeController", "index", [](
    BaseController* ctrl,
    const std::map<std::string, std::string>& params
) {
    auto homeCtrl = dynamic_cast<HomeController*>(ctrl);
    if (homeCtrl) {
        homeCtrl->index(params);
    }
});
```

## Request Flow

1. **HTTP Request Arrives**: Poco HTTPServer receives request and creates FrontController instance
2. **Request Wrapping**: FrontController wraps Poco request/response in framework objects
3. **Context Initialization**: InputHandler and SessionManager are initialized
4. **Route Matching**: Router matches URL to controller/action
5. **Controller Invocation**: Controller is instantiated and action method is called
6. **Response Generation**: Controller generates response (HTML, JSON, redirect, etc.)
7. **Exception Handling**: Any exceptions are caught and handled by ErrorHandler
8. **Response Sent**: HTTP response is sent back to client

## Controller Registration

Controllers must be registered with the FrontController before they can handle requests:

```cpp
// Define a custom controller
class UserController : public BaseController {
public:
    UserController(std::shared_ptr<Request> req,
                  std::shared_ptr<Response> res,
                  std::shared_ptr<ServiceContainer> cont)
        : BaseController(req, res, cont) {}
    
    void show(const std::map<std::string, std::string>& params) {
        auto it = params.find("id");
        std::string userId = (it != params.end()) ? it->second : "0";
        
        // Render view with user data
        ViewData data;
        data["userId"] = userId;
        render("users/show", data);
    }
};

// Register the controller
frontController->registerController("UserController", [](
    std::shared_ptr<Request> req,
    std::shared_ptr<Response> res,
    std::shared_ptr<ServiceContainer> cont
) {
    return std::make_shared<UserController>(req, res, cont);
});

// Register the action
frontController->registerAction("UserController", "show", [](
    BaseController* ctrl,
    const std::map<std::string, std::string>& params
) {
    auto userCtrl = dynamic_cast<UserController*>(ctrl);
    if (userCtrl) {
        userCtrl->show(params);
    }
});
```

## Error Handling

The FrontController automatically catches exceptions and delegates to the ErrorHandler:

```cpp
// Exceptions thrown in controllers are caught
class MyController : public BaseController {
public:
    void riskyAction(const std::map<std::string, std::string>& params) {
        throw NotFoundException("User not found");
        // ErrorHandler will catch this and render appropriate error page
    }
};
```

## Session Management

Sessions are automatically initialized if SessionManager is registered:

```cpp
// Register SessionManager in service container
container->registerService<SessionManager>("SessionManager", []() {
    auto storage = std::make_shared<FileSessionStorage>("./storage/sessions");
    return std::make_shared<SessionManager>(storage, 3600);
});

// Sessions are now available in controllers
class MyController : public BaseController {
public:
    void myAction(const std::map<std::string, std::string>& params) {
        auto& sess = session();
        sess.set(sessionId, "user_id", "123");
    }
};
```

## Requirements Satisfied

This implementation satisfies the following requirements:

- **Requirement 1.2**: Front Controller receives all HTTP requests and passes to Router
- **Requirement 1.3**: Router identifies matching route and invokes controller action
- **Requirement 1.4**: Controller completes processing and result is passed to View Engine
- **Requirement 1.5**: View Engine completes rendering and HTTP response is returned

## Implementation Notes

1. **Controller Registry**: Controllers must be explicitly registered before use
2. **Action Methods**: Action methods receive route parameters as a map
3. **Service Container**: All services (Logger, ErrorHandler, etc.) should be registered in the container
4. **Thread Safety**: Each request gets its own FrontController instance from Poco HTTPServer
5. **Error Handling**: All exceptions are caught and handled gracefully
