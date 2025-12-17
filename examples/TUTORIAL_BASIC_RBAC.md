# Tutorial: Basic RBAC Setup

This tutorial walks you through setting up Role-Based Access Control (RBAC) from scratch in the Poco Web Framework. By the end, you'll have a working blog application with three user roles: admin, editor, and viewer.

## What You'll Learn

- How to create roles and permissions
- How to assign permissions to roles
- How to assign roles to users
- How to check permissions in your application
- How to protect routes with authorization middleware

## Prerequisites

- Poco Web Framework installed and configured
- Database connection set up
- Authentication system configured
- Basic understanding of C++ and web development

## Step 1: Set Up the Database Schema

First, create the authorization tables in your database.

### Create the SQL File

Create a file `setup_authorization.sql`:

```sql
-- Roles table
CREATE TABLE IF NOT EXISTS roles (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(255) UNIQUE NOT NULL,
    description TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- Permissions table
CREATE TABLE IF NOT EXISTS permissions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(255) UNIQUE NOT NULL,
    description TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- Role-Permission associations
CREATE TABLE IF NOT EXISTS role_permissions (
    role_id INTEGER NOT NULL,
    permission_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (role_id, permission_id),
    FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE,
    FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
);

-- User-Role assignments
CREATE TABLE IF NOT EXISTS user_roles (
    user_id INTEGER NOT NULL,
    role_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id, role_id),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE
);

-- Create indexes for performance
CREATE INDEX IF NOT EXISTS idx_roles_name ON roles(name);
CREATE INDEX IF NOT EXISTS idx_permissions_name ON permissions(name);
CREATE INDEX IF NOT EXISTS idx_user_roles_user_id ON user_roles(user_id);
```

### Run the SQL

```bash
sqlite3 your_database.db < setup_authorization.sql
```

## Step 2: Configure Authorization Settings

Create a configuration file for authorization settings.

### Create config/authorization.yaml

```yaml
authorization:
  # Cache settings for performance
  cache:
    enabled: true
    ttl: 300              # 5 minutes
    max_size: 10000
  
  # Audit logging
  audit:
    enabled: true
    log_granted: false    # Only log denials
    retention_days: 90
  
  # Permission naming
  permissions:
    separator: "."
    default_permissions: []
  
  # Error messages
  errors:
    verbose: false        # Set true in development
```

## Step 3: Register Authorization Services

In your `Application.cpp`, register the authorization services in the service container.

```cpp
#include "Application.h"
#include "PermissionRepository.h"
#include "PolicyEngine.h"
#include "AuthorizationCache.h"
#include "AuthorizationAuditor.h"
#include "AuthorizationEngine.h"
#include "AuthorizationMiddleware.h"
#include "AuthorizationConfig.h"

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
    
    // Register PolicyEngine (we'll add policies later)
    container.registerService<PolicyEngine>("policyEngine", []() {
        return std::make_shared<PolicyEngine>();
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

## Step 4: Create Roles and Permissions

Create a setup script to initialize your roles and permissions.

### Create setup_roles.cpp

```cpp
#include "Application.h"
#include "PermissionRepository.h"
#include <iostream>

int main() {
    // Initialize application
    Application app;
    app.initialize();
    
    auto& container = app.getServiceContainer();
    auto permRepo = container.resolve<PermissionRepository>("permissionRepository");
    
    std::cout << "Setting up roles and permissions..." << std::endl;
    
    // Create roles
    auto adminRole = permRepo->createRole("admin", "Administrator with full access");
    auto editorRole = permRepo->createRole("editor", "Can create and edit posts");
    auto viewerRole = permRepo->createRole("viewer", "Read-only access");
    
    std::cout << "Created roles: admin, editor, viewer" << std::endl;
    
    // Define permissions
    std::vector<Permission> postPermissions = {
        Permission("posts.create", "Create new posts"),
        Permission("posts.read", "Read posts"),
        Permission("posts.update", "Update posts"),
        Permission("posts.delete", "Delete posts"),
        Permission("posts.publish", "Publish posts")
    };
    
    // Admin gets all permissions
    for (const auto& perm : postPermissions) {
        permRepo->addPermissionToRole(adminRole->getId(), perm);
    }
    std::cout << "Admin: granted all permissions" << std::endl;
    
    // Editor can create, read, update, and publish
    permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.create"));
    permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.read"));
    permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.update"));
    permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.publish"));
    std::cout << "Editor: granted create, read, update, publish" << std::endl;
    
    // Viewer can only read
    permRepo->addPermissionToRole(viewerRole->getId(), Permission("posts.read"));
    std::cout << "Viewer: granted read only" << std::endl;
    
    std::cout << "Setup complete!" << std::endl;
    
    return 0;
}
```

### Compile and Run

```bash
g++ -o setup_roles setup_roles.cpp -lPocoFoundation -lPocoData -lPocoDataSQLite
./setup_roles
```

## Step 5: Assign Roles to Users

Now assign roles to your users. You can do this programmatically or through an admin interface.

### Example: Assign Roles

```cpp
#include "PermissionRepository.h"

void assignUserRoles() {
    auto permRepo = container.resolve<PermissionRepository>("permissionRepository");
    
    // Get roles
    auto adminRole = permRepo->findRoleByName("admin");
    auto editorRole = permRepo->findRoleByName("editor");
    auto viewerRole = permRepo->findRoleByName("viewer");
    
    // Assign roles to users (assuming you have user IDs)
    int adminUserId = 1;
    int editorUserId = 2;
    int viewerUserId = 3;
    
    permRepo->assignRoleToUser(adminUserId, adminRole->getId());
    std::cout << "User " << adminUserId << " is now an admin" << std::endl;
    
    permRepo->assignRoleToUser(editorUserId, editorRole->getId());
    std::cout << "User " << editorUserId << " is now an editor" << std::endl;
    
    permRepo->assignRoleToUser(viewerUserId, viewerRole->getId());
    std::cout << "User " << viewerUserId << " is now a viewer" << std::endl;
}
```

## Step 6: Protect Routes with Middleware

Now protect your routes using authorization middleware.

### Update Application::setupRoutes()

```cpp
void Application::setupRoutes() {
    auto& router = getRouter();
    auto& container = getServiceContainer();
    
    // Get middleware
    auto authMW = std::make_shared<AuthenticationMiddleware>(
        container.resolve<AuthenticationService>("authenticationService")
    );
    auto authzMW = std::make_shared<AuthorizationMiddleware>(
        container.resolve<AuthorizationEngine>("authorizationEngine")
    );
    
    // Public routes (no authentication)
    router.addRoute("GET", "/", "HomeController", "index");
    router.addRoute("GET", "/posts", "PostController", "list");
    router.addRoute("GET", "/posts/:id", "PostController", "show");
    
    // Protected: Create post (requires posts.create permission)
    RoutePermissions createPerms;
    createPerms.requiredPermissions = {"posts.create"};
    
    router.addRoute("GET", "/posts/new", "PostController", "newForm")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(createPerms);
    
    router.addRoute("POST", "/posts", "PostController", "create")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(createPerms);
    
    // Protected: Update post (requires posts.update permission)
    RoutePermissions updatePerms;
    updatePerms.requiredPermissions = {"posts.update"};
    
    router.addRoute("GET", "/posts/:id/edit", "PostController", "editForm")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(updatePerms);
    
    router.addRoute("PUT", "/posts/:id", "PostController", "update")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(updatePerms);
    
    // Protected: Delete post (requires posts.delete permission)
    RoutePermissions deletePerms;
    deletePerms.requiredPermissions = {"posts.delete"};
    
    router.addRoute("DELETE", "/posts/:id", "PostController", "delete")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(deletePerms);
    
    // Protected: Publish post (requires posts.publish permission)
    RoutePermissions publishPerms;
    publishPerms.requiredPermissions = {"posts.publish"};
    
    router.addRoute("POST", "/posts/:id/publish", "PostController", "publish")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(publishPerms);
}
```

## Step 7: Implement Controller Logic

Create your PostController with authorization checks.

### PostController.h

```cpp
#ifndef POSTCONTROLLER_H
#define POSTCONTROLLER_H

#include "BaseController.h"

class PostController : public BaseController {
public:
    void list();
    void show();
    void newForm();
    void create();
    void editForm();
    void update();
    void delete_();
    void publish();
};

#endif
```

### PostController.cpp

```cpp
#include "PostController.h"
#include "AuthenticationMiddleware.h"
#include "AuthorizationEngine.h"

void PostController::list() {
    // Public - anyone can view list
    _response->json({
        {"posts", getAllPosts()}
    });
}

void PostController::show() {
    // Public - anyone can view a post
    int postId = std::stoi(_request->getRouteParam("id"));
    _response->json({
        {"post", getPost(postId)}
    });
}

void PostController::newForm() {
    // Protected by middleware - only users with posts.create can access
    _response->render("posts/new.html");
}

void PostController::create() {
    // Protected by middleware - only users with posts.create can access
    auto user = AuthenticationMiddleware::getUser(*_request);
    
    auto title = _request->getParam("title");
    auto content = _request->getParam("content");
    
    // Create the post
    int postId = createPostInDatabase(title, content, user->getId());
    
    _response->json({
        {"success", true},
        {"post_id", postId},
        {"message", "Post created successfully"}
    });
}

void PostController::editForm() {
    // Protected by middleware - only users with posts.update can access
    int postId = std::stoi(_request->getRouteParam("id"));
    
    _response->render("posts/edit.html", {
        {"post", getPost(postId)}
    });
}

void PostController::update() {
    // Protected by middleware - only users with posts.update can access
    int postId = std::stoi(_request->getRouteParam("id"));
    
    auto title = _request->getParam("title");
    auto content = _request->getParam("content");
    
    // Update the post
    updatePostInDatabase(postId, title, content);
    
    _response->json({
        {"success", true},
        {"message", "Post updated successfully"}
    });
}

void PostController::delete_() {
    // Protected by middleware - only users with posts.delete can access
    int postId = std::stoi(_request->getRouteParam("id"));
    
    // Delete the post
    deletePostFromDatabase(postId);
    
    _response->json({
        {"success", true},
        {"message", "Post deleted successfully"}
    });
}

void PostController::publish() {
    // Protected by middleware - only users with posts.publish can access
    int postId = std::stoi(_request->getRouteParam("id"));
    
    // Publish the post
    publishPostInDatabase(postId);
    
    _response->json({
        {"success", true},
        {"message", "Post published successfully"}
    });
}
```

## Step 8: Test Your Authorization

Test that your authorization is working correctly.

### Test Script

```cpp
#include "Application.h"
#include "AuthorizationEngine.h"
#include <iostream>

int main() {
    Application app;
    app.initialize();
    
    auto& container = app.getServiceContainer();
    auto authzEngine = container.resolve<AuthorizationEngine>("authorizationEngine");
    
    // Test user IDs (from your database)
    int adminUserId = 1;
    int editorUserId = 2;
    int viewerUserId = 3;
    
    std::cout << "Testing authorization..." << std::endl << std::endl;
    
    // Test admin permissions
    std::cout << "Admin user:" << std::endl;
    std::cout << "  Can create posts: " << authzEngine->can(adminUserId, "posts.create") << std::endl;
    std::cout << "  Can read posts: " << authzEngine->can(adminUserId, "posts.read") << std::endl;
    std::cout << "  Can update posts: " << authzEngine->can(adminUserId, "posts.update") << std::endl;
    std::cout << "  Can delete posts: " << authzEngine->can(adminUserId, "posts.delete") << std::endl;
    std::cout << "  Can publish posts: " << authzEngine->can(adminUserId, "posts.publish") << std::endl;
    std::cout << std::endl;
    
    // Test editor permissions
    std::cout << "Editor user:" << std::endl;
    std::cout << "  Can create posts: " << authzEngine->can(editorUserId, "posts.create") << std::endl;
    std::cout << "  Can read posts: " << authzEngine->can(editorUserId, "posts.read") << std::endl;
    std::cout << "  Can update posts: " << authzEngine->can(editorUserId, "posts.update") << std::endl;
    std::cout << "  Can delete posts: " << authzEngine->can(editorUserId, "posts.delete") << std::endl;
    std::cout << "  Can publish posts: " << authzEngine->can(editorUserId, "posts.publish") << std::endl;
    std::cout << std::endl;
    
    // Test viewer permissions
    std::cout << "Viewer user:" << std::endl;
    std::cout << "  Can create posts: " << authzEngine->can(viewerUserId, "posts.create") << std::endl;
    std::cout << "  Can read posts: " << authzEngine->can(viewerUserId, "posts.read") << std::endl;
    std::cout << "  Can update posts: " << authzEngine->can(viewerUserId, "posts.update") << std::endl;
    std::cout << "  Can delete posts: " << authzEngine->can(viewerUserId, "posts.delete") << std::endl;
    std::cout << "  Can publish posts: " << authzEngine->can(viewerUserId, "posts.publish") << std::endl;
    
    return 0;
}
```

### Expected Output

```
Testing authorization...

Admin user:
  Can create posts: 1
  Can read posts: 1
  Can update posts: 1
  Can delete posts: 1
  Can publish posts: 1

Editor user:
  Can create posts: 1
  Can read posts: 1
  Can update posts: 1
  Can delete posts: 0
  Can publish posts: 1

Viewer user:
  Can create posts: 0
  Can read posts: 1
  Can update posts: 0
  Can delete posts: 0
  Can publish posts: 0
```

## Step 9: Handle Authorization Errors

Implement proper error handling for authorization failures.

### Update ErrorHandler

```cpp
void ErrorHandler::handleAuthorizationError(Response& response, 
                                           const InsufficientPermissionsException& ex) {
    response.setStatus(403);
    response.json({
        {"success", false},
        {"error", "Forbidden"},
        {"message", "You don't have permission to perform this action"}
    });
}
```

### Catch Exceptions in Controllers

```cpp
void PostController::create() {
    try {
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        // Your logic here...
        
    } catch (const InsufficientPermissionsException& ex) {
        _response->setStatus(403);
        _response->json({
            {"success", false},
            {"error", "Insufficient permissions"},
            {"message", ex.what()}
        });
    }
}
```

## Step 10: Add More Roles (Optional)

As your application grows, you can add more roles.

```cpp
// Create a moderator role
auto moderatorRole = permRepo->createRole("moderator", "Can moderate content");

// Grant specific permissions
permRepo->addPermissionToRole(moderatorRole->getId(), Permission("posts.read"));
permRepo->addPermissionToRole(moderatorRole->getId(), Permission("posts.update"));
permRepo->addPermissionToRole(moderatorRole->getId(), Permission("comments.moderate"));

// Assign to users
permRepo->assignRoleToUser(moderatorUserId, moderatorRole->getId());
```

## Summary

Congratulations! You've successfully set up RBAC in your application. Here's what you accomplished:

1. ✅ Created database tables for roles and permissions
2. ✅ Configured authorization settings
3. ✅ Registered authorization services
4. ✅ Created roles (admin, editor, viewer)
5. ✅ Assigned permissions to roles
6. ✅ Assigned roles to users
7. ✅ Protected routes with authorization middleware
8. ✅ Implemented controller logic
9. ✅ Tested authorization
10. ✅ Handled authorization errors

## Next Steps

- **Tutorial: Ownership-Based Authorization** - Learn how to restrict access based on resource ownership
- **Tutorial: Custom Policy Development** - Create custom authorization policies for complex business rules
- **Authorization Best Practices** - Learn advanced patterns and optimization techniques

## Troubleshooting

### Users Can't Access Protected Routes

1. Verify the user is authenticated (check authentication middleware)
2. Check that the user has the required role assigned
3. Verify the role has the required permissions
4. Check the audit log for authorization denials
5. Clear the authorization cache and retry

### Permissions Not Working After Changes

1. Clear the authorization cache: `cache->invalidateAll()`
2. Restart your application
3. Verify database changes were committed
4. Check for typos in permission names

### Getting 403 Errors

1. Check the audit log to see why authorization failed
2. Enable verbose errors in development: `errors.verbose: true`
3. Verify middleware order (authentication before authorization)
4. Check that the route has the correct permissions configured

## See Also

- [Authorization Setup Guide](AUTHORIZATION_SETUP.md)
- [Authorization API Documentation](AUTHORIZATION_API.md)
- [Authorization Best Practices](AUTHORIZATION_BEST_PRACTICES.md)
- [Authorization Scenarios](AUTHORIZATION_SCENARIOS.md)
