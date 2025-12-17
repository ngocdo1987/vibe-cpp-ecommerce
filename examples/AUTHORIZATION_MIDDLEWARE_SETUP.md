# Authorization Middleware Setup Guide

This guide explains how to configure authorization middleware with routes in the Poco Web Framework.

## Overview

Authorization middleware intercepts requests to check permissions before allowing access to protected routes. It integrates seamlessly with the authentication middleware to provide complete access control.

## Prerequisites

1. Application must be initialized with authorization services registered
2. Authentication middleware must be configured (authorization requires authenticated users)
3. Database schema must include authorization tables (roles, permissions, etc.)

## Basic Setup

### 1. Get Required Services

```cpp
// Get the service container
auto container = app.getServiceContainer();

// Get the authorization engine
auto authzEngine = container->resolve<AuthorizationEngine>("authorizationEngine");

// Create authentication middleware (must come before authorization)
auto authMiddleware = std::make_shared<AuthenticationMiddleware>(
    container->resolve<AuthenticationService>("authenticationService")
);

// Create authorization middleware
auto authzMiddleware = std::make_shared<AuthorizationMiddleware>(authzEngine);
```

### 2. Configure Route Permissions

```cpp
// Create permission configuration
RoutePermissions permissions;
permissions.requiredPermissions = {"posts.create"};
permissions.requireAll = true;  // AND logic (default)

// Set permissions on middleware
authzMiddleware->setPermissions(permissions);
```

### 3. Apply Middleware to Route

```cpp
// Register route with both authentication and authorization middleware
app.route("POST", "/posts", "PostController", "create", {
    // Authentication middleware (first)
    [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
        return authMiddleware->handleRequest(req, res);
    },
    // Authorization middleware (second)
    [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
        return authzMiddleware->handleRequest(req, res);
    }
});
```

## Permission Configuration Options

### Single Permission (AND Logic)

Requires the user to have a specific permission:

```cpp
RoutePermissions perms;
perms.requiredPermissions = {"admin.access"};
perms.requireAll = true;  // Default, can be omitted
```

### Multiple Permissions (AND Logic)

Requires the user to have ALL specified permissions:

```cpp
RoutePermissions perms;
perms.requiredPermissions = {"posts.create", "posts.publish"};
perms.requireAll = true;  // User must have BOTH permissions
```

### Multiple Permissions (OR Logic)

Requires the user to have ANY ONE of the specified permissions:

```cpp
RoutePermissions perms;
perms.requiredPermissions = {"admin.access", "moderator.access"};
perms.requireAll = false;  // User needs EITHER permission
```

### Ownership-Based Authorization

Requires the user to own the resource being accessed:

```cpp
RoutePermissions perms;
perms.requiredPermissions = {"posts.update"};
perms.checkOwnership = true;
perms.ownershipResourceType = "posts";
perms.ownershipResourceIdParam = "id";  // Extract from route parameter :id
```

The middleware will:
1. Extract the resource ID from the route parameter (e.g., `/posts/:id`)
2. Check if the user has the required permission
3. Verify that the user owns the resource
4. Deny access if either check fails

### Policy-Based Authorization

Apply custom policies in addition to permission checks:

```cpp
RoutePermissions perms;
perms.requiredPermissions = {"reports.view"};
perms.policies = {"business_hours", "ip_whitelist"};  // Custom policies
```

The middleware will:
1. Check if the user has the required permissions
2. Evaluate all specified policies
3. Grant access only if both permissions and policies pass

## Complete Examples

### Example 1: Admin Dashboard

```cpp
// Admin dashboard - requires admin.access permission
RoutePermissions adminPerms;
adminPerms.requiredPermissions = {"admin.access"};

authzMiddleware->setPermissions(adminPerms);

app.route("GET", "/admin/dashboard", "AdminController", "dashboard", {
    [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
        return authMiddleware->handleRequest(req, res);
    },
    [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
        return authzMiddleware->handleRequest(req, res);
    }
});
```

### Example 2: Content Moderation (OR Logic)

```cpp
// Moderation - requires moderator.access OR admin.access
RoutePermissions moderatePerms;
moderatePerms.requiredPermissions = {"moderator.access", "admin.access"};
moderatePerms.requireAll = false;  // OR logic

authzMiddleware->setPermissions(moderatePerms);

app.route("GET", "/moderate", "AdminController", "moderate", {
    [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
        return authMiddleware->handleRequest(req, res);
    },
    [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
        return authzMiddleware->handleRequest(req, res);
    }
});
```

### Example 3: Edit Post (Ownership)

```cpp
// Edit post - requires posts.update permission AND ownership
RoutePermissions postEditPerms;
postEditPerms.requiredPermissions = {"posts.update"};
postEditPerms.checkOwnership = true;
postEditPerms.ownershipResourceType = "posts";
postEditPerms.ownershipResourceIdParam = "id";

authzMiddleware->setPermissions(postEditPerms);

app.route("PUT", "/posts/:id", "PostController", "edit", {
    [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
        return authMiddleware->handleRequest(req, res);
    },
    [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
        return authzMiddleware->handleRequest(req, res);
    }
});
```

### Example 4: Business Hours Only (Policy)

```cpp
// Reports - requires reports.view permission AND business_hours policy
RoutePermissions reportPerms;
reportPerms.requiredPermissions = {"reports.view"};
reportPerms.policies = {"business_hours"};

authzMiddleware->setPermissions(reportPerms);

app.route("GET", "/reports", "AdminController", "viewReports", {
    [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
        return authMiddleware->handleRequest(req, res);
    },
    [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
        return authzMiddleware->handleRequest(req, res);
    }
});
```

## Manual Authorization Checks

For more complex authorization logic, you can perform manual checks in your controllers:

```cpp
class PostController : public BaseController {
public:
    void edit(const std::map<std::string, std::string>& params) {
        // Get authorization engine from service container
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        
        // Get authenticated user
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        // Get post ID from route parameters
        int postId = std::stoi(params.at("id"));
        
        // Manual authorization check
        if (!authzEngine->can(user->getId(), "posts.update", "posts", postId)) {
            _response->setStatus(403);
            _response->setContentType("application/json");
            _response->setBody(R"({"error": "Insufficient permissions"})");
            return;
        }
        
        // Proceed with edit logic
        // ...
    }
};
```

### Available Manual Check Methods

```cpp
// Simple permission check
bool canCreate = authzEngine->can(userId, "posts.create");

// Permission check with resource (includes ownership)
bool canUpdate = authzEngine->can(userId, "posts.update", "posts", 123);

// Check if user has ANY of multiple permissions (OR logic)
std::vector<std::string> perms = {"admin.access", "moderator.access"};
bool hasAny = authzEngine->canAny(userId, perms);

// Check if user has ALL of multiple permissions (AND logic)
std::vector<std::string> required = {"posts.create", "posts.publish"};
bool hasAll = authzEngine->canAll(userId, required);

// Check resource ownership
bool ownsPost = authzEngine->owns(userId, "posts", 123);

// Check if user satisfies a policy
AuthorizationContext context;
context.user = user;
context.permission = Permission("reports.view");
bool satisfiesPolicy = authzEngine->satisfiesPolicy("business_hours", context);
```

## Middleware Ordering

**CRITICAL**: Authorization middleware MUST come after authentication middleware:

```cpp
app.route("GET", "/protected", "Controller", "action", {
    authMiddleware,   // 1. Authentication (FIRST)
    authzMiddleware   // 2. Authorization (SECOND)
});
```

If authorization middleware runs before authentication, it will fail because there's no authenticated user to check permissions for.

## Error Responses

### 401 Unauthorized (Authentication Failed)

Returned by authentication middleware when user is not authenticated:

```json
{
    "success": false,
    "error": {
        "code": "unauthorized",
        "message": "Authentication required"
    }
}
```

### 403 Forbidden (Authorization Failed)

Returned by authorization middleware when user lacks required permissions:

```json
{
    "success": false,
    "error": {
        "code": "insufficient_permissions",
        "message": "You do not have permission to perform this action"
    }
}
```

In development mode with `verboseErrors: true`, additional details are included:

```json
{
    "success": false,
    "error": {
        "code": "insufficient_permissions",
        "message": "You do not have permission to perform this action",
        "details": {
            "required_permissions": ["posts.delete"],
            "user_permissions": ["posts.read", "posts.create"],
            "user_roles": ["editor"]
        }
    }
}
```

## Best Practices

1. **Always chain authentication before authorization**: Users must be authenticated before checking permissions

2. **Use OR logic sparingly**: AND logic (requireAll=true) is more secure and easier to reason about

3. **Prefer role-based permissions over direct permissions**: Roles are easier to manage at scale

4. **Use ownership checks for user-generated content**: Ensures users can only modify their own resources

5. **Leverage policies for complex business rules**: Keep permission checks simple and use policies for time-based, location-based, or context-dependent rules

6. **Test authorization thoroughly**: Verify both positive (authorized) and negative (unauthorized) cases

7. **Monitor audit logs**: Regularly review authorization denials for security issues

8. **Use manual checks for complex logic**: When middleware isn't flexible enough, use manual checks in controllers

## Configuration

Authorization behavior can be configured in `config/authorization.yaml`:

```yaml
authorization:
  cache:
    enabled: true
    ttl: 300  # 5 minutes
    max_size: 10000
  
  audit:
    enabled: true
    log_granted: false  # Only log denials
    retention_days: 90
  
  permissions:
    separator: "."
    default_permissions:
      - "profile.read"
      - "profile.update"
  
  errors:
    verbose: false  # Set to true in development
```

## Troubleshooting

### Issue: 401 instead of 403

**Cause**: Authentication middleware is rejecting the request before authorization runs

**Solution**: Ensure user is properly authenticated with valid session/token

### Issue: 403 for valid permissions

**Cause**: Cache may be stale, or permissions not properly assigned

**Solution**: 
- Check user's roles and permissions in database
- Clear authorization cache
- Verify permission names match exactly (case-sensitive)

### Issue: Ownership checks always fail

**Cause**: Resource ownership not recorded in database

**Solution**: Ensure `setResourceOwner()` is called when resources are created

### Issue: Policies always deny

**Cause**: Policy evaluation throwing exception or returning false

**Solution**: Check policy logic and ensure all required context is available

## See Also

- [Authorization Policies Example](./authorization_policies_example.cpp)
- [Authorization Scenarios Example](./authorization_scenarios_example.cpp)
- [Authorization API Documentation](../src/AUTHORIZATIONMIDDLEWARE_USAGE.md)
