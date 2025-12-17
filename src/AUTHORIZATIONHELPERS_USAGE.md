# Authorization Helpers Usage Guide

This guide explains how to use the authorization helper utilities in the Poco Web Framework.

## Overview

The `AuthorizationHelpers` namespace provides convenient utilities for common authorization patterns:

1. **PermissionChecker**: Fluent API for permission checks
2. **RoutePermissionBuilder**: Fluent API for building route permission configurations
3. **Helper Functions**: Common authorization patterns as simple functions

## PermissionChecker

The `PermissionChecker` class provides a fluent API for building and executing permission checks.

### Creating a Permission Checker

```cpp
#include "AuthorizationHelpers.h"

using namespace AuthorizationHelpers;

// From a UserIdentity object
auto user = AuthenticationMiddleware::getUser(*request);
auto authzEngine = container->resolve<AuthorizationEngine>("authorizationEngine");
auto checker = PermissionChecker::forUser(user, authzEngine);

// From a user ID
int userId = 123;
auto checker = PermissionChecker::forUserId(userId, authzEngine);
```

### Simple Permission Checks

```cpp
// Check if user has a specific permission
bool canCreate = checker.can("posts.create");

if (canCreate) {
    // User can create posts
}
```

### Permission Checks with Resources

```cpp
// Check if user has permission for a specific resource (includes ownership)
bool canUpdate = checker.can("posts.update", "posts", 123);

if (canUpdate) {
    // User can update post 123
}
```

### Multiple Permission Checks

```cpp
// Check if user has ANY of multiple permissions (OR logic)
bool isModerator = checker.canAny({"admin.access", "moderator.access"});

// Check if user has ALL of multiple permissions (AND logic)
bool canPublish = checker.canAll({"posts.create", "posts.publish"});
```

### Ownership Checks

```cpp
// Check if user owns a specific resource
bool ownsPost = checker.owns("posts", 123);

if (ownsPost) {
    // User owns post 123
}
```

### Policy Checks

```cpp
// Check if user satisfies a specific policy
AuthorizationContext context;
context.user = user;
context.permission = Permission("reports.view");
context.ipAddress = request->getClientIP();

bool duringBusinessHours = checker.satisfiesPolicy("business_hours", context);
```

### Complete Example

```cpp
class PostController : public BaseController {
public:
    void edit(const std::map<std::string, std::string>& params) {
        // Get user and authorization engine
        auto user = AuthenticationMiddleware::getUser(*_request);
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        
        // Create permission checker
        auto checker = PermissionChecker::forUser(user, authzEngine);
        
        // Get post ID
        int postId = std::stoi(params.at("id"));
        
        // Check if user can edit this post
        if (!checker.can("posts.update", "posts", postId)) {
            _response->setStatus(403);
            _response->setBody("You cannot edit this post");
            return;
        }
        
        // Proceed with edit logic
        // ...
    }
};
```

## RoutePermissionBuilder

The `RoutePermissionBuilder` class provides a fluent API for building `RoutePermissions` configurations.

### Basic Usage

```cpp
#include "AuthorizationHelpers.h"

using namespace AuthorizationHelpers;

// Build a simple permission requirement
auto perms = RoutePermissionBuilder()
    .require("posts.create")
    .build();
```

### Multiple Permissions (AND Logic)

```cpp
// User must have ALL specified permissions
auto perms = RoutePermissionBuilder()
    .requireAll({"posts.create", "posts.publish"})
    .build();
```

### Multiple Permissions (OR Logic)

```cpp
// User needs ANY ONE of the specified permissions
auto perms = RoutePermissionBuilder()
    .requireAny({"admin.access", "moderator.access"})
    .build();
```

### Ownership-Based Authorization

```cpp
// Require permission AND ownership
auto perms = RoutePermissionBuilder()
    .require("posts.update")
    .checkOwnership("posts", "id")  // Extract resource ID from route param :id
    .build();
```

### Policy-Based Authorization

```cpp
// Require permission AND policy
auto perms = RoutePermissionBuilder()
    .require("reports.view")
    .withPolicy("business_hours")
    .build();

// Multiple policies
auto perms = RoutePermissionBuilder()
    .require("sensitive.data")
    .withPolicies({"business_hours", "ip_whitelist"})
    .build();
```

### Complex Configurations

```cpp
// Combine multiple features
auto perms = RoutePermissionBuilder()
    .requireAny({"posts.update", "admin.access"})  // OR logic for permissions
    .checkOwnership("posts", "id")                 // AND ownership check
    .withPolicy("business_hours")                  // AND policy check
    .build();
```

### Using with Routes

```cpp
void configureRoutes(Application& app) {
    auto container = app.getServiceContainer();
    auto authzEngine = container->resolve<AuthorizationEngine>("authorizationEngine");
    auto authzMiddleware = std::make_shared<AuthorizationMiddleware>(authzEngine);
    
    // Build permissions using fluent API
    auto editPerms = RoutePermissionBuilder()
        .require("posts.update")
        .checkOwnership("posts", "id")
        .build();
    
    // Set permissions on middleware
    authzMiddleware->setPermissions(editPerms);
    
    // Register route with middleware
    app.route("PUT", "/posts/:id", "PostController", "edit", {
        authMiddleware,
        authzMiddleware
    });
}
```

## Helper Functions

The `AuthorizationHelpers` namespace provides convenient helper functions for common authorization patterns.

### Role Checks

```cpp
#include "AuthorizationHelpers.h"

using namespace AuthorizationHelpers;

auto authzEngine = container->resolve<AuthorizationEngine>("authorizationEngine");
int userId = 123;

// Check if user is an administrator
if (isAdmin(userId, authzEngine)) {
    // User has admin.access permission
}

// Check if user is a moderator or administrator
if (isModerator(userId, authzEngine)) {
    // User has moderator.access or admin.access
}
```

### Resource Management Checks

```cpp
// Check if user can manage a resource type (create, update, delete)
if (canManage(userId, "posts", authzEngine)) {
    // User has posts.create, posts.update, and posts.delete
}

// Check if user can view a resource type
if (canView(userId, "posts", authzEngine)) {
    // User has posts.read permission
}
```

### Resource-Specific Checks

```cpp
int postId = 123;

// Check if user can edit a specific resource (permission + ownership)
if (canEdit(userId, "posts", postId, authzEngine)) {
    // User has posts.update permission and owns post 123
}

// Check if user can delete a specific resource (permission + ownership)
if (canDelete(userId, "posts", postId, authzEngine)) {
    // User has posts.delete permission and owns post 123
}
```

### Require Functions (Throw on Failure)

These functions throw `InsufficientPermissionsException` if the check fails:

```cpp
try {
    // Require admin access or throw
    requireAdmin(userId, authzEngine);
    
    // Require specific permission or throw
    requirePermission(userId, "posts.delete", authzEngine);
    
    // Require resource ownership or throw
    requireOwnership(userId, "posts", postId, authzEngine);
    
    // If we get here, all checks passed
    // Proceed with protected operation
    
} catch (const InsufficientPermissionsException& e) {
    // Handle authorization failure
    response->setStatus(403);
    response->setBody("Access denied: " + std::string(e.what()));
}
```

### Complete Controller Example

```cpp
class AdminController : public BaseController {
public:
    void deleteUser(const std::map<std::string, std::string>& params) {
        auto user = AuthenticationMiddleware::getUser(*_request);
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        
        try {
            // Require admin access
            AuthorizationHelpers::requireAdmin(user->getId(), authzEngine);
            
            // Proceed with user deletion
            int targetUserId = std::stoi(params.at("id"));
            // ... delete user logic ...
            
            _response->setStatus(200);
            _response->setBody("User deleted successfully");
            
        } catch (const InsufficientPermissionsException& e) {
            _response->setStatus(403);
            _response->setBody("Only administrators can delete users");
        }
    }
    
    void editPost(const std::map<std::string, std::string>& params) {
        auto user = AuthenticationMiddleware::getUser(*_request);
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        int postId = std::stoi(params.at("id"));
        
        // Use helper function for cleaner code
        if (!AuthorizationHelpers::canEdit(user->getId(), "posts", postId, authzEngine)) {
            _response->setStatus(403);
            _response->setBody("You cannot edit this post");
            return;
        }
        
        // Proceed with edit logic
        // ...
    }
};
```

## Best Practices

### 1. Use PermissionChecker for Complex Logic

When you have multiple permission checks in a controller, use `PermissionChecker` for cleaner code:

```cpp
// Instead of this:
bool canCreate = authzEngine->can(userId, "posts.create");
bool canPublish = authzEngine->can(userId, "posts.publish");
bool isAdmin = authzEngine->can(userId, "admin.access");

// Use this:
auto checker = PermissionChecker::forUserId(userId, authzEngine);
bool canCreate = checker.can("posts.create");
bool canPublish = checker.can("posts.publish");
bool isAdmin = checker.can("admin.access");
```

### 2. Use RoutePermissionBuilder for Route Configuration

When configuring routes, use `RoutePermissionBuilder` for better readability:

```cpp
// Instead of this:
RoutePermissions perms;
perms.requiredPermissions = {"posts.update"};
perms.checkOwnership = true;
perms.ownershipResourceType = "posts";
perms.ownershipResourceIdParam = "id";

// Use this:
auto perms = RoutePermissionBuilder()
    .require("posts.update")
    .checkOwnership("posts", "id")
    .build();
```

### 3. Use Helper Functions for Common Patterns

For common authorization patterns, use the helper functions:

```cpp
// Instead of this:
if (authzEngine->can(userId, "admin.access")) {
    // ...
}

// Use this:
if (isAdmin(userId, authzEngine)) {
    // ...
}
```

### 4. Use Require Functions for Critical Operations

For operations that should always fail if unauthorized, use the `require*` functions:

```cpp
// Instead of this:
if (!authzEngine->can(userId, "admin.access")) {
    throw InsufficientPermissionsException("admin.access");
}

// Use this:
requireAdmin(userId, authzEngine);
```

### 5. Combine Helpers for Maximum Clarity

```cpp
class PostController : public BaseController {
public:
    void publish(const std::map<std::string, std::string>& params) {
        auto user = AuthenticationMiddleware::getUser(*_request);
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto checker = PermissionChecker::forUser(user, authzEngine);
        
        int postId = std::stoi(params.at("id"));
        
        // Clear, readable authorization logic
        if (!checker.owns("posts", postId)) {
            _response->setStatus(403);
            _response->setBody("You can only publish your own posts");
            return;
        }
        
        if (!checker.can("posts.publish")) {
            _response->setStatus(403);
            _response->setBody("You don't have permission to publish posts");
            return;
        }
        
        // Proceed with publish logic
        // ...
    }
};
```

## Error Handling

All helper functions and methods follow consistent error handling:

- **Boolean return**: Methods like `can()`, `owns()`, etc. return `false` on failure
- **Exceptions**: Methods like `requireAdmin()`, `requirePermission()`, etc. throw `InsufficientPermissionsException` on failure
- **Validation**: Builder methods validate configuration and throw `std::invalid_argument` for invalid configurations

```cpp
try {
    // This throws if configuration is invalid
    auto perms = RoutePermissionBuilder()
        .checkOwnership("posts", "")  // Empty param name - invalid!
        .build();
} catch (const std::invalid_argument& e) {
    std::cerr << "Invalid configuration: " << e.what() << std::endl;
}
```

## See Also

- [Authorization Middleware Setup](../examples/AUTHORIZATION_MIDDLEWARE_SETUP.md)
- [Authorization Engine Usage](./AUTHORIZATIONENGINE_USAGE.md)
- [Authorization Policies](../examples/AUTHORIZATION_POLICIES.md)
