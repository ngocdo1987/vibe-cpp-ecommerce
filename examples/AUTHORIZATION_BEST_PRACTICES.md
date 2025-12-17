# Authorization Best Practices Guide

This guide provides best practices, design patterns, and recommendations for implementing secure and maintainable authorization in the Poco Web Framework.

## Table of Contents

1. [RBAC Design Patterns](#rbac-design-patterns)
2. [Direct Permissions vs Roles](#direct-permissions-vs-roles)
3. [Ownership-Based Authorization](#ownership-based-authorization)
4. [Policy Design Patterns](#policy-design-patterns)
5. [Caching Strategies](#caching-strategies)
6. [Audit Logging Best Practices](#audit-logging-best-practices)
7. [Security Considerations](#security-considerations)
8. [Performance Optimization](#performance-optimization)
9. [Testing Authorization](#testing-authorization)
10. [Common Pitfalls](#common-pitfalls)

---

## RBAC Design Patterns

### 1. Role Hierarchy and Granularity

**Principle**: Design roles based on job functions, not individual users.

**Good Practice**:
```cpp
// Roles based on job functions
createRole("admin", "System administrator");
createRole("content_manager", "Manages all content");
createRole("editor", "Creates and edits content");
createRole("author", "Creates content only");
createRole("viewer", "Read-only access");
```

**Anti-Pattern**:
```cpp
// Don't create user-specific roles
createRole("john_smith_role", "John's custom permissions");  // BAD
createRole("temp_contractor_march", "Temporary role");       // BAD
```

**Recommendation**: Keep roles between 5-15 for most applications. Too few roles lack flexibility; too many become unmanageable.

### 2. Permission Naming Conventions

**Principle**: Use consistent, hierarchical naming with resource.action format.

**Good Practice**:
```cpp
// Clear, hierarchical permission names
Permission("posts.create");
Permission("posts.read");
Permission("posts.update");
Permission("posts.delete");
Permission("posts.publish");

Permission("users.create");
Permission("users.read");
Permission("users.update");
Permission("users.delete");

Permission("admin.access");
Permission("admin.settings");
```

**Anti-Pattern**:
```cpp
// Inconsistent or unclear naming
Permission("CreatePost");           // BAD: inconsistent casing
Permission("post_edit");            // BAD: inconsistent separator
Permission("canDeleteUsers");       // BAD: includes verb in name
Permission("manage_everything");    // BAD: too broad
```

**Recommendation**: 
- Use lowercase with dot separator: `resource.action`
- Keep resource names plural: `posts.create` not `post.create`
- Use standard CRUD actions: create, read, update, delete
- Add specific actions as needed: publish, approve, archive

### 3. Wildcard Permissions

**Principle**: Use wildcards for administrative roles, but be cautious.

**Good Practice**:
```cpp
// Admin role gets all permissions for a resource
auto adminRole = repo->createRole("admin");
repo->addPermissionToRole(adminRole->getId(), Permission("posts.*"));
repo->addPermissionToRole(adminRole->getId(), Permission("users.*"));
repo->addPermissionToRole(adminRole->getId(), Permission("admin.*"));
```

**Caution**:
```cpp
// Be very careful with global wildcards
Permission("*");  // DANGEROUS: grants ALL permissions
```

**Recommendation**:
- Use resource-specific wildcards: `posts.*` is safer than `*`
- Document which roles have wildcard permissions
- Regularly audit wildcard permission assignments
- Consider splitting super-admin from regular admin roles

### 4. Role Composition

**Principle**: Build complex roles from simpler ones through permission unions.

**Good Practice**:
```cpp
// Build roles incrementally
auto viewerRole = repo->createRole("viewer", "Read-only access");
repo->addPermissionToRole(viewerRole->getId(), Permission("posts.read"));
repo->addPermissionToRole(viewerRole->getId(), Permission("comments.read"));

auto authorRole = repo->createRole("author", "Can create content");
repo->addPermissionToRole(authorRole->getId(), Permission("posts.read"));
repo->addPermissionToRole(authorRole->getId(), Permission("posts.create"));
repo->addPermissionToRole(authorRole->getId(), Permission("comments.read"));
repo->addPermissionToRole(authorRole->getId(), Permission("comments.create"));

auto editorRole = repo->createRole("editor", "Can edit all content");
repo->addPermissionToRole(editorRole->getId(), Permission("posts.*"));
repo->addPermissionToRole(editorRole->getId(), Permission("comments.*"));

// Users can have multiple roles for permission union
repo->assignRoleToUser(userId, authorRole->getId());
repo->assignRoleToUser(userId, viewerRole->getId());  // Gets union of both
```

**Recommendation**:
- Assign multiple roles to users rather than creating hybrid roles
- Keep individual roles focused on specific job functions
- Use role combinations to handle edge cases

### 5. Least Privilege Principle

**Principle**: Grant minimum permissions necessary for users to perform their tasks.

**Good Practice**:
```cpp
// Start with minimal permissions
auto newUserRole = repo->createRole("new_user");
repo->addPermissionToRole(newUserRole->getId(), Permission("profile.read"));
repo->addPermissionToRole(newUserRole->getId(), Permission("profile.update"));

// Add permissions as needed
if (userNeedsContentAccess) {
    repo->assignRoleToUser(userId, contentRole->getId());
}
```

**Anti-Pattern**:
```cpp
// Don't grant broad permissions by default
auto defaultRole = repo->createRole("default");
repo->addPermissionToRole(defaultRole->getId(), Permission("*"));  // BAD
```

**Recommendation**:
- Start with read-only access
- Add write permissions only when justified
- Regularly review and remove unused permissions
- Use time-limited permissions for temporary access

---

## Direct Permissions vs Roles

### When to Use Roles

**Use roles when**:
- Permissions align with job functions or organizational roles
- Multiple users need the same set of permissions
- Permissions change together as a group
- You need to manage permissions at scale

**Example**:
```cpp
// Good use of roles: job function-based permissions
auto editorRole = repo->createRole("editor");
repo->addPermissionToRole(editorRole->getId(), Permission("posts.create"));
repo->addPermissionToRole(editorRole->getId(), Permission("posts.update"));
repo->addPermissionToRole(editorRole->getId(), Permission("posts.delete"));

// Assign to all editors
for (int editorId : editorUserIds) {
    repo->assignRoleToUser(editorId, editorRole->getId());
}

// When editor permissions change, update once
repo->addPermissionToRole(editorRole->getId(), Permission("posts.publish"));
// All editors automatically get the new permission
```

### When to Use Direct Permissions

**Use direct permissions when**:
- Permission is user-specific or exceptional
- Permission is temporary or experimental
- Permission doesn't fit any existing role
- You need fine-grained control for individual users

**Example**:
```cpp
// Good use of direct permissions: exceptional access
// User needs temporary access to a specific feature
repo->grantPermissionToUser(userId, Permission("beta.feature.access"));

// User needs one-off permission that doesn't fit a role
repo->grantPermissionToUser(userId, Permission("reports.export.financial"));

// Temporary elevated access
repo->grantPermissionToUser(userId, Permission("admin.emergency.access"));
// Remember to revoke later
```

### Combining Roles and Direct Permissions

**Best Practice**: Use roles for standard permissions, direct permissions for exceptions.

**Example**:
```cpp
// Standard permissions via role
auto authorRole = repo->createRole("author");
repo->addPermissionToRole(authorRole->getId(), Permission("posts.create"));
repo->addPermissionToRole(authorRole->getId(), Permission("posts.read"));
repo->assignRoleToUser(userId, authorRole->getId());

// Exception: this author can also publish (usually editor-only)
repo->grantPermissionToUser(userId, Permission("posts.publish"));

// User now has: posts.create, posts.read (from role) + posts.publish (direct)
```

### Permission Audit Trail

**Recommendation**: Document why direct permissions were granted.

**Good Practice**:
```cpp
// Add comments or metadata when granting direct permissions
repo->grantPermissionToUser(userId, Permission("admin.emergency.access"));
// Log the reason
logger->info("Granted emergency admin access to user " + std::to_string(userId) + 
             " - Reason: Production incident #12345, Approved by: Jane Doe");

// Set reminder to review
schedulePermissionReview(userId, "admin.emergency.access", 7); // Review in 7 days
```

---

## Ownership-Based Authorization

### 1. When to Use Ownership

**Use ownership-based authorization when**:
- Resources have a clear owner (creator)
- Owners should have special privileges on their resources
- You want to allow users to manage their own content
- Access control is resource-instance specific

**Example**:
```cpp
// User creates a post
void PostController::create() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto permRepo = _container->resolve<PermissionRepository>("permissionRepository");
    
    // Create post
    int postId = createPostInDatabase(title, content, user->getId());
    
    // Set ownership - owner can update/delete their own posts
    permRepo->setResourceOwner("posts", postId, user->getId());
}

// Check ownership before allowing update
void PostController::update() {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto user = AuthenticationMiddleware::getUser(*_request);
    int postId = std::stoi(_request->getRouteParam("id"));
    
    // Owner can update, OR user has posts.update permission
    if (!authzEngine->can(user->getId(), "posts.update", "posts", postId)) {
        throw InsufficientPermissionsException("posts.update");
    }
    
    // Proceed with update
}
```

### 2. Ownership vs Permissions

**Principle**: Ownership grants implicit permissions, but explicit permissions can override.

**Pattern**:
```cpp
// Authorization check order:
// 1. Check explicit permissions (roles/direct)
// 2. Check ownership
// 3. Check policies

// Example: Admins can edit any post, owners can edit their own
bool canEdit = authzEngine->can(userId, "posts.update") ||  // Admin permission
               authzEngine->owns(userId, "posts", postId);   // Or owner
```

**Recommendation**:
- Ownership should grant read, update, delete by default
- Admins should be able to override ownership
- Document which permissions override ownership

### 3. Ownership Transfer

**Best Practice**: Handle ownership transfer carefully with proper authorization.

**Good Practice**:
```cpp
void PostController::transferOwnership() {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto permRepo = _container->resolve<PermissionRepository>("permissionRepository");
    auto user = AuthenticationMiddleware::getUser(*_request);
    
    int postId = std::stoi(_request->getRouteParam("id"));
    int newOwnerId = std::stoi(_request->getParam("new_owner_id"));
    
    // Only current owner or admin can transfer ownership
    bool isOwner = authzEngine->owns(user->getId(), "posts", postId);
    bool isAdmin = authzEngine->can(user->getId(), "admin.access");
    
    if (!isOwner && !isAdmin) {
        throw InsufficientPermissionsException("transfer ownership");
    }
    
    // Transfer ownership
    permRepo->setResourceOwner("posts", postId, newOwnerId);
    
    // Invalidate cache for both old and new owner
    auto cache = _container->resolve<AuthorizationCache>("authorizationCache");
    cache->invalidateUser(user->getId());
    cache->invalidateUser(newOwnerId);
    cache->invalidateResource("posts", postId);
    
    // Audit log
    logger->info("Ownership transferred: post " + std::to_string(postId) + 
                 " from user " + std::to_string(user->getId()) + 
                 " to user " + std::to_string(newOwnerId));
}
```

### 4. Shared Ownership

**Pattern**: For resources with multiple owners or collaborators.

**Implementation**:
```cpp
// Option 1: Use direct permissions for collaborators
void addCollaborator(int postId, int collaboratorId) {
    auto permRepo = _container->resolve<PermissionRepository>("permissionRepository");
    
    // Grant specific permissions to collaborator
    repo->grantPermissionToUser(collaboratorId, 
        Permission("posts.update.post_" + std::to_string(postId)));
}

// Option 2: Create a custom policy for shared resources
policyEngine->registerPolicy("is_collaborator", [](const AuthorizationContext& ctx) {
    // Check if user is in collaborators list for this resource
    auto collaborators = getCollaborators(ctx.resourceType, ctx.resourceId.value());
    return std::find(collaborators.begin(), collaborators.end(), 
                     ctx.user->getId()) != collaborators.end();
});

// Option 3: Use resource attributes
AuthorizationContext context;
context.resourceAttributes["collaborators"] = getCollaboratorIds(postId);

policyEngine->registerPolicy("is_collaborator", [](const AuthorizationContext& ctx) {
    auto collaboratorIds = ctx.resourceAttributes["collaborators"];
    return collaboratorIds.find(std::to_string(ctx.user->getId())) != std::string::npos;
});
```

**Recommendation**: For complex sharing scenarios, use policies rather than direct permissions.

### 5. Ownership Hierarchies

**Pattern**: Handle nested resource ownership (e.g., comments belong to posts).

**Implementation**:
```cpp
// Check ownership at multiple levels
bool canDeleteComment(int userId, int commentId) {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    
    // User can delete if:
    // 1. They own the comment
    if (authzEngine->owns(userId, "comments", commentId)) {
        return true;
    }
    
    // 2. They own the parent post
    int postId = getPostIdForComment(commentId);
    if (authzEngine->owns(userId, "posts", postId)) {
        return true;
    }
    
    // 3. They have admin permission
    if (authzEngine->can(userId, "admin.access")) {
        return true;
    }
    
    return false;
}
```

---

## Policy Design Patterns

### 1. Time-Based Policies

**Use case**: Restrict access based on time of day, day of week, or date ranges.

**Implementation**:
```cpp
// Business hours policy
policyEngine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
    auto now = Poco::DateTime();
    int hour = now.hour();
    int dayOfWeek = now.dayOfWeek();
    
    // Monday-Friday, 9 AM to 5 PM
    return (dayOfWeek >= 1 && dayOfWeek <= 5) && (hour >= 9 && hour < 17);
});

// Maintenance window policy
policyEngine->registerPolicy("not_maintenance", [](const AuthorizationContext& ctx) {
    auto now = Poco::DateTime();
    int hour = now.hour();
    
    // Deny access during maintenance (2 AM - 4 AM)
    return !(hour >= 2 && hour < 4);
});

// Date range policy
policyEngine->registerPolicy("beta_period", [](const AuthorizationContext& ctx) {
    auto now = Poco::DateTime();
    auto betaStart = Poco::DateTime(2024, 1, 1);
    auto betaEnd = Poco::DateTime(2024, 3, 31);
    
    return now >= betaStart && now <= betaEnd;
});
```

### 2. Attribute-Based Policies

**Use case**: Make decisions based on user or resource attributes.

**Implementation**:
```cpp
// Department-based policy
policyEngine->registerPolicy("same_department", [](const AuthorizationContext& ctx) {
    auto userDept = ctx.user->getAttribute("department");
    auto resourceDept = ctx.resourceAttributes["department"];
    return userDept == resourceDept;
});

// Seniority-based policy
policyEngine->registerPolicy("senior_staff", [](const AuthorizationContext& ctx) {
    auto yearsOfService = std::stoi(ctx.user->getAttribute("years_of_service"));
    return yearsOfService >= 5;
});

// Classification-based policy
policyEngine->registerPolicy("clearance_level", [](const AuthorizationContext& ctx) {
    auto userClearance = std::stoi(ctx.user->getAttribute("clearance_level"));
    auto resourceClearance = std::stoi(ctx.resourceAttributes["clearance_level"]);
    return userClearance >= resourceClearance;
});

// Geographic policy
policyEngine->registerPolicy("same_region", [](const AuthorizationContext& ctx) {
    auto userRegion = ctx.user->getAttribute("region");
    auto resourceRegion = ctx.resourceAttributes["region"];
    return userRegion == resourceRegion;
});
```

### 3. Network-Based Policies

**Use case**: Restrict access based on IP address or network location.

**Implementation**:
```cpp
// IP whitelist policy
policyEngine->registerPolicy("ip_whitelist", [](const AuthorizationContext& ctx) {
    std::vector<std::string> allowedIPs = {
        "192.168.1.0/24",
        "10.0.0.0/8",
        "172.16.0.0/12"
    };
    
    return isIpInRanges(ctx.ipAddress, allowedIPs);
});

// Internal network policy
policyEngine->registerPolicy("internal_network", [](const AuthorizationContext& ctx) {
    return ctx.ipAddress.substr(0, 7) == "192.168" ||
           ctx.ipAddress.substr(0, 3) == "10.";
});

// VPN required policy
policyEngine->registerPolicy("vpn_required", [](const AuthorizationContext& ctx) {
    // Check if request came through VPN
    auto vpnHeader = ctx.requestData["X-VPN-Connected"];
    return vpnHeader == "true";
});
```

### 4. Rate Limiting Policies

**Use case**: Limit access based on usage patterns.

**Implementation**:
```cpp
// Request rate limiting
class RateLimitPolicy {
private:
    std::map<int, std::vector<Poco::DateTime>> requestHistory;
    int maxRequests;
    int timeWindowSeconds;
    
public:
    RateLimitPolicy(int maxReq, int windowSec) 
        : maxRequests(maxReq), timeWindowSeconds(windowSec) {}
    
    bool evaluate(const AuthorizationContext& ctx) {
        int userId = ctx.user->getId();
        auto now = Poco::DateTime();
        auto cutoff = now - Poco::Timespan(timeWindowSeconds, 0);
        
        // Remove old requests
        auto& history = requestHistory[userId];
        history.erase(
            std::remove_if(history.begin(), history.end(),
                [cutoff](const Poco::DateTime& dt) { return dt < cutoff; }),
            history.end()
        );
        
        // Check if under limit
        if (history.size() >= maxRequests) {
            return false;
        }
        
        // Record this request
        history.push_back(now);
        return true;
    }
};

// Register rate limit policy
auto rateLimiter = std::make_shared<RateLimitPolicy>(100, 3600); // 100 req/hour
policyEngine->registerPolicy("rate_limit", 
    [rateLimiter](const AuthorizationContext& ctx) {
        return rateLimiter->evaluate(ctx);
    }
);
```

### 5. Composite Policies

**Use case**: Combine multiple policies with complex logic.

**Implementation**:
```cpp
// AND composition: all policies must pass
policyEngine->registerPolicy("secure_access", [&](const AuthorizationContext& ctx) {
    return policyEngine->evaluateAll({
        "business_hours",
        "internal_network",
        "same_department"
    }, ctx);
});

// OR composition: any policy can pass
policyEngine->registerPolicy("privileged_access", [&](const AuthorizationContext& ctx) {
    return policyEngine->evaluateAny({
        "is_admin",
        "is_owner",
        "is_collaborator"
    }, ctx);
});

// Complex logic: custom combinations
policyEngine->registerPolicy("conditional_access", [&](const AuthorizationContext& ctx) {
    // Admins can access anytime
    if (policyEngine->evaluatePolicy("is_admin", ctx)) {
        return true;
    }
    
    // Regular users only during business hours from internal network
    return policyEngine->evaluateAll({
        "business_hours",
        "internal_network"
    }, ctx);
});
```

### 6. Policy Testing and Validation

**Best Practice**: Test policies thoroughly before deployment.

**Implementation**:
```cpp
// Unit test for policies
void testBusinessHoursPolicy() {
    PolicyEngine engine;
    engine.registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
        auto now = Poco::DateTime();
        int hour = now.hour();
        return hour >= 9 && hour < 17;
    });
    
    // Test during business hours
    AuthorizationContext ctx1;
    ctx1.timestamp = Poco::DateTime(2024, 1, 15, 10, 0, 0); // 10 AM Monday
    assert(engine.evaluatePolicy("business_hours", ctx1) == true);
    
    // Test outside business hours
    AuthorizationContext ctx2;
    ctx2.timestamp = Poco::DateTime(2024, 1, 15, 20, 0, 0); // 8 PM Monday
    assert(engine.evaluatePolicy("business_hours", ctx2) == false);
}
```

**Recommendation**:
- Write unit tests for all custom policies
- Test edge cases (midnight, weekends, holidays)
- Log policy evaluation failures for debugging
- Document policy behavior and requirements

---

## Caching Strategies

### 1. When to Enable Caching

**Enable caching when**:
- Authorization checks are frequent
- Permission data changes infrequently
- Database queries are a performance bottleneck
- You have predictable access patterns

**Disable caching when**:
- Permissions change very frequently
- Real-time permission updates are critical
- Memory is constrained
- You're debugging authorization issues

### 2. Cache TTL Configuration

**Principle**: Balance freshness with performance.

**Recommendations**:
```cpp
// High-security applications: short TTL
auto cache = std::make_shared<AuthorizationCache>(60, 10000);  // 1 minute

// Standard applications: medium TTL
auto cache = std::make_shared<AuthorizationCache>(300, 10000); // 5 minutes (default)

// Read-heavy applications: longer TTL
auto cache = std::make_shared<AuthorizationCache>(900, 10000); // 15 minutes

// Very stable permissions: long TTL
auto cache = std::make_shared<AuthorizationCache>(3600, 10000); // 1 hour
```

**Factors to consider**:
- How often permissions change
- Security requirements
- User experience expectations
- System load patterns

### 3. Cache Invalidation Strategies

**Principle**: Invalidate cache proactively when permissions change.

**Best Practice**:
```cpp
// Invalidate when user permissions change
void grantPermissionWithInvalidation(int userId, const Permission& perm) {
    auto permRepo = _container->resolve<PermissionRepository>("permissionRepository");
    auto cache = _container->resolve<AuthorizationCache>("authorizationCache");
    
    // Grant permission
    permRepo->grantPermissionToUser(userId, perm);
    
    // Invalidate user's cache
    cache->invalidateUser(userId);
}

// Invalidate when role permissions change
void updateRolePermissionsWithInvalidation(int roleId, const Permission& perm) {
    auto permRepo = _container->resolve<PermissionRepository>("permissionRepository");
    auto cache = _container->resolve<AuthorizationCache>("authorizationCache");
    
    // Update role
    permRepo->addPermissionToRole(roleId, perm);
    
    // Invalidate all users with this role
    auto usersWithRole = getUsersWithRole(roleId);
    for (int userId : usersWithRole) {
        cache->invalidateUser(userId);
    }
    
    // Or invalidate by permission
    cache->invalidatePermission(perm.getName());
}

// Invalidate when ownership changes
void transferOwnershipWithInvalidation(const std::string& resourceType, 
                                       int resourceId, 
                                       int oldOwnerId, 
                                       int newOwnerId) {
    auto permRepo = _container->resolve<PermissionRepository>("permissionRepository");
    auto cache = _container->resolve<AuthorizationCache>("authorizationCache");
    
    // Transfer ownership
    permRepo->setResourceOwner(resourceType, resourceId, newOwnerId);
    
    // Invalidate both users
    cache->invalidateUser(oldOwnerId);
    cache->invalidateUser(newOwnerId);
    
    // Invalidate resource
    cache->invalidateResource(resourceType, resourceId);
}
```

### 4. Cache Monitoring

**Best Practice**: Monitor cache performance to optimize configuration.

**Implementation**:
```cpp
// Periodic cache statistics logging
void logCacheStatistics() {
    auto cache = _container->resolve<AuthorizationCache>("authorizationCache");
    auto logger = _container->resolve<Logger>("logger");
    
    double hitRate = cache->hitRate();
    size_t size = cache->size();
    
    logger->info("Authorization cache statistics:");
    logger->info("  Hit rate: " + std::to_string(hitRate * 100) + "%");
    logger->info("  Size: " + std::to_string(size) + " entries");
    
    // Alert if hit rate is too low
    if (hitRate < 0.5) {
        logger->warning("Cache hit rate below 50% - consider adjusting TTL or size");
    }
    
    // Alert if cache is full
    if (size >= 9500) {  // 95% of max size
        logger->warning("Cache nearly full - consider increasing max size");
    }
}

// Schedule periodic monitoring
scheduleTask(logCacheStatistics, 300); // Every 5 minutes
```

### 5. Cache Warming

**Pattern**: Pre-populate cache for common authorization checks.

**Implementation**:
```cpp
// Warm cache on application startup
void warmAuthorizationCache() {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto cache = _container->resolve<AuthorizationCache>("authorizationCache");
    
    // Get active users
    auto activeUsers = getActiveUsers();
    
    // Pre-cache common permissions
    std::vector<std::string> commonPermissions = {
        "posts.read",
        "posts.create",
        "comments.read",
        "profile.read"
    };
    
    for (int userId : activeUsers) {
        for (const auto& perm : commonPermissions) {
            // This will cache the result
            authzEngine->can(userId, perm);
        }
    }
    
    logger->info("Cache warmed with " + 
                 std::to_string(activeUsers.size() * commonPermissions.size()) + 
                 " entries");
}
```

### 6. Selective Caching

**Pattern**: Cache some decisions but not others.

**Implementation**:
```cpp
// Don't cache time-sensitive or policy-based decisions
AuthorizationDecision authorize(const AuthorizationContext& context) {
    // Check if this decision should be cached
    bool shouldCache = true;
    
    // Don't cache if policies are involved (they may be time-sensitive)
    if (!context.policies.empty()) {
        shouldCache = false;
    }
    
    // Don't cache admin permissions (security-critical)
    if (context.permission.getName().find("admin.") == 0) {
        shouldCache = false;
    }
    
    // Check cache if appropriate
    if (shouldCache) {
        CacheKey key{context.user->getId(), context.permission.getName(), 
                     context.resourceType.value_or(""), context.resourceId.value_or(0)};
        auto cached = cache->get(key);
        if (cached.has_value()) {
            return cached.value();
        }
    }
    
    // Evaluate authorization
    auto decision = evaluateAuthorization(context);
    
    // Cache if appropriate
    if (shouldCache) {
        CacheKey key{context.user->getId(), context.permission.getName(), 
                     context.resourceType.value_or(""), context.resourceId.value_or(0)};
        cache->put(key, decision);
    }
    
    return decision;
}
```

---

## Audit Logging Best Practices

### 1. What to Log

**Principle**: Log enough for security monitoring without overwhelming storage.

**Recommended logging strategy**:
```cpp
// Configure based on environment
AuthorizationConfig config;

// Production: log denials only (default)
config.auditEnabled = true;
config.auditLogGranted = false;

// High-security: log everything
config.auditEnabled = true;
config.auditLogGranted = true;

// Development: log everything with verbose errors
config.auditEnabled = true;
config.auditLogGranted = true;
config.verboseErrors = true;
```

**What to always log**:
- All authorization denials
- Admin permission checks (granted or denied)
- Ownership transfers
- Permission changes
- Policy evaluation failures

**What to optionally log**:
- Successful authorization (in high-security environments)
- Common read operations (may create too much data)

### 2. Audit Log Retention

**Best Practice**: Implement retention policies based on compliance requirements.

**Implementation**:
```cpp
// Scheduled cleanup task
void cleanupOldAuditLogs() {
    auto auditor = _container->resolve<AuthorizationAuditor>("authorizationAuditor");
    auto config = _container->resolve<AuthorizationConfig>("authorizationConfig");
    
    // Calculate cutoff date
    auto cutoff = Poco::DateTime() - Poco::Timespan(config.auditRetentionDays, 0, 0, 0, 0);
    
    // Delete old logs
    auditor->deleteOlderThan(cutoff);
    
    logger->info("Deleted audit logs older than " + 
                 std::to_string(config.auditRetentionDays) + " days");
}

// Schedule daily cleanup
scheduleTask(cleanupOldAuditLogs, 86400); // Every 24 hours
```

**Retention recommendations**:
- Compliance-driven: 90-365 days (or as required)
- Security monitoring: 30-90 days
- Development: 7-30 days

### 3. Audit Log Analysis

**Best Practice**: Regularly analyze audit logs for security insights.

**Implementation**:
```cpp
// Detect suspicious patterns
void analyzeAuditLogs() {
    auto auditor = _container->resolve<AuthorizationAuditor>("authorizationAuditor");
    auto from = Poco::DateTime() - Poco::Timespan(1, 0, 0, 0, 0); // Last 24 hours
    auto to = Poco::DateTime();
    
    // Find users with many denials
    auto denials = auditor->findDenials(from, to);
    std::map<int, int> denialCounts;
    for (const auto& entry : denials) {
        denialCounts[entry.userId]++;
    }
    
    for (const auto& [userId, count] : denialCounts) {
        if (count > 50) {  // Threshold
            logger->warning("User " + std::to_string(userId) + 
                          " has " + std::to_string(count) + 
                          " authorization denials in 24 hours");
            // Alert security team
        }
    }
    
    // Find unusual permission attempts
    for (const auto& entry : denials) {
        if (entry.permission.find("admin.") == 0) {
            logger->warning("User " + std::to_string(entry.userId) + 
                          " attempted admin permission: " + entry.permission);
        }
    }
}

// Generate audit reports
void generateAuditReport(const Poco::DateTime& from, const Poco::DateTime& to) {
    auto auditor = _container->resolve<AuthorizationAuditor>("authorizationAuditor");
    
    // Get all audit entries
    auto entries = auditor->findAll(from, to);
    
    // Aggregate statistics
    int totalChecks = entries.size();
    int denials = 0;
    std::map<std::string, int> permissionCounts;
    std::map<int, int> userCounts;
    
    for (const auto& entry : entries) {
        if (!entry.granted) denials++;
        permissionCounts[entry.permission]++;
        userCounts[entry.userId]++;
    }
    
    // Generate report
    std::cout << "Authorization Audit Report\n";
    std::cout << "Period: " << from.toString() << " to " << to.toString() << "\n";
    std::cout << "Total checks: " << totalChecks << "\n";
    std::cout << "Denials: " << denials << " (" 
              << (denials * 100.0 / totalChecks) << "%)\n";
    std::cout << "\nTop permissions checked:\n";
    // ... output top permissions
}
```

### 4. Audit Log Security

**Best Practice**: Protect audit logs from tampering.

**Recommendations**:
- Store audit logs in append-only tables
- Use separate database credentials for audit writes
- Implement log integrity checks (checksums/hashes)
- Restrict access to audit logs
- Consider write-once storage for compliance

**Implementation**:
```cpp
// Audit log with integrity check
struct SecureAuditEntry {
    AuditEntry entry;
    std::string hash;  // SHA-256 of entry + previous hash
};

class SecureAuditor : public AuthorizationAuditor {
private:
    std::string lastHash;
    
    std::string calculateHash(const AuditEntry& entry) {
        // Combine entry data with previous hash
        std::string data = std::to_string(entry.userId) + 
                          entry.permission + 
                          std::to_string(entry.granted) + 
                          lastHash;
        return sha256(data);
    }
    
public:
    void log(const AuthorizationContext& context, 
             const AuthorizationDecision& decision) override {
        // Create entry
        AuditEntry entry = createEntry(context, decision);
        
        // Calculate hash
        std::string hash = calculateHash(entry);
        
        // Store with hash
        storeSecureEntry(entry, hash);
        
        // Update last hash
        lastHash = hash;
    }
    
    bool verifyIntegrity() {
        // Verify hash chain
        auto entries = getAllEntries();
        std::string expectedHash = "";
        
        for (const auto& entry : entries) {
            std::string calculatedHash = calculateHashFromEntry(entry, expectedHash);
            if (calculatedHash != entry.hash) {
                return false;  // Integrity violation
            }
            expectedHash = entry.hash;
        }
        
        return true;
    }
};
```

### 5. Real-Time Alerting

**Best Practice**: Alert on critical authorization events.

**Implementation**:
```cpp
// Real-time alerting on critical events
class AlertingAuditor : public AuthorizationAuditor {
private:
    std::shared_ptr<AlertService> alertService;
    
public:
    void log(const AuthorizationContext& context, 
             const AuthorizationDecision& decision) override {
        // Standard logging
        AuthorizationAuditor::log(context, decision);
        
        // Check for alert conditions
        if (!decision.granted) {
            // Alert on admin permission denials
            if (context.permission.getName().find("admin.") == 0) {
                alertService->sendAlert(
                    "CRITICAL",
                    "Admin permission denied",
                    "User " + std::to_string(context.user->getId()) + 
                    " denied " + context.permission.getName()
                );
            }
            
            // Alert on repeated denials
            auto recentDenials = countRecentDenials(context.user->getId(), 300); // 5 min
            if (recentDenials > 10) {
                alertService->sendAlert(
                    "WARNING",
                    "Multiple authorization denials",
                    "User " + std::to_string(context.user->getId()) + 
                    " has " + std::to_string(recentDenials) + " denials in 5 minutes"
                );
            }
        }
        
        // Alert on unusual access patterns
        if (isUnusualAccess(context)) {
            alertService->sendAlert(
                "INFO",
                "Unusual access pattern",
                "User " + std::to_string(context.user->getId()) + 
                " accessing " + context.permission.getName() + 
                " from " + context.ipAddress
            );
        }
    }
};
```

---

## Security Considerations

### 1. Deny by Default

**Principle**: Always deny access unless explicitly granted.

**Good Practice**:
```cpp
AuthorizationDecision authorize(const AuthorizationContext& context) {
    // Start with denial
    bool granted = false;
    std::string reason = "No matching permissions";
    
    // Check various sources
    if (checkDirectPermissions(context)) {
        granted = true;
        reason = "Direct permission";
    } else if (checkRolePermissions(context)) {
        granted = true;
        reason = "Role permission";
    } else if (checkOwnership(context)) {
        granted = true;
        reason = "Resource owner";
    } else if (checkPolicies(context)) {
        granted = true;
        reason = "Policy approved";
    }
    
    // Return decision (defaults to denial if nothing matched)
    return granted ? AuthorizationDecision::allow(reason) 
                   : AuthorizationDecision::deny(reason);
}
```

### 2. Secure Error Messages

**Principle**: Don't leak sensitive information in error messages.

**Good Practice**:
```cpp
// Production: generic error
if (!decision.granted) {
    response->setStatus(403);
    response->json({
        {"success", false},
        {"error", "Access denied"}  // Generic message
    });
}

// Development: detailed error
if (!decision.granted && config.verboseErrors) {
    response->setStatus(403);
    response->json({
        {"success", false},
        {"error", "Access denied"},
        {"reason", decision.reason},
        {"required_permission", context.permission.getName()},
        {"user_permissions", getUserPermissions(userId)}
    });
}
```

**Anti-Pattern**:
```cpp
// DON'T reveal internal details in production
response->json({
    {"error", "User lacks permission: admin.delete_users"},  // BAD
    {"user_roles", ["editor", "viewer"]},                    // BAD
    {"required_roles", ["admin"]}                            // BAD
});
```

### 3. Authentication vs Authorization

**Principle**: Always authenticate before authorizing.

**Good Practice**:
```cpp
// Correct middleware order
router.addRoute("GET", "/protected", "ProtectedController", "index")
      ->setMiddleware(authenticationMW)  // First: verify identity
      ->setMiddleware(authorizationMW);  // Second: check permissions

// Return correct status codes
if (!isAuthenticated) {
    return 401;  // Unauthorized (not authenticated)
}

if (!isAuthorized) {
    return 403;  // Forbidden (authenticated but not authorized)
}
```

### 4. Prevent Privilege Escalation

**Principle**: Users should not be able to grant themselves permissions.

**Good Practice**:
```cpp
void grantPermission(int targetUserId, const Permission& perm) {
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    auto currentUser = AuthenticationMiddleware::getUser(*_request);
    
    // Prevent self-granting
    if (currentUser->getId() == targetUserId) {
        throw SecurityException("Cannot grant permissions to yourself");
    }
    
    // Require admin permission to grant permissions
    if (!authzEngine->can(currentUser->getId(), "admin.manage_permissions")) {
        throw InsufficientPermissionsException("admin.manage_permissions");
    }
    
    // Prevent granting permissions you don't have
    if (!authzEngine->can(currentUser->getId(), perm.getName())) {
        throw SecurityException("Cannot grant permissions you don't have");
    }
    
    // Grant permission
    permRepo->grantPermissionToUser(targetUserId, perm);
}
```

### 5. Secure Policy Evaluation

**Principle**: Handle policy exceptions safely.

**Good Practice**:
```cpp
bool evaluatePolicy(const std::string& name, const AuthorizationContext& context) {
    try {
        auto it = _policies.find(name);
        if (it == _policies.end()) {
            throw std::runtime_error("Policy not found: " + name);
        }
        
        // Evaluate policy
        return it->second(context);
        
    } catch (const std::exception& e) {
        // Log error
        if (_logger) {
            _logger->error("Policy evaluation failed: " + name + 
                          " - " + std::string(e.what()));
        }
        
        // Deny access on exception (fail secure)
        return false;
    }
}
```

### 6. Input Validation

**Principle**: Validate all authorization inputs.

**Good Practice**:
```cpp
AuthorizationDecision authorize(const AuthorizationContext& context) {
    // Validate inputs
    if (!context.user) {
        throw std::invalid_argument("User is required");
    }
    
    if (context.permission.getName().empty()) {
        throw std::invalid_argument("Permission name cannot be empty");
    }
    
    if (context.resourceType.has_value() && context.resourceType->empty()) {
        throw std::invalid_argument("Resource type cannot be empty");
    }
    
    // Sanitize permission name
    std::string permName = context.permission.getName();
    if (!isValidPermissionName(permName)) {
        throw std::invalid_argument("Invalid permission name format");
    }
    
    // Proceed with authorization
    // ...
}

bool isValidPermissionName(const std::string& name) {
    // Only allow alphanumeric, dots, and underscores
    return std::regex_match(name, std::regex("^[a-z0-9._]+$"));
}
```

---

## Performance Optimization

### 1. Batch Permission Checks

**Pattern**: Check multiple permissions in one database query.

**Implementation**:
```cpp
// Instead of multiple individual checks
bool canCreate = authzEngine->can(userId, "posts.create");
bool canUpdate = authzEngine->can(userId, "posts.update");
bool canDelete = authzEngine->can(userId, "posts.delete");

// Use batch check
std::vector<std::string> permissions = {"posts.create", "posts.update", "posts.delete"};
auto results = authzEngine->canBatch(userId, permissions);
// Returns map<string, bool> with results for each permission
```

### 2. Lazy Loading

**Pattern**: Only load permissions when needed.

**Implementation**:
```cpp
class LazyUserPermissions {
private:
    int userId;
    std::shared_ptr<PermissionRepository> repo;
    mutable std::optional<std::vector<Permission>> cachedPermissions;
    
public:
    LazyUserPermissions(int uid, std::shared_ptr<PermissionRepository> r)
        : userId(uid), repo(r) {}
    
    const std::vector<Permission>& getPermissions() const {
        if (!cachedPermissions.has_value()) {
            // Load on first access
            cachedPermissions = repo->getAllUserPermissions(userId);
        }
        return cachedPermissions.value();
    }
    
    void invalidate() {
        cachedPermissions.reset();
    }
};
```

### 3. Database Query Optimization

**Best Practice**: Use proper indexes and efficient queries.

**Implementation**:
```sql
-- Ensure indexes exist on frequently queried columns
CREATE INDEX idx_user_roles_user_id ON user_roles(user_id);
CREATE INDEX idx_user_permissions_user_id ON user_permissions(user_id);
CREATE INDEX idx_role_permissions_role_id ON role_permissions(role_id);
CREATE INDEX idx_resource_ownership_owner_id ON resource_ownership(owner_id);
CREATE INDEX idx_resource_ownership_lookup ON resource_ownership(resource_type, resource_id);

-- Use efficient queries
-- Instead of multiple queries, use JOINs
SELECT DISTINCT p.name
FROM permissions p
LEFT JOIN role_permissions rp ON p.id = rp.permission_id
LEFT JOIN user_roles ur ON rp.role_id = ur.role_id
LEFT JOIN user_permissions up ON p.id = up.permission_id
WHERE ur.user_id = ? OR up.user_id = ?;
```

### 4. Minimize Policy Complexity

**Principle**: Keep policies simple and fast.

**Good Practice**:
```cpp
// Fast policy: simple checks
policyEngine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
    int hour = Poco::DateTime().hour();
    return hour >= 9 && hour < 17;
});

// Avoid expensive operations in policies
policyEngine->registerPolicy("department_check", [](const AuthorizationContext& ctx) {
    // BAD: database query in policy
    // auto dept = queryDatabase("SELECT department FROM users WHERE id = ?", ctx.user->getId());
    
    // GOOD: use cached user attributes
    auto dept = ctx.user->getAttribute("department");
    return dept == ctx.resourceAttributes["department"];
});
```

### 5. Connection Pooling

**Best Practice**: Use database connection pooling for authorization queries.

**Implementation**:
```cpp
// Configure connection pool
DatabaseConfig dbConfig;
dbConfig.maxConnections = 20;
dbConfig.minConnections = 5;
dbConfig.connectionTimeout = 5000;

auto connectionPool = std::make_shared<DatabaseConnectionPool>(dbConfig);

// Use pooled connections in repository
class PermissionRepository {
private:
    std::shared_ptr<DatabaseConnectionPool> pool;
    
public:
    std::vector<Permission> getAllUserPermissions(int userId) {
        auto conn = pool->getConnection();  // Get from pool
        // Execute query
        auto result = conn->execute(query);
        // Connection automatically returned to pool
        return result;
    }
};
```

---

## Testing Authorization

### 1. Unit Testing Permissions

**Best Practice**: Test permission logic in isolation.

**Implementation**:
```cpp
// Test permission matching
void testPermissionMatching() {
    Permission wildcard("posts.*");
    Permission specific("posts.create");
    
    assert(wildcard.matches(specific) == true);
    assert(specific.matches(wildcard) == false);
    assert(specific.matches(specific) == true);
}

// Test role permissions
void testRolePermissions() {
    Role editor(1, "editor");
    editor.addPermission(Permission("posts.create"));
    editor.addPermission(Permission("posts.update"));
    
    assert(editor.hasPermission(Permission("posts.create")) == true);
    assert(editor.hasPermission(Permission("posts.delete")) == false);
}
```

### 2. Integration Testing

**Best Practice**: Test complete authorization flows.

**Implementation**:
```cpp
void testRBACFlow() {
    // Setup
    auto repo = createTestRepository();
    auto engine = createTestAuthorizationEngine();
    
    // Create role with permissions
    auto editorRole = repo->createRole("editor");
    repo->addPermissionToRole(editorRole->getId(), Permission("posts.create"));
    repo->addPermissionToRole(editorRole->getId(), Permission("posts.update"));
    
    // Assign role to user
    int userId = 123;
    repo->assignRoleToUser(userId, editorRole->getId());
    
    // Test authorization
    assert(engine->can(userId, "posts.create") == true);
    assert(engine->can(userId, "posts.update") == true);
    assert(engine->can(userId, "posts.delete") == false);
    
    // Test role removal
    repo->removeRoleFromUser(userId, editorRole->getId());
    assert(engine->can(userId, "posts.create") == false);
}

void testOwnershipAuthorization() {
    auto repo = createTestRepository();
    auto engine = createTestAuthorizationEngine();
    
    int ownerId = 123;
    int otherId = 456;
    int postId = 789;
    
    // Set ownership
    repo->setResourceOwner("posts", postId, ownerId);
    
    // Owner can access
    assert(engine->can(ownerId, "posts.update", "posts", postId) == true);
    
    // Non-owner cannot
    assert(engine->can(otherId, "posts.update", "posts", postId) == false);
}
```

### 3. Policy Testing

**Best Practice**: Test policies with various contexts.

**Implementation**:
```cpp
void testBusinessHoursPolicy() {
    PolicyEngine engine;
    
    engine.registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
        int hour = ctx.timestamp.hour();
        return hour >= 9 && hour < 17;
    });
    
    // Test during business hours
    AuthorizationContext ctx1;
    ctx1.timestamp = Poco::DateTime(2024, 1, 15, 10, 0, 0);
    assert(engine.evaluatePolicy("business_hours", ctx1) == true);
    
    // Test outside business hours
    AuthorizationContext ctx2;
    ctx2.timestamp = Poco::DateTime(2024, 1, 15, 20, 0, 0);
    assert(engine.evaluatePolicy("business_hours", ctx2) == false);
    
    // Test edge cases
    AuthorizationContext ctx3;
    ctx3.timestamp = Poco::DateTime(2024, 1, 15, 9, 0, 0);  // Exactly 9 AM
    assert(engine.evaluatePolicy("business_hours", ctx3) == true);
}
```

### 4. Middleware Testing

**Best Practice**: Test authorization middleware behavior.

**Implementation**:
```cpp
void testAuthorizationMiddleware() {
    auto middleware = createTestAuthorizationMiddleware();
    
    // Setup route permissions
    RoutePermissions perms;
    perms.requiredPermissions = {"posts.create"};
    middleware->setPermissions(perms);
    
    // Test authorized user
    auto authorizedRequest = createTestRequest(userWithPermission);
    auto response1 = Response();
    bool allowed = middleware->handleRequest(authorizedRequest, response1);
    assert(allowed == true);
    
    // Test unauthorized user
    auto unauthorizedRequest = createTestRequest(userWithoutPermission);
    auto response2 = Response();
    bool denied = middleware->handleRequest(unauthorizedRequest, response2);
    assert(denied == false);
    assert(response2.getStatus() == 403);
}
```

### 5. Cache Testing

**Best Practice**: Test cache behavior and invalidation.

**Implementation**:
```cpp
void testAuthorizationCache() {
    auto cache = std::make_shared<AuthorizationCache>(300, 1000);
    
    // Test cache put and get
    CacheKey key{123, "posts.create", "posts", 456};
    auto decision = AuthorizationDecision::allow();
    cache->put(key, decision);
    
    auto cached = cache->get(key);
    assert(cached.has_value());
    assert(cached->granted == true);
    
    // Test invalidation
    cache->invalidateUser(123);
    auto afterInvalidation = cache->get(key);
    assert(!afterInvalidation.has_value());
    
    // Test TTL expiration
    cache->put(key, decision);
    std::this_thread::sleep_for(std::chrono::seconds(301));  // Wait for TTL
    auto expired = cache->get(key);
    assert(!expired.has_value());
}
```

---

## Common Pitfalls

### 1. Forgetting to Invalidate Cache

**Problem**: Permissions change but cached decisions remain.

**Solution**:
```cpp
// WRONG: Change permissions without invalidating cache
repo->addPermissionToRole(roleId, Permission("posts.delete"));
// Users with this role still have old cached decisions

// RIGHT: Always invalidate after permission changes
repo->addPermissionToRole(roleId, Permission("posts.delete"));
cache->invalidatePermission("posts.delete");
// Or invalidate all users with the role
for (int userId : getUsersWithRole(roleId)) {
    cache->invalidateUser(userId);
}
```

### 2. Checking Authorization After Action

**Problem**: Performing action before checking authorization.

**Solution**:
```cpp
// WRONG: Delete first, check later
void deletePost(int postId) {
    deleteFromDatabase(postId);  // BAD: action before check
    
    if (!authzEngine->can(userId, "posts.delete")) {
        // Too late! Already deleted
        throw InsufficientPermissionsException("posts.delete");
    }
}

// RIGHT: Check authorization first
void deletePost(int postId) {
    // Check first
    if (!authzEngine->can(userId, "posts.delete", "posts", postId)) {
        throw InsufficientPermissionsException("posts.delete");
    }
    
    // Then perform action
    deleteFromDatabase(postId);
}
```

### 3. Inconsistent Permission Names

**Problem**: Using different naming conventions for permissions.

**Solution**:
```cpp
// WRONG: Inconsistent naming
Permission("CreatePost");      // PascalCase
Permission("posts.Update");    // Mixed case
Permission("delete_post");     // snake_case
Permission("posts-read");      // kebab-case

// RIGHT: Consistent naming convention
Permission("posts.create");    // lowercase.dot.notation
Permission("posts.update");
Permission("posts.delete");
Permission("posts.read");
```

### 4. Overly Broad Permissions

**Problem**: Granting more access than necessary.

**Solution**:
```cpp
// WRONG: Too broad
Permission("*");               // Everything
Permission("admin.*");         // All admin functions

// RIGHT: Specific permissions
Permission("admin.users.read");
Permission("admin.users.update");
Permission("admin.settings.read");
```

### 5. Not Handling Missing Users

**Problem**: Assuming user always exists in authorization context.

**Solution**:
```cpp
// WRONG: No null check
AuthorizationDecision authorize(const AuthorizationContext& context) {
    int userId = context.user->getId();  // May crash if user is null
    // ...
}

// RIGHT: Validate user exists
AuthorizationDecision authorize(const AuthorizationContext& context) {
    if (!context.user) {
        return AuthorizationDecision::deny("User not authenticated");
    }
    
    int userId = context.user->getId();
    // ...
}
```

### 6. Ignoring Policy Exceptions

**Problem**: Not handling policy evaluation errors.

**Solution**:
```cpp
// WRONG: Let exceptions propagate
bool evaluatePolicy(const std::string& name, const AuthorizationContext& ctx) {
    return _policies[name](ctx);  // May throw
}

// RIGHT: Catch and handle exceptions
bool evaluatePolicy(const std::string& name, const AuthorizationContext& ctx) {
    try {
        return _policies[name](ctx);
    } catch (const std::exception& e) {
        logger->error("Policy evaluation failed: " + std::string(e.what()));
        return false;  // Deny on error (fail secure)
    }
}
```

### 7. Mixing Authentication and Authorization

**Problem**: Confusing authentication (who you are) with authorization (what you can do).

**Solution**:
```cpp
// WRONG: Checking user existence instead of permissions
if (user != nullptr) {
    // Allow access just because user is logged in
    allowAccess();
}

// RIGHT: Check specific permissions
if (user != nullptr && authzEngine->can(user->getId(), "admin.access")) {
    // Allow access because user has permission
    allowAccess();
}
```

### 8. Hardcoding Permissions

**Problem**: Hardcoding permission checks instead of using configuration.

**Solution**:
```cpp
// WRONG: Hardcoded permission checks
if (user->getRole() == "admin" || user->getRole() == "moderator") {
    allowAccess();
}

// RIGHT: Use permission system
if (authzEngine->canAny(user->getId(), {"admin.access", "moderator.access"})) {
    allowAccess();
}
```

### 9. Not Testing Edge Cases

**Problem**: Only testing happy path scenarios.

**Solution**:
```cpp
// Test edge cases
void testAuthorizationEdgeCases() {
    // Test with null user
    AuthorizationContext ctx1;
    ctx1.user = nullptr;
    auto decision1 = engine->authorize(ctx1);
    assert(decision1.granted == false);
    
    // Test with empty permission
    AuthorizationContext ctx2;
    ctx2.user = validUser;
    ctx2.permission = Permission("");
    // Should throw or deny
    
    // Test with non-existent resource
    assert(engine->can(userId, "posts.update", "posts", 999999) == false);
    
    // Test with deleted user
    int deletedUserId = 123;
    deleteUser(deletedUserId);
    assert(engine->can(deletedUserId, "posts.read") == false);
}
```

### 10. Forgetting Audit Logs

**Problem**: Not logging authorization decisions for security monitoring.

**Solution**:
```cpp
// WRONG: No audit logging
AuthorizationDecision authorize(const AuthorizationContext& context) {
    // Make decision
    auto decision = evaluateAuthorization(context);
    return decision;  // No logging
}

// RIGHT: Always log authorization decisions
AuthorizationDecision authorize(const AuthorizationContext& context) {
    // Make decision
    auto decision = evaluateAuthorization(context);
    
    // Log decision
    if (_auditor) {
        _auditor->log(context, decision);
    }
    
    return decision;
}
```

---

## Summary

Following these best practices will help you build a secure, maintainable, and performant authorization system:

1. **RBAC Design**: Use job function-based roles with consistent permission naming
2. **Direct Permissions**: Reserve for exceptions and temporary access
3. **Ownership**: Implement for user-created resources with proper transfer handling
4. **Policies**: Keep them simple, testable, and composable
5. **Caching**: Balance performance with freshness, invalidate proactively
6. **Audit Logging**: Log security-critical events, analyze regularly
7. **Security**: Deny by default, validate inputs, protect error messages
8. **Performance**: Use indexes, batch operations, and connection pooling
9. **Testing**: Test all authorization paths, edge cases, and failure scenarios
10. **Avoid Pitfalls**: Check authorization first, handle errors, maintain consistency

## See Also

- [Authorization Setup Guide](AUTHORIZATION_SETUP.md)
- [Authorization API Documentation](AUTHORIZATION_API.md)
- [Authorization Scenarios](AUTHORIZATION_SCENARIOS.md)
- [Authorization Policies Guide](AUTHORIZATION_POLICIES.md)
- [Authorization Middleware Setup](AUTHORIZATION_MIDDLEWARE_SETUP.md)
