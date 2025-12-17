# Authorization Scenarios Quick Reference

Quick reference for common authorization patterns and code snippets.

## RBAC (Role-Based Access Control)

### Create Role
```cpp
auto role = permRepo->createRole("editor", "Content editor");
```

### Assign Permission to Role
```cpp
permRepo->addPermissionToRole(roleId, Permission("posts.create"));
```

### Assign Role to User
```cpp
permRepo->assignRoleToUser(userId, roleId);
```

### Check Permission
```cpp
bool allowed = authzEngine->can(userId, "posts.create");
```

### Multiple Roles
```cpp
permRepo->assignRoleToUser(userId, editorRoleId);
permRepo->assignRoleToUser(userId, reviewerRoleId);
// User gets union of all permissions
```

## Direct Permissions

### Grant Direct Permission
```cpp
permRepo->grantPermissionToUser(userId, Permission("posts.create"));
```

### Revoke Direct Permission
```cpp
permRepo->revokePermissionFromUser(userId, Permission("posts.create"));
```

### Get User Permissions
```cpp
// Role-based only
auto rolePerms = permRepo->getUserRoles(userId);

// Direct only
auto directPerms = permRepo->getUserDirectPermissions(userId);

// Combined (role + direct)
auto allPerms = permRepo->getAllUserPermissions(userId);
```

## Ownership-Based Authorization

### Set Resource Owner
```cpp
permRepo->setResourceOwner("posts", postId, userId);
```

### Check Ownership
```cpp
bool isOwner = authzEngine->owns(userId, "posts", postId);
```

### Check Permission with Ownership
```cpp
bool canUpdate = authzEngine->can(userId, "posts.update", "posts", postId);
```

### Transfer Ownership
```cpp
permRepo->setResourceOwner("posts", postId, newOwnerId);
```

### Get Resource Owner
```cpp
auto ownerId = permRepo->getResourceOwner("posts", postId);
```

## Policy-Based Authorization

### Register Policy
```cpp
policyEngine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
    int hour = ctx.timestamp.hour();
    return hour >= 9 && hour < 17;
});
```

### Evaluate Single Policy
```cpp
bool allowed = policyEngine->evaluatePolicy("business_hours", context);
```

### Evaluate Multiple Policies (AND)
```cpp
std::vector<std::string> policies = {"business_hours", "ip_whitelist"};
bool allowed = policyEngine->evaluateAll(policies, context);
```

### Evaluate Multiple Policies (OR)
```cpp
std::vector<std::string> policies = {"admin_only", "own_department"};
bool allowed = policyEngine->evaluateAny(policies, context);
```

### Create Authorization Context
```cpp
AuthorizationContext ctx;
ctx.user = user;
ctx.permission = Permission("posts.create");
ctx.resourceType = "posts";
ctx.resourceId = 123;
ctx.resourceAttributes["department"] = "engineering";
ctx.ipAddress = "192.168.1.100";
ctx.requestData["user_department"] = "engineering";
ctx.timestamp = Poco::DateTime();
```

## Manual Authorization Checks

### Simple Permission Check
```cpp
if (!authzEngine->can(userId, "posts.create")) {
    throw InsufficientPermissionsException("posts.create");
}
```

### Check Any Permission (OR)
```cpp
std::vector<std::string> perms = {"content.moderate", "users.manage"};
if (!authzEngine->canAny(userId, perms)) {
    throw InsufficientPermissionsException("Requires moderator or admin");
}
```

### Check All Permissions (AND)
```cpp
std::vector<std::string> perms = {"posts.publish", "posts.feature"};
if (!authzEngine->canAll(userId, perms)) {
    throw InsufficientPermissionsException("Requires both permissions");
}
```

### Check with Full Context
```cpp
AuthorizationContext ctx;
ctx.user = user;
ctx.permission = Permission("finance.transaction");
ctx.timestamp = Poco::DateTime();
ctx.ipAddress = request->getClientIP();

auto decision = authzEngine->authorize(ctx);
if (!decision.granted) {
    throw AuthorizationException(decision.reason);
}
```

### Ownership Check
```cpp
if (!authzEngine->owns(userId, "posts", postId)) {
    throw InsufficientPermissionsException("Not the owner");
}
```

### Combined Check (Ownership OR Permission)
```cpp
bool canUpdate = authzEngine->owns(userId, "posts", postId) ||
                 authzEngine->can(userId, "admin.override");
```

## Middleware Configuration

### Basic Route Protection
```cpp
RoutePermissions perms;
perms.requiredPermissions = {"posts.create"};

router->addRoute("POST", "/posts", "PostController", "create")
      ->setMiddleware(authzMiddleware)
      ->setPermissions(perms);
```

### Multiple Permissions (AND)
```cpp
RoutePermissions perms;
perms.requiredPermissions = {"posts.publish", "posts.feature"};
perms.requireAll = true;  // AND logic (default)
```

### Multiple Permissions (OR)
```cpp
RoutePermissions perms;
perms.requiredPermissions = {"content.moderate", "users.manage"};
perms.requireAll = false;  // OR logic
```

### Ownership-Based Route
```cpp
RoutePermissions perms;
perms.requiredPermissions = {"posts.update"};
perms.checkOwnership = true;
perms.ownershipResourceType = "posts";
perms.ownershipResourceIdParam = "id";  // Route parameter name

router->addRoute("PUT", "/posts/:id", "PostController", "update")
      ->setMiddleware(authzMiddleware)
      ->setPermissions(perms);
```

### Policy-Based Route
```cpp
RoutePermissions perms;
perms.requiredPermissions = {"finance.transaction"};
perms.policies = {"business_hours", "ip_whitelist"};
```

## Common Patterns

### Admin Override
```cpp
bool canAccess = authzEngine->owns(userId, "posts", postId) ||
                 authzEngine->can(userId, "admin.access");
```

### Wildcard Permissions
```cpp
// Grant all post permissions
permRepo->addPermissionToRole(roleId, Permission("posts.*"));

// Matches any posts.* permission
bool canCreate = authzEngine->can(userId, "posts.create");  // true
bool canDelete = authzEngine->can(userId, "posts.delete");  // true
```

### Temporary Access
```cpp
// Grant temporary permission
permRepo->grantPermissionToUser(userId, Permission("temp.access"));

// Later, revoke it
permRepo->revokePermissionFromUser(userId, Permission("temp.access"));
```

### Department-Based Access
```cpp
policyEngine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
    auto userDept = ctx.requestData.find("user_department");
    auto resourceDept = ctx.resourceAttributes.find("department");
    return userDept != ctx.requestData.end() &&
           resourceDept != ctx.resourceAttributes.end() &&
           userDept->second == resourceDept->second;
});
```

### Time-Based Access
```cpp
policyEngine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
    int hour = ctx.timestamp.hour();
    return hour >= 9 && hour < 17;
});
```

### IP Whitelist
```cpp
policyEngine->registerPolicy("ip_whitelist", [](const AuthorizationContext& ctx) {
    static const std::set<std::string> whitelist = {
        "127.0.0.1", "192.168.1.100"
    };
    return whitelist.find(ctx.ipAddress) != whitelist.end();
});
```

## Bootstrap Configuration

### Register Authorization Services
```cpp
void Application::bootstrap() {
    auto& container = getServiceContainer();
    
    // Permission Repository
    container.registerService<PermissionRepository>("permissionRepository", [&]() {
        return std::make_shared<PermissionRepository>(
            container.resolve<DatabaseConnection>("database")
        );
    });
    
    // Policy Engine
    container.registerService<PolicyEngine>("policyEngine", []() {
        auto engine = std::make_shared<PolicyEngine>();
        
        // Register custom policies
        engine->registerPolicy("business_hours", businessHoursPolicy);
        engine->registerPolicy("ip_whitelist", ipWhitelistPolicy);
        
        return engine;
    });
    
    // Authorization Cache
    container.registerService<AuthorizationCache>("authorizationCache", []() {
        return std::make_shared<AuthorizationCache>(300, 10000);
    });
    
    // Authorization Auditor
    container.registerService<AuthorizationAuditor>("authorizationAuditor", [&]() {
        return std::make_shared<AuthorizationAuditor>(
            container.resolve<DatabaseConnection>("database"),
            true,   // enabled
            false   // log denials only
        );
    });
    
    // Authorization Engine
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

## Debugging

### Check User Roles
```cpp
auto roles = permRepo->getUserRoles(userId);
for (const auto& role : roles) {
    std::cout << "Role: " << role->getName() << std::endl;
}
```

### Check Role Permissions
```cpp
auto perms = permRepo->getRolePermissions(roleId);
for (const auto& perm : perms) {
    std::cout << "Permission: " << perm.getName() << std::endl;
}
```

### Check Direct Permissions
```cpp
auto perms = permRepo->getUserDirectPermissions(userId);
for (const auto& perm : perms) {
    std::cout << "Direct Permission: " << perm.getName() << std::endl;
}
```

### Check All User Permissions
```cpp
auto perms = permRepo->getAllUserPermissions(userId);
for (const auto& perm : perms) {
    std::cout << "Permission: " << perm.getName() << std::endl;
}
```

### Check Policy Existence
```cpp
if (policyEngine->hasPolicy("business_hours")) {
    std::cout << "Policy exists" << std::endl;
}
```

### Clear Cache
```cpp
// Clear all cache
cache->invalidateAll();

// Clear user cache
cache->invalidateUser(userId);

// Clear permission cache
cache->invalidatePermission("posts.create");

// Clear resource cache
cache->invalidateResource("posts", postId);
```

### Query Audit Log
```cpp
auto entries = auditor->findByUser(userId, fromDate, toDate);
for (const auto& entry : entries) {
    std::cout << "Permission: " << entry.permission
              << ", Granted: " << entry.granted
              << ", Reason: " << entry.reason << std::endl;
}
```

## Error Handling

### Catch Authorization Exceptions
```cpp
try {
    if (!authzEngine->can(userId, "posts.create")) {
        throw InsufficientPermissionsException("posts.create");
    }
} catch (const InsufficientPermissionsException& e) {
    // Handle insufficient permissions
    response.setStatus(403);
    response.setBody("{\"error\": \"Insufficient permissions\"}");
} catch (const AuthorizationException& e) {
    // Handle other authorization errors
    response.setStatus(e.getStatusCode());
    response.setBody("{\"error\": \"" + e.what() + "\"}");
}
```

### Custom Error Messages
```cpp
if (!authzEngine->can(userId, "posts.delete")) {
    throw InsufficientPermissionsException(
        "You do not have permission to delete posts. Contact your administrator."
    );
}
```

## Performance Tips

1. **Use caching**: Enable authorization cache for repeated checks
2. **Batch checks**: Use `canAll()` or `canAny()` instead of multiple `can()` calls
3. **Cache warming**: Pre-load common permissions at startup
4. **Index database**: Ensure proper indexes on authorization tables
5. **Async audit**: Consider async audit logging for high-throughput scenarios
6. **Policy optimization**: Keep policies simple and fast

## See Also

- [Authorization Scenarios Guide](AUTHORIZATION_SCENARIOS.md)
- [Authorization Policies Guide](AUTHORIZATION_POLICIES.md)
- [Authorization Setup Guide](AUTHORIZATION_SETUP.md)
- [Authorization API Documentation](AUTHORIZATION_API.md)
