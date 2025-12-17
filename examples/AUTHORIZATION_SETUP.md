# Authorization Setup Guide

This guide provides step-by-step instructions for setting up the authorization system in the Poco Web Framework.

## Table of Contents

1. [Database Schema Setup](#database-schema-setup)
2. [Configuration Options](#configuration-options)
3. [Service Registration](#service-registration)
4. [Protecting Routes with Middleware](#protecting-routes-with-middleware)
5. [Manual Authorization Checks](#manual-authorization-checks)
6. [Complete Example](#complete-example)

## Database Schema Setup

### 1. Create Authorization Tables

The authorization system requires several database tables. Run the following SQL to create them:

```sql
-- Roles table
CREATE TABLE roles (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(255) UNIQUE NOT NULL,
    description TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_roles_name ON roles(name);

-- Permissions table
CREATE TABLE permissions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(255) UNIQUE NOT NULL,
    description TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_permissions_name ON permissions(name);

-- Role-Permission associations
CREATE TABLE role_permissions (
    role_id INTEGER NOT NULL,
    permission_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (role_id, permission_id),
    FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE,
    FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
);

-- User-Role assignments
CREATE TABLE user_roles (
    user_id INTEGER NOT NULL,
    role_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id, role_id),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE
);

CREATE INDEX idx_user_roles_user_id ON user_roles(user_id);

-- Direct user permissions
CREATE TABLE user_permissions (
    user_id INTEGER NOT NULL,
    permission_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id, permission_id),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
);

CREATE INDEX idx_user_permissions_user_id ON user_permissions(user_id);

-- Resource ownership tracking
CREATE TABLE resource_ownership (
    resource_type VARCHAR(255) NOT NULL,
    resource_id INTEGER NOT NULL,
    owner_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (resource_type, resource_id),
    FOREIGN KEY (owner_id) REFERENCES users(id) ON DELETE CASCADE
);

CREATE INDEX idx_resource_ownership_owner_id ON resource_ownership(owner_id);

-- Authorization audit log
CREATE TABLE authorization_audit_log (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER,
    username VARCHAR(255),
    permission VARCHAR(255) NOT NULL,
    resource_type VARCHAR(255),
    resource_id INTEGER,
    granted BOOLEAN NOT NULL,
    reason TEXT,
    ip_address VARCHAR(45),
    user_agent TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL
);

CREATE INDEX idx_audit_user_id ON authorization_audit_log(user_id);
CREATE INDEX idx_audit_permission ON authorization_audit_log(permission);
CREATE INDEX idx_audit_granted ON authorization_audit_log(granted);
CREATE INDEX idx_audit_created_at ON authorization_audit_log(created_at);
```

### 2. Seed Initial Roles and Permissions

Create some basic roles and permissions:

```sql
-- Insert basic roles
INSERT INTO roles (name, description) VALUES 
    ('admin', 'System administrator with full access'),
    ('editor', 'Content editor with create/update permissions'),
    ('viewer', 'Read-only access to content');

-- Insert basic permissions
INSERT INTO permissions (name, description) VALUES
    ('posts.create', 'Create new posts'),
    ('posts.read', 'Read posts'),
    ('posts.update', 'Update existing posts'),
    ('posts.delete', 'Delete posts'),
    ('users.manage', 'Manage user accounts'),
    ('admin.access', 'Access admin panel');

-- Assign permissions to roles
-- Admin gets all permissions
INSERT INTO role_permissions (role_id, permission_id)
SELECT r.id, p.id FROM roles r, permissions p WHERE r.name = 'admin';

-- Editor gets create, read, update
INSERT INTO role_permissions (role_id, permission_id)
SELECT r.id, p.id FROM roles r, permissions p 
WHERE r.name = 'editor' AND p.name IN ('posts.create', 'posts.read', 'posts.update');

-- Viewer gets read only
INSERT INTO role_permissions (role_id, permission_id)
SELECT r.id, p.id FROM roles r, permissions p 
WHERE r.name = 'viewer' AND p.name = 'posts.read';
```

## Configuration Options

### 1. Create Configuration File

Create `config/authorization.yaml`:

```yaml
authorization:
  # Cache settings
  cache:
    enabled: true
    ttl: 300              # Cache TTL in seconds (5 minutes)
    max_size: 10000       # Maximum cache entries
  
  # Audit logging settings
  audit:
    enabled: true
    log_granted: false    # Only log denials by default
    retention_days: 90    # Keep audit logs for 90 days
  
  # Permission settings
  permissions:
    separator: "."        # Permission name separator (e.g., "posts.create")
    default_permissions:  # Permissions granted to all authenticated users
      - "profile.read"
      - "profile.update"
  
  # Error message settings
  errors:
    verbose: false        # Set to true in development for detailed errors
```

### 2. Configuration Options Explained

#### Cache Settings

- **enabled**: Enable/disable authorization decision caching
- **ttl**: Time-to-live for cache entries in seconds
- **max_size**: Maximum number of entries in cache

#### Audit Settings

- **enabled**: Enable/disable audit logging
- **log_granted**: If true, log both granted and denied decisions; if false, only log denials
- **retention_days**: Number of days to keep audit logs before cleanup

#### Permission Settings

- **separator**: Character used to separate resource and action in permission names
- **default_permissions**: Permissions automatically granted to all authenticated users

#### Error Settings

- **verbose**: If true, include detailed permission information in error responses (development only)

## Service Registration

### 1. Register Authorization Services

In your `Application::setupServices()` method:

```cpp
void Application::setupServices() {
    auto& container = getServiceContainer();
    
    // Load authorization configuration
    auto config = ConfigLoader::load("config/authorization.yaml");
    auto authzConfig = AuthorizationConfig::load(config);
    
    // Register PermissionRepository
    container.registerService<PermissionRepository>("permissionRepository", [&]() {
        return std::make_shared<PermissionRepository>(
            container.resolve<DatabaseConnection>("database")
        );
    });
    
    // Register PolicyEngine with custom policies
    container.registerService<PolicyEngine>("policyEngine", []() {
        auto engine = std::make_shared<PolicyEngine>();
        
        // Register custom policies
        engine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
            auto now = Poco::DateTime();
            int hour = now.hour();
            return hour >= 9 && hour < 17;  // 9 AM to 5 PM
        });
        
        engine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
            auto userDept = ctx.user->getAttribute("department");
            auto resourceDept = ctx.resourceAttributes["department"];
            return userDept == resourceDept;
        });
        
        return engine;
    });
    
    // Register AuthorizationCache
    container.registerService<AuthorizationCache>("authorizationCache", [authzConfig]() {
        return std::make_shared<AuthorizationCache>(
            authzConfig.cacheTTL,
            authzConfig.cacheMaxSize
        );
    });
    
    // Register AuthorizationAuditor
    container.registerService<AuthorizationAuditor>("authorizationAuditor", [&, authzConfig]() {
        return std::make_shared<AuthorizationAuditor>(
            container.resolve<DatabaseConnection>("database"),
            authzConfig.auditEnabled,
            authzConfig.auditLogGranted
        );
    });
    
    // Register AuthorizationEngine
    container.registerService<AuthorizationEngine>("authorizationEngine", [&]() {
        return std::make_shared<AuthorizationEngine>(
            container.resolve<PermissionRepository>("permissionRepository"),
            container.resolve<PolicyEngine>("policyEngine"),
            container.resolve<AuthorizationCache>("authorizationCache"),
            container.resolve<AuthorizationAuditor>("authorizationAuditor")
        );
    });
}
```

### 2. Service Dependencies

The authorization services have the following dependencies:

- **PermissionRepository**: Requires `DatabaseConnection`
- **PolicyEngine**: No dependencies (standalone)
- **AuthorizationCache**: No dependencies (standalone)
- **AuthorizationAuditor**: Requires `DatabaseConnection`
- **AuthorizationEngine**: Requires all of the above

## Protecting Routes with Middleware

### 1. Basic Route Protection

Protect a route with a single permission:

```cpp
void Application::setupRoutes() {
    auto& router = getRouter();
    auto& container = getServiceContainer();
    
    // Create authorization middleware
    auto authzMW = std::make_shared<AuthorizationMiddleware>(
        container.resolve<AuthorizationEngine>("authorizationEngine")
    );
    
    // Protect admin routes
    RoutePermissions adminPerms;
    adminPerms.requiredPermissions = {"admin.access"};
    
    router.addRoute("GET", "/admin/dashboard", "AdminController", "dashboard")
          ->setMiddleware(authzMW)
          ->setPermissions(adminPerms);
}
```

### 2. Multiple Permissions with AND Logic

Require ALL permissions:

```cpp
// User must have BOTH permissions
RoutePermissions strictPerms;
strictPerms.requiredPermissions = {"posts.update", "posts.publish"};
strictPerms.requireAll = true;  // AND logic (default)

router.addRoute("POST", "/posts/:id/publish", "PostController", "publish")
      ->setMiddleware(authzMW)
      ->setPermissions(strictPerms);
```

### 3. Multiple Permissions with OR Logic

Require ANY permission:

```cpp
// User needs EITHER permission
RoutePermissions flexiblePerms;
flexiblePerms.requiredPermissions = {"moderator.access", "admin.access"};
flexiblePerms.requireAll = false;  // OR logic

router.addRoute("GET", "/moderate", "ModerateController", "index")
      ->setMiddleware(authzMW)
      ->setPermissions(flexiblePerms);
```

### 4. Ownership-Based Protection

Verify resource ownership:

```cpp
// User must own the post to update it
RoutePermissions ownershipPerms;
ownershipPerms.requiredPermissions = {"posts.update"};
ownershipPerms.checkOwnership = true;
ownershipPerms.ownershipResourceType = "posts";
ownershipPerms.ownershipResourceIdParam = "id";  // Route parameter name

router.addRoute("PUT", "/posts/:id", "PostController", "update")
      ->setMiddleware(authzMW)
      ->setPermissions(ownershipPerms);
```

### 5. Policy-Based Protection

Use custom policies:

```cpp
// Require business hours policy
RoutePermissions policyPerms;
policyPerms.requiredPermissions = {"reports.generate"};
policyPerms.policies = {"business_hours"};

router.addRoute("POST", "/reports/generate", "ReportController", "generate")
      ->setMiddleware(authzMW)
      ->setPermissions(policyPerms);
```

### 6. Middleware Ordering

Authorization middleware must run AFTER authentication:

```cpp
// Correct order: Authentication -> Authorization -> Controller
router.addRoute("GET", "/protected", "ProtectedController", "index")
      ->setMiddleware(authenticationMW)  // First: verify identity
      ->setMiddleware(authzMW)           // Second: check permissions
      ->setPermissions(perms);
```

## Manual Authorization Checks

### 1. Basic Permission Check

Check if user has a permission:

```cpp
class PostController : public BaseController {
public:
    void create() {
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        // Check permission
        if (!authzEngine->can(user->getId(), "posts.create")) {
            throw InsufficientPermissionsException("posts.create");
        }
        
        // Proceed with creation
        // ...
    }
};
```

### 2. Resource-Specific Check

Check permission for a specific resource:

```cpp
void update() {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto user = AuthenticationMiddleware::getUser(*_request);
    int postId = std::stoi(_request->getRouteParam("id"));
    
    // Check permission with resource
    if (!authzEngine->can(user->getId(), "posts.update", "posts", postId)) {
        throw InsufficientPermissionsException("posts.update");
    }
    
    // Proceed with update
    // ...
}
```

### 3. Check Multiple Permissions (OR Logic)

Check if user has ANY of the permissions:

```cpp
void moderate() {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto user = AuthenticationMiddleware::getUser(*_request);
    
    // Check if user has any moderator permission
    std::vector<std::string> moderatorPerms = {
        "moderator.access",
        "admin.access"
    };
    
    if (!authzEngine->canAny(user->getId(), moderatorPerms)) {
        throw InsufficientPermissionsException("moderator access");
    }
    
    // Proceed with moderation
    // ...
}
```

### 4. Check Multiple Permissions (AND Logic)

Check if user has ALL permissions:

```cpp
void publishPost() {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto user = AuthenticationMiddleware::getUser(*_request);
    
    // Check if user has all required permissions
    std::vector<std::string> requiredPerms = {
        "posts.update",
        "posts.publish"
    };
    
    if (!authzEngine->canAll(user->getId(), requiredPerms)) {
        throw InsufficientPermissionsException("publish post");
    }
    
    // Proceed with publishing
    // ...
}
```

### 5. Ownership Check

Verify resource ownership:

```cpp
void deletePost() {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto user = AuthenticationMiddleware::getUser(*_request);
    int postId = std::stoi(_request->getRouteParam("id"));
    
    // Check ownership
    if (!authzEngine->owns(user->getId(), "posts", postId)) {
        throw InsufficientPermissionsException("delete post");
    }
    
    // Proceed with deletion
    // ...
}
```

### 6. Policy-Based Check

Check custom policy:

```cpp
void generateReport() {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto user = AuthenticationMiddleware::getUser(*_request);
    
    // Create authorization context
    AuthorizationContext context;
    context.user = user;
    context.permission = Permission("reports.generate");
    context.ipAddress = _request->getClientIP();
    context.userAgent = _request->getHeader("User-Agent");
    
    // Check policy
    if (!authzEngine->satisfiesPolicy("business_hours", context)) {
        _response->setStatus(403);
        _response->json({
            {"success", false},
            {"error", "Reports can only be generated during business hours"}
        });
        return;
    }
    
    // Proceed with report generation
    // ...
}
```

### 7. Full Authorization Context

Use complete authorization context for complex checks:

```cpp
void complexCheck() {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto user = AuthenticationMiddleware::getUser(*_request);
    
    // Build full context
    AuthorizationContext context;
    context.user = user;
    context.permission = Permission("documents.update");
    context.resourceType = "documents";
    context.resourceId = 123;
    context.resourceAttributes = {
        {"department", "engineering"},
        {"classification", "confidential"}
    };
    context.ipAddress = _request->getClientIP();
    context.userAgent = _request->getHeader("User-Agent");
    context.requestData = _request->getAllParams();
    context.timestamp = Poco::DateTime();
    
    // Make authorization decision
    auto decision = authzEngine->authorize(context);
    
    if (!decision.granted) {
        throw InsufficientPermissionsException(decision.reason);
    }
    
    // Proceed with action
    // ...
}
```

## Complete Example

Here's a complete example showing all components working together:

```cpp
// Application.cpp
#include "Application.h"
#include "AuthorizationEngine.h"
#include "AuthorizationMiddleware.h"
#include "PermissionRepository.h"
#include "PolicyEngine.h"
#include "AuthorizationCache.h"
#include "AuthorizationAuditor.h"

void Application::setupServices() {
    auto& container = getServiceContainer();
    
    // Load configuration
    auto config = ConfigLoader::load("config/authorization.yaml");
    auto authzConfig = AuthorizationConfig::load(config);
    
    // Register authorization services
    container.registerService<PermissionRepository>("permissionRepository", [&]() {
        return std::make_shared<PermissionRepository>(
            container.resolve<DatabaseConnection>("database")
        );
    });
    
    container.registerService<PolicyEngine>("policyEngine", []() {
        auto engine = std::make_shared<PolicyEngine>();
        
        // Business hours policy
        engine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
            auto now = Poco::DateTime();
            int hour = now.hour();
            return hour >= 9 && hour < 17;
        });
        
        // Same department policy
        engine->registerPolicy("same_department", [](const AuthorizationContext& ctx) {
            auto userDept = ctx.user->getAttribute("department");
            auto resourceDept = ctx.resourceAttributes["department"];
            return userDept == resourceDept;
        });
        
        return engine;
    });
    
    container.registerService<AuthorizationCache>("authorizationCache", [authzConfig]() {
        return std::make_shared<AuthorizationCache>(
            authzConfig.cacheTTL,
            authzConfig.cacheMaxSize
        );
    });
    
    container.registerService<AuthorizationAuditor>("authorizationAuditor", [&, authzConfig]() {
        return std::make_shared<AuthorizationAuditor>(
            container.resolve<DatabaseConnection>("database"),
            authzConfig.auditEnabled,
            authzConfig.auditLogGranted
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
}

void Application::setupRoutes() {
    auto& router = getRouter();
    auto& container = getServiceContainer();
    
    // Create middleware
    auto authMW = std::make_shared<AuthenticationMiddleware>(
        container.resolve<AuthenticationService>("authenticationService")
    );
    auto authzMW = std::make_shared<AuthorizationMiddleware>(
        container.resolve<AuthorizationEngine>("authorizationEngine")
    );
    
    // Public routes (no authentication required)
    router.addRoute("GET", "/", "HomeController", "index");
    router.addRoute("GET", "/about", "HomeController", "about");
    
    // Protected routes (authentication required, no specific permissions)
    router.addRoute("GET", "/dashboard", "DashboardController", "index")
          ->setMiddleware(authMW);
    
    // Admin routes (requires admin.access permission)
    RoutePermissions adminPerms;
    adminPerms.requiredPermissions = {"admin.access"};
    
    router.addRoute("GET", "/admin/users", "AdminController", "listUsers")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(adminPerms);
    
    // Post management (various permissions)
    RoutePermissions createPerms;
    createPerms.requiredPermissions = {"posts.create"};
    
    router.addRoute("POST", "/posts", "PostController", "create")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(createPerms);
    
    // Update requires ownership
    RoutePermissions updatePerms;
    updatePerms.requiredPermissions = {"posts.update"};
    updatePerms.checkOwnership = true;
    updatePerms.ownershipResourceType = "posts";
    updatePerms.ownershipResourceIdParam = "id";
    
    router.addRoute("PUT", "/posts/:id", "PostController", "update")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(updatePerms);
    
    // Delete requires ownership OR admin
    RoutePermissions deletePerms;
    deletePerms.requiredPermissions = {"posts.delete", "admin.access"};
    deletePerms.requireAll = false;  // OR logic
    
    router.addRoute("DELETE", "/posts/:id", "PostController", "delete")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(deletePerms);
    
    // Moderation (moderator OR admin)
    RoutePermissions moderatePerms;
    moderatePerms.requiredPermissions = {"moderator.access", "admin.access"};
    moderatePerms.requireAll = false;
    
    router.addRoute("GET", "/moderate", "ModerateController", "index")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(moderatePerms);
}

// PostController.cpp
class PostController : public BaseController {
public:
    void create() {
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto permRepo = _container->resolve<PermissionRepository>("permissionRepository");
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        // Permission already checked by middleware, proceed with creation
        auto title = _request->getParam("title");
        auto content = _request->getParam("content");
        
        // Create post
        int postId = createPostInDatabase(title, content, user->getId());
        
        // Set ownership
        permRepo->setResourceOwner("posts", postId, user->getId());
        
        _response->json({
            {"success", true},
            {"post_id", postId}
        });
    }
    
    void update() {
        auto user = AuthenticationMiddleware::getUser(*_request);
        int postId = std::stoi(_request->getRouteParam("id"));
        
        // Permission and ownership already checked by middleware
        auto title = _request->getParam("title");
        auto content = _request->getParam("content");
        
        // Update post
        updatePostInDatabase(postId, title, content);
        
        _response->json({
            {"success", true}
        });
    }
    
    void delete() {
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto user = AuthenticationMiddleware::getUser(*_request);
        int postId = std::stoi(_request->getRouteParam("id"));
        
        // Additional check: if not admin, must be owner
        bool isAdmin = authzEngine->can(user->getId(), "admin.access");
        bool isOwner = authzEngine->owns(user->getId(), "posts", postId);
        
        if (!isAdmin && !isOwner) {
            throw InsufficientPermissionsException("delete post");
        }
        
        // Delete post
        deletePostFromDatabase(postId);
        
        _response->json({
            {"success", true}
        });
    }
};
```

## Next Steps

1. **Test Your Setup**: Create test users with different roles and verify permissions work correctly
2. **Review Audit Logs**: Check the `authorization_audit_log` table to see authorization decisions
3. **Monitor Cache Performance**: Use `AuthorizationCache::hitRate()` to monitor cache effectiveness
4. **Create Custom Policies**: Implement business-specific authorization logic using the PolicyEngine
5. **Review Best Practices**: Read the [Authorization Best Practices Guide](AUTHORIZATION_BEST_PRACTICES.md)

## See Also

- [Authorization API Documentation](AUTHORIZATION_API.md)
- [Authorization Best Practices](AUTHORIZATION_BEST_PRACTICES.md)
- [Authorization Scenarios](AUTHORIZATION_SCENARIOS.md)
- [Authorization Policies Guide](AUTHORIZATION_POLICIES.md)
- [Authorization Middleware Setup](AUTHORIZATION_MIDDLEWARE_SETUP.md)

## Troubleshooting

### Common Issues

**Issue**: Authorization always denies access
- **Solution**: Verify user is authenticated before authorization middleware runs
- **Solution**: Check that roles and permissions are properly assigned in database
- **Solution**: Enable verbose errors in development to see detailed permission information

**Issue**: Cache not invalidating
- **Solution**: Ensure you call `invalidateUser()` after changing user permissions
- **Solution**: Call `invalidatePermission()` after changing role permissions
- **Solution**: Check cache TTL settings in configuration

**Issue**: Audit logs not being created
- **Solution**: Verify `audit.enabled` is true in configuration
- **Solution**: Check database connection and table permissions
- **Solution**: Review application logs for audit errors

**Issue**: Ownership checks failing
- **Solution**: Verify `resource_ownership` table has correct entries
- **Solution**: Ensure ownership is set when resources are created
- **Solution**: Check that resource type and ID match exactly

**Issue**: Policies not being evaluated
- **Solution**: Verify policy is registered before use
- **Solution**: Check policy function for exceptions
- **Solution**: Review policy evaluation logs
