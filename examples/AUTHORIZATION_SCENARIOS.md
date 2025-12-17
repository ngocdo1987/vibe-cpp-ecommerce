# Authorization Scenarios Guide

This guide demonstrates comprehensive authorization scenarios in the Poco Web Framework, covering all major authorization patterns and use cases.

## Overview

The authorization system supports multiple authorization strategies that can be combined:

1. **RBAC (Role-Based Access Control)**: Assign permissions to roles, then assign roles to users
2. **Direct Permissions**: Grant specific permissions directly to users
3. **Ownership-Based**: Implicit permissions for resource owners
4. **Policy-Based**: Custom business logic for complex authorization rules
5. **Manual Checks**: Programmatic authorization checks in controllers

**Requirements**: All authorization requirements

## Running the Example

```bash
# Build the example
cd build
cmake ..
make authorization_scenarios_example

# Run the example
./examples/authorization_scenarios_example
```

## Scenario 1: Role-Based Access Control (RBAC)

### Overview

RBAC is the foundation of most authorization systems. Permissions are grouped into roles, and roles are assigned to users.

### Key Concepts

- **Roles**: Named collections of permissions (e.g., "admin", "editor", "viewer")
- **Permissions**: Specific actions on resources (e.g., "posts.create", "users.delete")
- **Role Assignment**: Users can have multiple roles
- **Permission Union**: Users with multiple roles get the union of all permissions

### Code Example

```cpp
// Create roles
auto adminRole = permRepo->createRole("admin", "Administrator with full access");
auto editorRole = permRepo->createRole("editor", "Content editor");
auto viewerRole = permRepo->createRole("viewer", "Read-only access");

// Assign permissions to roles
permRepo->addPermissionToRole(adminRole->getId(), Permission("posts.create"));
permRepo->addPermissionToRole(adminRole->getId(), Permission("posts.read"));
permRepo->addPermissionToRole(adminRole->getId(), Permission("posts.update"));
permRepo->addPermissionToRole(adminRole->getId(), Permission("posts.delete"));

permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.create"));
permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.read"));
permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.update"));

permRepo->addPermissionToRole(viewerRole->getId(), Permission("posts.read"));

// Assign roles to users
permRepo->assignRoleToUser(adminUserId, adminRole->getId());
permRepo->assignRoleToUser(editorUserId, editorRole->getId());
permRepo->assignRoleToUser(viewerUserId, viewerRole->getId());

// Check permissions
bool canCreate = authzEngine->can(editorUserId, "posts.create");  // true
bool canDelete = authzEngine->can(editorUserId, "posts.delete");  // false
```

### Multiple Roles

Users can have multiple roles, and they receive the union of all permissions:

```cpp
// Assign multiple roles to one user
permRepo->assignRoleToUser(userId, editorRole->getId());
permRepo->assignRoleToUser(userId, viewerRole->getId());

// User now has all permissions from both roles
bool canCreate = authzEngine->can(userId, "posts.create");  // true (from editor)
bool canRead = authzEngine->can(userId, "posts.read");      // true (from both)
```

### Use Cases

- **Content Management**: admin, editor, author, viewer roles
- **E-commerce**: customer, vendor, admin roles
- **SaaS Applications**: owner, admin, member, guest roles
- **Enterprise Systems**: manager, employee, contractor roles

### Best Practices

1. **Keep roles focused**: Each role should represent a clear job function
2. **Use descriptive names**: "content_editor" is better than "role2"
3. **Document permissions**: Clearly describe what each permission allows
4. **Avoid role explosion**: Don't create too many similar roles
5. **Use role hierarchy**: Consider parent-child role relationships for complex systems

## Scenario 2: Direct Permission Assignment

### Overview

Direct permissions allow you to grant specific permissions to individual users without creating roles. This is useful for exceptions and special cases.

### Key Concepts

- **Direct Permissions**: Permissions assigned directly to a user
- **Combined Permissions**: Users have both role-based and direct permissions
- **Independent Revocation**: Revoking direct permissions doesn't affect role permissions

### Code Example

```cpp
// User starts with viewer role (read-only)
permRepo->assignRoleToUser(userId, viewerRole->getId());

// Grant direct permission to create posts
permRepo->grantPermissionToUser(userId, Permission("posts.create"));

// User now has read (from role) + create (direct)
bool canRead = authzEngine->can(userId, "posts.read");    // true (from role)
bool canCreate = authzEngine->can(userId, "posts.create"); // true (direct)
bool canUpdate = authzEngine->can(userId, "posts.update"); // false

// Revoke direct permission
permRepo->revokePermissionFromUser(userId, Permission("posts.create"));

// Role permissions remain unaffected
bool canRead = authzEngine->can(userId, "posts.read");    // still true
bool canCreate = authzEngine->can(userId, "posts.create"); // now false
```

### Use Cases

- **Temporary Access**: Grant temporary elevated permissions
- **Special Cases**: Handle exceptions without creating new roles
- **Granular Control**: Fine-tune permissions for specific users
- **Testing**: Grant test permissions without modifying roles
- **Delegation**: Allow users to delegate specific permissions

### Best Practices

1. **Use sparingly**: Prefer roles for common permission patterns
2. **Document reasons**: Track why direct permissions were granted
3. **Review regularly**: Audit direct permissions periodically
4. **Set expiration**: Consider time-limited direct permissions
5. **Combine with roles**: Use direct permissions to augment, not replace, roles

## Scenario 3: Ownership-Based Authorization

### Overview

Ownership-based authorization grants implicit permissions to resource owners. Users can perform actions on resources they own, even without explicit permissions.

### Key Concepts

- **Resource Ownership**: Track who created/owns each resource
- **Implicit Permissions**: Owners automatically get read, update, delete permissions
- **Ownership Transfer**: Ownership can be transferred between users
- **Non-Owner Denial**: Non-owners are denied unless they have explicit permissions

### Code Example

```cpp
// User creates a post
int postId = 101;
int ownerId = 6;

// Record ownership
permRepo->setResourceOwner("posts", postId, ownerId);

// Owner has implicit permissions
bool canRead = authzEngine->can(ownerId, "posts.read", "posts", postId);    // true
bool canUpdate = authzEngine->can(ownerId, "posts.update", "posts", postId); // true
bool canDelete = authzEngine->can(ownerId, "posts.delete", "posts", postId); // true

// Non-owner is denied
int nonOwnerId = 7;
bool canUpdate = authzEngine->can(nonOwnerId, "posts.update", "posts", postId); // false

// Verify ownership
bool isOwner = authzEngine->owns(ownerId, "posts", postId);     // true
bool isOwner = authzEngine->owns(nonOwnerId, "posts", postId);  // false

// Transfer ownership
permRepo->setResourceOwner("posts", postId, nonOwnerId);

// Previous owner loses implicit permissions
bool canUpdate = authzEngine->can(ownerId, "posts.update", "posts", postId); // false

// New owner gains implicit permissions
bool canUpdate = authzEngine->can(nonOwnerId, "posts.update", "posts", postId); // true
```

### Use Cases

- **User-Generated Content**: Blog posts, comments, uploads
- **Personal Data**: User profiles, settings, preferences
- **Collaborative Documents**: Shared documents with ownership
- **Project Management**: Tasks, projects, boards
- **File Systems**: Files and folders

### Best Practices

1. **Record ownership immediately**: Set owner when resource is created
2. **Handle orphaned resources**: Plan for deleted owner accounts
3. **Combine with permissions**: Allow admins to override ownership
4. **Support co-ownership**: Consider multiple owners for shared resources
5. **Audit ownership changes**: Log ownership transfers for security

## Scenario 4: Policy-Based Authorization

### Overview

Policy-based authorization allows you to implement complex business rules that go beyond simple permission checks. Policies evaluate context and return allow/deny decisions.

### Key Concepts

- **Policies**: Functions that evaluate authorization context
- **Context-Aware**: Access to user, resource, request data, timestamp
- **Policy Composition**: Combine policies with AND/OR logic
- **Dynamic Evaluation**: Policies are evaluated at runtime

### Code Example

```cpp
// Register custom policies
policyEngine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
    int hour = ctx.timestamp.hour();
    return hour >= 9 && hour < 17;  // 9 AM to 5 PM
});

policyEngine->registerPolicy("ip_whitelist", [](const AuthorizationContext& ctx) {
    static const std::set<std::string> whitelist = {
        "127.0.0.1", "192.168.1.100"
    };
    return whitelist.find(ctx.ipAddress) != whitelist.end();
});

policyEngine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
    auto userDept = ctx.requestData.find("user_department");
    auto resourceDept = ctx.resourceAttributes.find("department");
    if (userDept == ctx.requestData.end() || resourceDept == ctx.resourceAttributes.end()) {
        return false;
    }
    return userDept->second == resourceDept->second;
});

// Evaluate single policy
AuthorizationContext ctx;
ctx.user = user;
ctx.timestamp = Poco::DateTime(2024, 1, 15, 10, 0, 0);  // Monday, 10 AM
ctx.ipAddress = "192.168.1.100";

bool allowed = policyEngine->evaluatePolicy("business_hours", ctx);  // true

// Evaluate multiple policies with AND logic (all must pass)
std::vector<std::string> policies = {"business_hours", "ip_whitelist"};
bool allowed = policyEngine->evaluateAll(policies, ctx);  // true

// Evaluate multiple policies with OR logic (any can pass)
bool allowed = policyEngine->evaluateAny(policies, ctx);  // true
```

### Use Cases

- **Time-Based Access**: Business hours, maintenance windows, expiration dates
- **Location-Based**: IP whitelisting, geo-fencing, office network
- **Attribute-Based**: Department, team, project membership
- **Compliance**: Regulatory requirements, audit trails
- **Business Rules**: Approval workflows, spending limits, hierarchies

### Best Practices

1. **Keep policies simple**: Each policy should check one condition
2. **Use composition**: Combine simple policies for complex rules
3. **Handle missing data**: Return false if required data is unavailable
4. **Test thoroughly**: Write unit tests for each policy
5. **Document behavior**: Clearly explain what each policy checks
6. **Use configuration**: Load policy parameters from config files

## Scenario 5: Manual Authorization Checks in Controllers

### Overview

While middleware provides automatic authorization, you often need manual checks in controller logic for complex scenarios.

### Key Concepts

- **Programmatic Checks**: Call authorization engine directly
- **Multiple Permission Checks**: canAny (OR), canAll (AND)
- **Resource-Specific Checks**: Include resource context
- **Custom Logic**: Combine authorization with business logic

### Code Example

```cpp
class PostController : public BaseController {
public:
    void update() {
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto user = AuthenticationMiddleware::getUser(*_request);
        int postId = std::stoi(_request->getRouteParam("id"));
        
        // Simple permission check
        if (!authzEngine->can(user->getId(), "posts.update")) {
            throw InsufficientPermissionsException("posts.update");
        }
        
        // Ownership check
        if (!authzEngine->owns(user->getId(), "posts", postId)) {
            throw InsufficientPermissionsException("Not the owner");
        }
        
        // Proceed with update
        // ...
    }
    
    void moderate() {
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        // Check if user has ANY of these permissions (OR logic)
        std::vector<std::string> moderatorPerms = {
            "content.moderate",
            "users.manage"
        };
        
        if (!authzEngine->canAny(user->getId(), moderatorPerms)) {
            throw InsufficientPermissionsException("Requires moderator or admin access");
        }
        
        // Proceed with moderation
        // ...
    }
    
    void publishAndFeature() {
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        // Check if user has ALL of these permissions (AND logic)
        std::vector<std::string> requiredPerms = {
            "posts.publish",
            "posts.feature"
        };
        
        if (!authzEngine->canAll(user->getId(), requiredPerms)) {
            throw InsufficientPermissionsException("Requires both publish and feature permissions");
        }
        
        // Proceed with publish and feature
        // ...
    }
    
    void financialTransaction() {
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        // Create authorization context for policy evaluation
        AuthorizationContext ctx;
        ctx.user = user;
        ctx.permission = Permission("finance.transaction");
        ctx.timestamp = Poco::DateTime();
        ctx.ipAddress = _request->getClientIP();
        
        // Evaluate with full context
        auto decision = authzEngine->authorize(ctx);
        
        if (!decision.granted) {
            throw AuthorizationException(decision.reason);
        }
        
        // Proceed with transaction
        // ...
    }
};
```

### Use Cases

- **Complex Authorization**: Multiple conditions and business rules
- **Conditional Logic**: Different checks based on request data
- **Resource Loading**: Check authorization after loading resource
- **Partial Authorization**: Allow some operations, deny others
- **Custom Error Messages**: Provide specific feedback to users

### Best Practices

1. **Check early**: Perform authorization checks before expensive operations
2. **Use appropriate method**: can(), canAny(), canAll(), owns(), authorize()
3. **Provide clear errors**: Explain why authorization failed
4. **Log denials**: Track authorization failures for security monitoring
5. **Combine with middleware**: Use middleware for common cases, manual checks for complex ones
6. **Handle exceptions**: Catch and handle authorization exceptions appropriately

## Scenario 6: Complete Integration Example

### Overview

A realistic example combining all authorization types in a blog application.

### Application Flow

```
1. Author creates post
   ├─ Check: Can create posts (RBAC)
   └─ Record: Set author as owner (Ownership)

2. Author updates own post
   ├─ Check: Owns the post (Ownership)
   └─ Allow: Implicit owner permission

3. Reviewer reviews post
   ├─ Check: Has review permission (RBAC)
   └─ Deny: Cannot update (not owner, no permission)

4. Guest attempts access
   ├─ Check: Has read permission (RBAC)
   ├─ Deny: No permissions
   └─ Grant: Direct read permission (Direct)

5. Author publishes post
   ├─ Check: Business hours policy (Policy)
   └─ Allow/Deny: Based on time of day
```

### Code Example

See `authorization_scenarios_example.cpp` for the complete implementation.

### Key Takeaways

1. **Layered Authorization**: Combine multiple authorization strategies
2. **Fail-Safe**: Deny by default, grant explicitly
3. **Audit Everything**: Log all authorization decisions
4. **Performance**: Use caching for repeated checks
5. **Flexibility**: Support exceptions and special cases

## Common Patterns

### Pattern 1: Admin Override

Allow admins to bypass ownership checks:

```cpp
bool canUpdate = authzEngine->owns(userId, "posts", postId) ||
                 authzEngine->can(userId, "admin.override");
```

### Pattern 2: Hierarchical Permissions

Use wildcard permissions for hierarchies:

```cpp
// Grant all post permissions
permRepo->addPermissionToRole(roleId, Permission("posts.*"));

// Check specific permission
bool canCreate = authzEngine->can(userId, "posts.create");  // true
```

### Pattern 3: Time-Limited Access

Combine direct permissions with policies:

```cpp
// Grant temporary permission
permRepo->grantPermissionToUser(userId, Permission("temp.access"));

// Check with time policy
policyEngine->registerPolicy("not_expired", [](const AuthorizationContext& ctx) {
    auto expiresAt = ctx.resourceAttributes.find("expires_at");
    // Check if current time < expiration
    return /* not expired */;
});
```

### Pattern 4: Delegation

Allow users to delegate permissions:

```cpp
// User A delegates permission to User B
permRepo->grantPermissionToUser(userB, Permission("posts.update.delegated"));

// Check delegated permission
bool canUpdate = authzEngine->can(userB, "posts.update.delegated");
```

## Troubleshooting

### Permission Not Working

1. Check role assignment: `getUserRoles(userId)`
2. Check role permissions: `getRolePermissions(roleId)`
3. Check direct permissions: `getUserDirectPermissions(userId)`
4. Check cache: Clear cache and retry
5. Check audit log: Review authorization decisions

### Policy Always Denying

1. Verify policy registration: `hasPolicy(name)`
2. Check context data: Ensure required data is present
3. Test policy in isolation: Call `evaluatePolicy()` directly
4. Check for exceptions: Review logs for policy errors
5. Debug policy logic: Add logging inside policy function

### Ownership Not Working

1. Verify ownership record: `getResourceOwner(type, id)`
2. Check resource parameters: Ensure correct type and ID
3. Verify implicit permissions: Check if ownership grants the permission
4. Check for admin override: Admins may bypass ownership

## See Also

- [Authorization Setup Guide](AUTHORIZATION_SETUP.md)
- [Authorization Policies Guide](AUTHORIZATION_POLICIES.md)
- [Authorization API Documentation](AUTHORIZATION_API.md)
- [Authorization Best Practices](AUTHORIZATION_BEST_PRACTICES.md)
- [AuthorizationEngine API Reference](../src/AuthorizationEngine.h)
- [PermissionRepository API Reference](../src/PermissionRepository.h)
- [PolicyEngine API Reference](../src/PolicyEngine.h)
