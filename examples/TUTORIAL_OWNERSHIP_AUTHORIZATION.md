# Tutorial: Ownership-Based Authorization

This tutorial teaches you how to implement ownership-based authorization, where users can only modify resources they own. You'll build a blog where authors can edit their own posts, but not posts created by others.

## What You'll Learn

- How to track resource ownership
- How to check ownership in authorization
- How to combine ownership with role-based permissions
- How to transfer ownership between users
- How to handle ownership in middleware and controllers

## Prerequisites

- Completed the [Basic RBAC Tutorial](TUTORIAL_BASIC_RBAC.md)
- Understanding of RBAC concepts
- Database with authorization tables set up

## Step 1: Add Ownership Tracking Table

First, add a table to track resource ownership.

### Create ownership_setup.sql

```sql
-- Resource ownership tracking
CREATE TABLE IF NOT EXISTS resource_ownership (
    resource_type VARCHAR(255) NOT NULL,
    resource_id INTEGER NOT NULL,
    owner_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (resource_type, resource_id),
    FOREIGN KEY (owner_id) REFERENCES users(id) ON DELETE CASCADE
);

-- Index for fast owner lookups
CREATE INDEX IF NOT EXISTS idx_resource_ownership_owner_id 
ON resource_ownership(owner_id);

-- Index for resource lookups
CREATE INDEX IF NOT EXISTS idx_resource_ownership_resource 
ON resource_ownership(resource_type, resource_id);
```

### Run the SQL

```bash
sqlite3 your_database.db < ownership_setup.sql
```

## Step 2: Update Your Posts Table

Add an owner_id column to your posts table if you don't have one.

```sql
-- Add owner_id to posts table
ALTER TABLE posts ADD COLUMN owner_id INTEGER;

-- Add foreign key constraint
-- Note: SQLite doesn't support adding foreign keys to existing tables
-- You may need to recreate the table with the constraint

-- Update existing posts to have an owner
UPDATE posts SET owner_id = 1 WHERE owner_id IS NULL;
```

## Step 3: Record Ownership When Creating Resources

Update your PostController to record ownership when posts are created.

### PostController.cpp - Create Method

```cpp
#include "PostController.h"
#include "AuthenticationMiddleware.h"
#include "PermissionRepository.h"

void PostController::create() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto permRepo = _container->resolve<PermissionRepository>("permissionRepository");
    
    // Get post data
    auto title = _request->getParam("title");
    auto content = _request->getParam("content");
    
    // Create the post in database
    int postId = createPostInDatabase(title, content, user->getId());
    
    // IMPORTANT: Record ownership
    permRepo->setResourceOwner("posts", postId, user->getId());
    
    _response->json({
        {"success", true},
        {"post_id", postId},
        {"message", "Post created successfully"}
    });
}
```

## Step 4: Check Ownership in Controllers

Now update your update and delete methods to check ownership.

### PostController.cpp - Update Method

```cpp
void PostController::update() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    int postId = std::stoi(_request->getRouteParam("id"));
    
    // Check if user can update this specific post
    // This checks: 1) Does user have posts.update permission?
    //              2) Does user own this post?
    if (!authzEngine->can(user->getId(), "posts.update", "posts", postId)) {
        _response->setStatus(403);
        _response->json({
            {"success", false},
            {"error", "You can only edit your own posts"}
        });
        return;
    }
    
    // Get update data
    auto title = _request->getParam("title");
    auto content = _request->getParam("content");
    
    // Update the post
    updatePostInDatabase(postId, title, content);
    
    _response->json({
        {"success", true},
        {"message", "Post updated successfully"}
    });
}
```

### PostController.cpp - Delete Method

```cpp
void PostController::delete_() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    int postId = std::stoi(_request->getRouteParam("id"));
    
    // Check ownership for deletion
    if (!authzEngine->can(user->getId(), "posts.delete", "posts", postId)) {
        _response->setStatus(403);
        _response->json({
            {"success", false},
            {"error", "You can only delete your own posts"}
        });
        return;
    }
    
    // Delete the post
    deletePostFromDatabase(postId);
    
    _response->json({
        {"success", true},
        {"message", "Post deleted successfully"}
    });
}
```

## Step 5: Use Ownership in Middleware

You can also configure routes to automatically check ownership using middleware.

### Application.cpp - Setup Routes with Ownership

```cpp
void Application::setupRoutes() {
    auto& router = getRouter();
    auto& container = getServiceContainer();
    
    auto authMW = std::make_shared<AuthenticationMiddleware>(
        container.resolve<AuthenticationService>("authenticationService")
    );
    auto authzMW = std::make_shared<AuthorizationMiddleware>(
        container.resolve<AuthorizationEngine>("authorizationEngine")
    );
    
    // Update post - requires ownership
    RoutePermissions updatePerms;
    updatePerms.requiredPermissions = {"posts.update"};
    updatePerms.checkOwnership = true;              // Enable ownership check
    updatePerms.ownershipResourceType = "posts";    // Resource type
    updatePerms.ownershipResourceIdParam = "id";    // Route parameter name
    
    router.addRoute("PUT", "/posts/:id", "PostController", "update")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(updatePerms);
    
    // Delete post - requires ownership
    RoutePermissions deletePerms;
    deletePerms.requiredPermissions = {"posts.delete"};
    deletePerms.checkOwnership = true;
    deletePerms.ownershipResourceType = "posts";
    deletePerms.ownershipResourceIdParam = "id";
    
    router.addRoute("DELETE", "/posts/:id", "PostController", "delete")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(deletePerms);
}
```

With this configuration, the middleware automatically checks ownership before calling your controller. If the user doesn't own the resource, they get a 403 error automatically.

## Step 6: Allow Admins to Override Ownership

Often you want admins to be able to edit any post, not just their own.

### PostController.cpp - Update with Admin Override

```cpp
void PostController::update() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    int postId = std::stoi(_request->getRouteParam("id"));
    
    // Check if user is admin OR owns the post
    bool isAdmin = authzEngine->can(user->getId(), "admin.access");
    bool isOwner = authzEngine->owns(user->getId(), "posts", postId);
    
    if (!isAdmin && !isOwner) {
        _response->setStatus(403);
        _response->json({
            {"success", false},
            {"error", "You can only edit your own posts"}
        });
        return;
    }
    
    // Proceed with update...
}
```

### Alternative: Use canAny for Cleaner Code

```cpp
void PostController::update() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    int postId = std::stoi(_request->getRouteParam("id"));
    
    // Check if user has admin permission OR owns the post
    // The can() method with resource parameters checks ownership automatically
    bool canUpdate = authzEngine->can(user->getId(), "posts.update", "posts", postId) ||
                     authzEngine->can(user->getId(), "admin.access");
    
    if (!canUpdate) {
        _response->setStatus(403);
        _response->json({
            {"success", false},
            {"error", "You don't have permission to edit this post"}
        });
        return;
    }
    
    // Proceed with update...
}
```

## Step 7: Implement Ownership Transfer

Sometimes you need to transfer ownership from one user to another.

### PostController.cpp - Transfer Ownership

```cpp
void PostController::transferOwnership() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto permRepo = _container->resolve<PermissionRepository>("permissionRepository");
    auto cache = _container->resolve<AuthorizationCache>("authorizationCache");
    
    int postId = std::stoi(_request->getRouteParam("id"));
    int newOwnerId = std::stoi(_request->getParam("new_owner_id"));
    
    // Only current owner or admin can transfer ownership
    bool isOwner = authzEngine->owns(user->getId(), "posts", postId);
    bool isAdmin = authzEngine->can(user->getId(), "admin.access");
    
    if (!isOwner && !isAdmin) {
        _response->setStatus(403);
        _response->json({
            {"success", false},
            {"error", "Only the owner or admin can transfer ownership"}
        });
        return;
    }
    
    // Verify new owner exists
    if (!userExists(newOwnerId)) {
        _response->setStatus(400);
        _response->json({
            {"success", false},
            {"error", "New owner does not exist"}
        });
        return;
    }
    
    // Transfer ownership
    permRepo->setResourceOwner("posts", postId, newOwnerId);
    
    // Invalidate cache for both users
    cache->invalidateUser(user->getId());
    cache->invalidateUser(newOwnerId);
    cache->invalidateResource("posts", postId);
    
    // Log the transfer
    auto logger = _container->resolve<Logger>("logger");
    logger->info("Ownership transferred: post " + std::to_string(postId) + 
                 " from user " + std::to_string(user->getId()) + 
                 " to user " + std::to_string(newOwnerId));
    
    _response->json({
        {"success", true},
        {"message", "Ownership transferred successfully"}
    });
}
```

### Add Route for Ownership Transfer

```cpp
// In Application::setupRoutes()
RoutePermissions transferPerms;
transferPerms.requiredPermissions = {"posts.transfer"};
transferPerms.checkOwnership = true;
transferPerms.ownershipResourceType = "posts";
transferPerms.ownershipResourceIdParam = "id";

router.addRoute("POST", "/posts/:id/transfer", "PostController", "transferOwnership")
      ->setMiddleware(authMW)
      ->setMiddleware(authzMW)
      ->setPermissions(transferPerms);
```

## Step 8: Display Ownership Information

Show users which posts they own in the UI.

### PostController.cpp - List with Ownership

```cpp
void PostController::list() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    
    // Get all posts
    auto posts = getAllPosts();
    
    // Add ownership information to each post
    std::vector<nlohmann::json> postsWithOwnership;
    for (const auto& post : posts) {
        nlohmann::json postJson = post;
        
        // Check if current user owns this post
        bool isOwner = authzEngine->owns(user->getId(), "posts", post["id"]);
        postJson["is_owner"] = isOwner;
        
        // Check if user can edit this post
        bool canEdit = authzEngine->can(user->getId(), "posts.update", "posts", post["id"]);
        postJson["can_edit"] = canEdit;
        
        // Check if user can delete this post
        bool canDelete = authzEngine->can(user->getId(), "posts.delete", "posts", post["id"]);
        postJson["can_delete"] = canDelete;
        
        postsWithOwnership.push_back(postJson);
    }
    
    _response->json({
        {"posts", postsWithOwnership}
    });
}
```

### Example Response

```json
{
  "posts": [
    {
      "id": 1,
      "title": "My First Post",
      "author": "John Doe",
      "is_owner": true,
      "can_edit": true,
      "can_delete": true
    },
    {
      "id": 2,
      "title": "Another Post",
      "author": "Jane Smith",
      "is_owner": false,
      "can_edit": false,
      "can_delete": false
    }
  ]
}
```

## Step 9: Handle Nested Resource Ownership

For nested resources (e.g., comments on posts), you might want to check ownership at multiple levels.

### CommentController.cpp - Delete Comment

```cpp
void CommentController::delete_() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    
    int commentId = std::stoi(_request->getRouteParam("id"));
    
    // Get the comment and its parent post
    auto comment = getComment(commentId);
    int postId = comment["post_id"];
    
    // User can delete if:
    // 1. They own the comment, OR
    // 2. They own the parent post, OR
    // 3. They have admin access
    bool ownsComment = authzEngine->owns(user->getId(), "comments", commentId);
    bool ownsPost = authzEngine->owns(user->getId(), "posts", postId);
    bool isAdmin = authzEngine->can(user->getId(), "admin.access");
    
    if (!ownsComment && !ownsPost && !isAdmin) {
        _response->setStatus(403);
        _response->json({
            {"success", false},
            {"error", "You can only delete your own comments or comments on your posts"}
        });
        return;
    }
    
    // Delete the comment
    deleteCommentFromDatabase(commentId);
    
    _response->json({
        {"success", true},
        {"message", "Comment deleted successfully"}
    });
}
```

## Step 10: Test Ownership Authorization

Create a test to verify ownership authorization works correctly.

### test_ownership.cpp

```cpp
#include "Application.h"
#include "AuthorizationEngine.h"
#include "PermissionRepository.h"
#include <iostream>

int main() {
    Application app;
    app.initialize();
    
    auto& container = app.getServiceContainer();
    auto authzEngine = container.resolve<AuthorizationEngine>("authorizationEngine");
    auto permRepo = container.resolve<PermissionRepository>("permissionRepository");
    
    // Create test users
    int user1 = 1;  // Owner
    int user2 = 2;  // Non-owner
    int admin = 3;  // Admin
    
    // Create a test post owned by user1
    int postId = 101;
    permRepo->setResourceOwner("posts", postId, user1);
    
    std::cout << "Testing ownership authorization..." << std::endl << std::endl;
    
    // Test owner can access
    std::cout << "User 1 (owner):" << std::endl;
    std::cout << "  Owns post: " << authzEngine->owns(user1, "posts", postId) << std::endl;
    std::cout << "  Can update: " << authzEngine->can(user1, "posts.update", "posts", postId) << std::endl;
    std::cout << "  Can delete: " << authzEngine->can(user1, "posts.delete", "posts", postId) << std::endl;
    std::cout << std::endl;
    
    // Test non-owner cannot access
    std::cout << "User 2 (non-owner):" << std::endl;
    std::cout << "  Owns post: " << authzEngine->owns(user2, "posts", postId) << std::endl;
    std::cout << "  Can update: " << authzEngine->can(user2, "posts.update", "posts", postId) << std::endl;
    std::cout << "  Can delete: " << authzEngine->can(user2, "posts.delete", "posts", postId) << std::endl;
    std::cout << std::endl;
    
    // Test admin can override
    std::cout << "User 3 (admin):" << std::endl;
    std::cout << "  Owns post: " << authzEngine->owns(admin, "posts", postId) << std::endl;
    std::cout << "  Has admin access: " << authzEngine->can(admin, "admin.access") << std::endl;
    std::cout << "  Can update: " << authzEngine->can(admin, "posts.update", "posts", postId) << std::endl;
    std::cout << "  Can delete: " << authzEngine->can(admin, "posts.delete", "posts", postId) << std::endl;
    std::cout << std::endl;
    
    // Test ownership transfer
    std::cout << "Transferring ownership from user 1 to user 2..." << std::endl;
    permRepo->setResourceOwner("posts", postId, user2);
    
    std::cout << "After transfer:" << std::endl;
    std::cout << "  User 1 owns post: " << authzEngine->owns(user1, "posts", postId) << std::endl;
    std::cout << "  User 2 owns post: " << authzEngine->owns(user2, "posts", postId) << std::endl;
    
    return 0;
}
```

### Expected Output

```
Testing ownership authorization...

User 1 (owner):
  Owns post: 1
  Can update: 1
  Can delete: 1

User 2 (non-owner):
  Owns post: 0
  Can update: 0
  Can delete: 0

User 3 (admin):
  Owns post: 0
  Has admin access: 1
  Can update: 1
  Can delete: 1

Transferring ownership from user 1 to user 2...
After transfer:
  User 1 owns post: 0
  User 2 owns post: 1
```

## Common Patterns

### Pattern 1: Owner OR Admin

```cpp
bool canAccess = authzEngine->owns(userId, "posts", postId) ||
                 authzEngine->can(userId, "admin.access");
```

### Pattern 2: Owner AND Permission

```cpp
bool canPublish = authzEngine->owns(userId, "posts", postId) &&
                  authzEngine->can(userId, "posts.publish");
```

### Pattern 3: Ownership with Expiration

```cpp
bool canEdit = authzEngine->owns(userId, "posts", postId) &&
               !isPostExpired(postId);
```

### Pattern 4: Shared Ownership

```cpp
bool canEdit = authzEngine->owns(userId, "posts", postId) ||
               isCollaborator(userId, postId);
```

## Summary

Congratulations! You've successfully implemented ownership-based authorization. Here's what you accomplished:

1. ✅ Created ownership tracking table
2. ✅ Recorded ownership when creating resources
3. ✅ Checked ownership in controllers
4. ✅ Used ownership in middleware
5. ✅ Allowed admin override
6. ✅ Implemented ownership transfer
7. ✅ Displayed ownership information
8. ✅ Handled nested resource ownership
9. ✅ Tested ownership authorization

## Best Practices

1. **Always record ownership** when resources are created
2. **Invalidate cache** when ownership changes
3. **Allow admin override** for moderation and support
4. **Log ownership transfers** for audit trail
5. **Handle orphaned resources** when users are deleted
6. **Check ownership early** before expensive operations
7. **Combine with RBAC** for flexible authorization

## Troubleshooting

### Ownership Not Working

1. Verify ownership record exists: `getResourceOwner("posts", postId)`
2. Check resource type and ID match exactly
3. Ensure ownership was set when resource was created
4. Clear authorization cache and retry

### Admin Can't Override

1. Verify admin has "admin.access" permission
2. Check that your code includes admin override logic
3. Ensure admin role is assigned to the user

### Ownership Transfer Fails

1. Verify new owner exists in database
2. Check that current user owns the resource or is admin
3. Ensure cache is invalidated after transfer

## Next Steps

- **Tutorial: Custom Policy Development** - Learn to create custom authorization policies
- **Authorization Best Practices** - Advanced patterns and optimization
- **Authorization Scenarios** - Real-world examples and use cases

## See Also

- [Tutorial: Basic RBAC](TUTORIAL_BASIC_RBAC.md)
- [Authorization Setup Guide](AUTHORIZATION_SETUP.md)
- [Authorization API Documentation](AUTHORIZATION_API.md)
- [Authorization Best Practices](AUTHORIZATION_BEST_PRACTICES.md)
