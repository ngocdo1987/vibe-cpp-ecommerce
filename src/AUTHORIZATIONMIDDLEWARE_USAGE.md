# AuthorizationMiddleware Usage Guide

## Overview

The `AuthorizationMiddleware` class provides declarative route protection through permission checks, ownership verification, and custom policy evaluation. It integrates with the `AuthorizationEngine` to enforce access control before requests reach controllers.

## Key Features

- **Permission-based access control**: Require specific permissions to access routes
- **AND/OR logic**: Flexible permission requirements (all or any)
- **Ownership-based authorization**: Verify resource ownership from route parameters
- **Custom policy evaluation**: Apply business-specific authorization rules
- **Automatic 403 responses**: Handle authorization failures gracefully
- **Integration with AuthenticationMiddleware**: Works seamlessly with authentication

## Requirements

The middleware validates:
- Requirements 6.1, 6.2, 6.3, 6.4, 6.5 (middleware functionality)
- Requirements 7.2, 7.3, 7.4 (route-level configuration)

## Basic Usage

### 1. Register Authorization Services

First, register the authorization components in your service container:

```cpp
// In Application::bootstrap()
auto& container = getServiceContainer();

// Register authorization services
container.registerService<PermissionRepository>("permissionRepository", [&]() {
    return std::make_shared<PermissionRepository>(
        container.resolve<DatabaseConnection>("database")
    );
});

container.registerService<PolicyEngine>("policyEngine", []() {
    auto engine = std::make_shared<PolicyEngine>();
    // Register custom policies here
    return engine;
});

container.registerService<AuthorizationCache>("authorizationCache", []() {
    return std::make_shared<AuthorizationCache>(300, 10000);
});

container.registerService<AuthorizationAuditor>("authorizationAuditor", [&]() {
    return std::make_shared<AuthorizationAuditor>(
        container.resolve<DatabaseConnection>("database"),
        true, false
    );
});

container.registerService<AuthorizationEngine>("authorizationEngine", [&]() {
    return std::make_shared<AuthorizationEngine>(
        container.resolve<PermissionRepository>("permissionRepository"),
        container.resolve<PolicyEngine>("policyEngine"),
        container.resolve<AuthorizationCache>("authorizationCache"),
        container.resolve<AuthorizationAuditor>("authorizationAuditor")
    );
});
```

### 2. Create Middleware Instance

```cpp
auto authzMW = std::make_shared<AuthorizationMiddleware>(
    container.resolve<AuthorizationEngine>("authorizationEngine")
);
```

### 3. Protect Routes

#### Simple Permission Check

```cpp
// Require a single permission
RoutePermissions perms;
perms.requiredPermissions = {"posts.create"};

router->addRoute("POST", "/posts", "PostController", "create")
      ->setMiddleware(authzMW)
      ->setPermissions(perms);
```

#### Multiple Permissions (AND Logic)

```cpp
// User must have ALL permissions
RoutePermissions perms;
perms.requiredPermissions = {"posts.create", "posts.publish"};
perms.requireAll = true;  // AND logic (default)

router->addRoute("POST", "/posts/publish", "PostController", "publish")
      ->setMiddleware(authzMW)
      ->setPermissions(perms);
```

#### Multiple Permissions (OR Logic)

```cpp
// User needs ANY ONE permission
RoutePermissions perms;
perms.requiredPermissions = {"admin.access", "moderator.access"};
perms.requireAll = false;  // OR logic

router->addRoute("GET", "/moderate", "ModerateController", "index")
      ->setMiddleware(authzMW)
      ->setPermissions(perms);
```

#### Ownership-Based Authorization

```cpp
// Check if user owns the resource
RoutePermissions perms;
perms.requiredPermissions = {"posts.update"};
perms.checkOwnership = true;
perms.ownershipResourceType = "posts";
perms.ownershipResourceIdParam = "id";  // Route parameter name

router->addRoute("PUT", "/posts/:id", "PostController", "update")
      ->setMiddleware(authzMW)
      ->setPermissions(perms);
```

#### Custom Policy Evaluation

```cpp
// Apply custom policies
RoutePermissions perms;
perms.requiredPermissions = {"admin.access"};
perms.policies = {"business_hours", "ip_whitelist"};

router->addRoute("GET", "/admin/sensitive", "AdminController", "sensitive")
      ->setMiddleware(authzMW)
      ->setPermissions(perms);
```

#### Unprotected Routes

```cpp
// No permissions required - all authenticated users can access
RoutePermissions perms;  // Empty permissions

router->addRoute("GET", "/profile", "ProfileController", "show")
      ->setMiddleware(authzMW)
      ->setPermissions(perms);
```

## Middleware Ordering

**IMPORTANT**: AuthorizationMiddleware must be applied AFTER AuthenticationMiddleware:

```cpp
// Correct order
router->addRoute("GET", "/protected", "Controller", "action")
      ->setMiddleware(authenticationMW)  // First: authenticate
      ->setMiddleware(authzMW);           // Second: authorize
```

The authorization middleware expects the authenticated user to be available in the request (set by AuthenticationMiddleware).

## Manual Authorization Checks

Controllers can access the authorization engine for manual checks:

```cpp
class PostController : public BaseController {
public:
    void customAction() {
        // Get authorization engine from middleware
        auto authzEngine = _authzMiddleware->getEngine();
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        // Manual permission check
        if (!authzEngine->can(user->getId(), "posts.special")) {
            throw InsufficientPermissionsException("posts.special");
        }
        
        // Proceed with action
        // ...
    }
};
```

## Error Responses

### 401 Unauthorized

Returned when no authenticated user is found:

```json
{
    "success": false,
    "error": {
        "code": "unauthenticated",
        "message": "Authentication required"
    }
}
```

### 403 Forbidden

Returned when user lacks required permissions:

```json
{
    "success": false,
    "error": {
        "code": "insufficient_permissions",
        "message": "You do not have permission to perform this action"
    }
}
```

**Note**: Error messages do not reveal specific permission names for security reasons.

## Route Parameter Extraction

The middleware automatically extracts route parameters for ownership checks:

```cpp
// Route: /posts/:id/comments/:comment_id
RoutePermissions perms;
perms.checkOwnership = true;
perms.ownershipResourceType = "comments";
perms.ownershipResourceIdParam = "comment_id";  // Extracts from route params
```

The middleware looks for the parameter in the request's `route_params` attribute (set by FrontController).

## Complete Example

```cpp
void Application::bootstrap() {
    auto& container = getServiceContainer();
    
    // Register authorization services (see above)
    // ...
    
    // Create middleware
    auto authMW = std::make_shared<AuthenticationMiddleware>(
        container.resolve<AuthenticationService>("authenticationService"),
        container.resolve<SessionManager>("sessionManager")
    );
    
    auto authzMW = std::make_shared<AuthorizationMiddleware>(
        container.resolve<AuthorizationEngine>("authorizationEngine")
    );
    
    // Public routes (no auth required)
    router->addRoute("GET", "/", "HomeController", "index");
    router->addRoute("GET", "/about", "HomeController", "about");
    
    // Authenticated routes (no specific permissions)
    RoutePermissions profilePerms;
    router->addRoute("GET", "/profile", "ProfileController", "show")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(profilePerms);
    
    // Permission-protected routes
    RoutePermissions createPostPerms;
    createPostPerms.requiredPermissions = {"posts.create"};
    router->addRoute("POST", "/posts", "PostController", "create")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(createPostPerms);
    
    // Ownership-protected routes
    RoutePermissions editPostPerms;
    editPostPerms.requiredPermissions = {"posts.update"};
    editPostPerms.checkOwnership = true;
    editPostPerms.ownershipResourceType = "posts";
    editPostPerms.ownershipResourceIdParam = "id";
    router->addRoute("PUT", "/posts/:id", "PostController", "update")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(editPostPerms);
    
    // Admin routes with OR logic
    RoutePermissions adminPerms;
    adminPerms.requiredPermissions = {"admin.access", "superadmin.access"};
    adminPerms.requireAll = false;  // OR logic
    router->addRoute("GET", "/admin", "AdminController", "index")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(adminPerms);
}
```

## Best Practices

1. **Always apply AuthenticationMiddleware first**: Authorization requires an authenticated user
2. **Use unprotected routes for public content**: Empty permissions allow all authenticated users
3. **Prefer role-based permissions**: Assign permissions to roles, not individual users
4. **Use ownership checks for user-specific resources**: Posts, comments, documents, etc.
5. **Combine permissions and ownership**: Require both permission and ownership for sensitive operations
6. **Use custom policies for complex rules**: Business hours, IP restrictions, department checks, etc.
7. **Don't reveal permission details in errors**: The middleware automatically hides this information

## See Also

- `AuthorizationEngine` - Core authorization logic
- `PermissionRepository` - Permission and role management
- `PolicyEngine` - Custom policy evaluation
- `RoutePermissions` - Route permission configuration
- `AuthenticationMiddleware` - User authentication
