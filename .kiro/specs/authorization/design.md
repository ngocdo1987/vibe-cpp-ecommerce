# Design Document: Authorization System

## Overview

The Authorization System provides comprehensive access control for the Poco Web Framework through Role-Based Access Control (RBAC), direct permissions, ownership-based authorization, and a flexible policy engine. It integrates seamlessly with the authentication system to provide complete identity and access management.

The system is designed to be:
- **Flexible**: Support for RBAC, direct permissions, ownership, and custom policies
- **Performant**: Built-in caching with intelligent invalidation
- **Secure**: Deny-by-default, comprehensive audit logging, and safe error messages
- **Developer-friendly**: Declarative route protection, fluent API, and clear error messages
- **Extensible**: Custom policy engine for business-specific authorization logic

## Architecture

### High-Level Architecture

```mermaid
graph TB
    Request[HTTP Request]
    AuthMW[AuthenticationMiddleware]
    AuthzMW[AuthorizationMiddleware]
    Controller[Controller]
    AuthzEngine[AuthorizationEngine]
    PolicyEngine[PolicyEngine]
    PermRepo[PermissionRepository]
    Cache[AuthorizationCache]
    AuditLog[AuditLogger]
    DB[(Database)]
    
    Request --> AuthMW
    AuthMW --> AuthzMW
    AuthzMW --> AuthzEngine
    AuthzEngine --> Cache
    Cache -.Cache Miss.-> AuthzEngine
    AuthzEngine --> PolicyEngine
    AuthzEngine --> PermRepo
    PermRepo --> DB
    AuthzEngine --> AuditLog
    AuditLog --> DB
    
    AuthzEngine -.Authorized.-> AuthzMW
    AuthzMW --> Controller
    AuthzEngine -.Denied.-> AuthzMW
    AuthzMW -.403 Forbidden.-> Request
```

### Authorization Decision Flow

```mermaid
flowchart TD
    Start[Authorization Check] --> CheckCache{Check Cache}
    CheckCache -->|Hit| ReturnCached[Return Cached Decision]
    CheckCache -->|Miss| CheckDirect{Has Direct Permission?}
    
    CheckDirect -->|Yes| Grant[Grant Access]
    CheckDirect -->|No| CheckRole{Has Role Permission?}
    
    CheckRole -->|Yes| Grant
    CheckRole -->|No| CheckOwnership{Is Owner?}
    
    CheckOwnership -->|Yes| Grant
    CheckOwnership -->|No| CheckPolicy{Custom Policy?}
    
    CheckPolicy -->|Yes, Passes| Grant
    CheckPolicy -->|No/Fails| Deny[Deny Access]
    
    Grant --> CacheDecision[Cache Decision]
    Deny --> CacheDecision
    CacheDecision --> AuditLog[Audit Log]
    AuditLog --> Return[Return Decision]
```

## Components and Interfaces

### 1. Permission Model

**Class**: `Permission`

**Responsibilities**:
- Represent a specific permission
- Parse permission strings (e.g., "posts.create")
- Support wildcard permissions (e.g., "posts.*")

**Key Methods**:
```cpp
class Permission {
public:
    Permission(const std::string& name, const std::string& description = "");
    
    std::string getName() const;
    std::string getDescription() const;
    
    // Check if this permission matches another (supports wildcards)
    bool matches(const Permission& other) const;
    
    // Parse permission string into resource and action
    std::pair<std::string, std::string> parse() const;
    
    // Check if permission is a wildcard
    bool isWildcard() const;
    
    bool operator==(const Permission& other) const;
    
private:
    std::string _name;
    std::string _description;
};
```

### 2. Role Model

**Class**: `Role`

**Responsibilities**:
- Represent a role with associated permissions
- Manage role hierarchy (optional)

**Key Methods**:
```cpp
class Role {
public:
    Role(int id, const std::string& name, const std::string& description = "");
    
    int getId() const;
    std::string getName() const;
    std::string getDescription() const;
    
    void addPermission(const Permission& permission);
    void removePermission(const Permission& permission);
    bool hasPermission(const Permission& permission) const;
    std::vector<Permission> getPermissions() const;
    
private:
    int _id;
    std::string _name;
    std::string _description;
    std::vector<Permission> _permissions;
};
```

### 3. Permission Repository

**Class**: `PermissionRepository`

**Responsibilities**:
- Persist and retrieve permissions, roles, and assignments
- Manage user-role and user-permission associations

**Key Methods**:
```cpp
class PermissionRepository {
public:
    PermissionRepository(std::shared_ptr<DatabaseConnection> db);
    
    // Role management
    std::shared_ptr<Role> createRole(const std::string& name, const std::string& description = "");
    std::shared_ptr<Role> findRoleById(int id);
    std::shared_ptr<Role> findRoleByName(const std::string& name);
    std::vector<std::shared_ptr<Role>> getAllRoles();
    bool deleteRole(int roleId);
    
    // Permission management
    bool addPermissionToRole(int roleId, const Permission& permission);
    bool removePermissionFromRole(int roleId, const Permission& permission);
    std::vector<Permission> getRolePermissions(int roleId);
    
    // User-role assignments
    bool assignRoleToUser(int userId, int roleId);
    bool removeRoleFromUser(int userId, int roleId);
    std::vector<std::shared_ptr<Role>> getUserRoles(int userId);
    
    // Direct user permissions
    bool grantPermissionToUser(int userId, const Permission& permission);
    bool revokePermissionFromUser(int userId, const Permission& permission);
    std::vector<Permission> getUserDirectPermissions(int userId);
    
    // Combined permissions
    std::vector<Permission> getAllUserPermissions(int userId);
    
    // Ownership
    bool setResourceOwner(const std::string& resourceType, int resourceId, int userId);
    std::optional<int> getResourceOwner(const std::string& resourceType, int resourceId);
    
private:
    std::shared_ptr<DatabaseConnection> _db;
};
```

### 4. Authorization Context

**Struct**: `AuthorizationContext`

**Responsibilities**:
- Encapsulate all information needed for authorization decision
- Provide context to policy evaluators

**Definition**:
```cpp
struct AuthorizationContext {
    std::shared_ptr<UserIdentity> user;
    Permission permission;
    
    // Optional resource information
    std::optional<std::string> resourceType;
    std::optional<int> resourceId;
    std::map<std::string, std::string> resourceAttributes;
    
    // Request context
    std::string ipAddress;
    std::string userAgent;
    std::map<std::string, std::string> requestData;
    
    // Timestamp
    Poco::DateTime timestamp;
};
```

### 5. Authorization Decision

**Struct**: `AuthorizationDecision`

**Responsibilities**:
- Represent the result of an authorization check
- Include reason for decision

**Definition**:
```cpp
struct AuthorizationDecision {
    bool granted;
    std::string reason;
    std::vector<std::string> matchedPermissions;
    std::string policyName;  // If decided by policy
    
    static AuthorizationDecision allow(const std::string& reason = "Authorized");
    static AuthorizationDecision deny(const std::string& reason = "Insufficient permissions");
};
```

### 6. Policy Engine

**Class**: `PolicyEngine`

**Responsibilities**:
- Register and evaluate custom authorization policies
- Support policy composition

**Key Methods**:
```cpp
using PolicyEvaluator = std::function<bool(const AuthorizationContext&)>;

class PolicyEngine {
public:
    // Register a policy
    void registerPolicy(const std::string& name, PolicyEvaluator evaluator);
    
    // Evaluate a specific policy
    bool evaluatePolicy(const std::string& name, const AuthorizationContext& context);
    
    // Evaluate multiple policies with AND logic
    bool evaluateAll(const std::vector<std::string>& policyNames, 
                    const AuthorizationContext& context);
    
    // Evaluate multiple policies with OR logic
    bool evaluateAny(const std::vector<std::string>& policyNames, 
                    const AuthorizationContext& context);
    
    // Check if policy exists
    bool hasPolicy(const std::string& name) const;
    
    // Remove a policy
    void removePolicy(const std::string& name);
    
private:
    std::map<std::string, PolicyEvaluator> _policies;
    std::shared_ptr<Logger> _logger;
};
```

### 7. Authorization Cache

**Class**: `AuthorizationCache`

**Responsibilities**:
- Cache authorization decisions for performance
- Invalidate cache entries when permissions change
- Support TTL-based expiration

**Key Methods**:
```cpp
struct CacheKey {
    int userId;
    std::string permission;
    std::string resourceType;
    int resourceId;
    
    std::string toString() const;
    bool operator<(const CacheKey& other) const;
};

struct CacheEntry {
    AuthorizationDecision decision;
    Poco::DateTime expiresAt;
};

class AuthorizationCache {
public:
    AuthorizationCache(int ttlSeconds = 300, size_t maxSize = 10000);
    
    // Cache operations
    void put(const CacheKey& key, const AuthorizationDecision& decision);
    std::optional<AuthorizationDecision> get(const CacheKey& key);
    
    // Invalidation
    void invalidateUser(int userId);
    void invalidatePermission(const std::string& permission);
    void invalidateResource(const std::string& resourceType, int resourceId);
    void invalidateAll();
    
    // Cleanup
    void removeExpired();
    
    // Statistics
    size_t size() const;
    double hitRate() const;
    
private:
    std::map<CacheKey, CacheEntry> _cache;
    int _ttlSeconds;
    size_t _maxSize;
    size_t _hits;
    size_t _misses;
    std::mutex _mutex;
};
```

### 8. Authorization Engine

**Class**: `AuthorizationEngine`

**Responsibilities**:
- Main entry point for authorization checks
- Coordinate permission checking, policy evaluation, and caching
- Make final authorization decisions

**Key Methods**:
```cpp
class AuthorizationEngine {
public:
    AuthorizationEngine(
        std::shared_ptr<PermissionRepository> permRepo,
        std::shared_ptr<PolicyEngine> policyEngine,
        std::shared_ptr<AuthorizationCache> cache,
        std::shared_ptr<AuthorizationAuditor> auditor
    );
    
    // Main authorization check
    AuthorizationDecision authorize(const AuthorizationContext& context);
    
    // Convenience methods
    bool can(int userId, const std::string& permission);
    bool can(int userId, const std::string& permission, 
            const std::string& resourceType, int resourceId);
    bool canAny(int userId, const std::vector<std::string>& permissions);
    bool canAll(int userId, const std::vector<std::string>& permissions);
    
    // Ownership checks
    bool owns(int userId, const std::string& resourceType, int resourceId);
    
    // Policy-based checks
    bool satisfiesPolicy(const std::string& policyName, const AuthorizationContext& context);
    
private:
    bool checkDirectPermissions(int userId, const Permission& permission);
    bool checkRolePermissions(int userId, const Permission& permission);
    bool checkOwnership(const AuthorizationContext& context);
    bool checkPolicies(const AuthorizationContext& context);
    
    std::shared_ptr<PermissionRepository> _permRepo;
    std::shared_ptr<PolicyEngine> _policyEngine;
    std::shared_ptr<AuthorizationCache> _cache;
    std::shared_ptr<AuthorizationAuditor> _auditor;
};
```

### 9. Authorization Auditor

**Class**: `AuthorizationAuditor`

**Responsibilities**:
- Log authorization decisions for audit trail
- Support querying audit logs
- Manage log retention

**Key Methods**:
```cpp
struct AuditEntry {
    int id;
    int userId;
    std::string username;
    std::string permission;
    std::string resourceType;
    int resourceId;
    bool granted;
    std::string reason;
    std::string ipAddress;
    std::string userAgent;
    Poco::DateTime timestamp;
};

class AuthorizationAuditor {
public:
    AuthorizationAuditor(std::shared_ptr<DatabaseConnection> db,
                        bool enabled = true,
                        bool logGranted = false);
    
    // Log authorization decision
    void log(const AuthorizationContext& context, const AuthorizationDecision& decision);
    
    // Query audit logs
    std::vector<AuditEntry> findByUser(int userId, 
                                       const Poco::DateTime& from,
                                       const Poco::DateTime& to);
    std::vector<AuditEntry> findByPermission(const std::string& permission,
                                            const Poco::DateTime& from,
                                            const Poco::DateTime& to);
    std::vector<AuditEntry> findDenials(const Poco::DateTime& from,
                                       const Poco::DateTime& to);
    
    // Configuration
    void setEnabled(bool enabled);
    void setLogGranted(bool logGranted);
    
    // Cleanup
    void deleteOlderThan(const Poco::DateTime& cutoff);
    
private:
    std::shared_ptr<DatabaseConnection> _db;
    bool _enabled;
    bool _logGranted;
};
```

### 10. Authorization Middleware

**Class**: `AuthorizationMiddleware`

**Responsibilities**:
- Intercept requests to check permissions
- Integrate with routing system
- Handle authorization failures

**Key Methods**:
```cpp
struct RoutePermissions {
    std::vector<std::string> requiredPermissions;
    bool requireAll = true;  // AND logic if true, OR logic if false
    bool checkOwnership = false;
    std::string ownershipResourceType;
    std::string ownershipResourceIdParam;  // Route parameter name
    std::vector<std::string> policies;
};

class AuthorizationMiddleware {
public:
    AuthorizationMiddleware(std::shared_ptr<AuthorizationEngine> authzEngine);
    
    // Process request before controller
    bool handleRequest(Request& request, Response& response);
    
    // Configure permissions for current route
    void setPermissions(const RoutePermissions& permissions);
    
    // Get authorization engine for manual checks in controllers
    std::shared_ptr<AuthorizationEngine> getEngine() const;
    
private:
    bool checkPermissions(const UserIdentity& user, const RoutePermissions& perms,
                         const Request& request);
    void handleAuthorizationFailure(Response& response, const std::string& reason);
    
    std::shared_ptr<AuthorizationEngine> _authzEngine;
    RoutePermissions _permissions;
};
```

### 11. Authorization Configuration

**Struct**: `AuthorizationConfig`

**Responsibilities**:
- Load and manage authorization configuration
- Provide default values

**Definition**:
```cpp
struct AuthorizationConfig {
    // Cache settings
    bool cacheEnabled = true;
    int cacheTTL = 300;  // 5 minutes
    size_t cacheMaxSize = 10000;
    
    // Audit settings
    bool auditEnabled = true;
    bool auditLogGranted = false;  // Only log denials by default
    int auditRetentionDays = 90;
    
    // Permission settings
    std::string permissionSeparator = ".";
    std::vector<std::string> defaultPermissions;  // For all authenticated users
    
    // Error messages
    bool verboseErrors = false;  // Show detailed errors in development
    
    static AuthorizationConfig load(const ConfigLoader& config);
    void validate();
};
```

## Data Models

### Database Schema

**roles table**:
```sql
CREATE TABLE roles (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(255) UNIQUE NOT NULL,
    description TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_name (name)
);
```

**permissions table**:
```sql
CREATE TABLE permissions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name VARCHAR(255) UNIQUE NOT NULL,
    description TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_name (name)
);
```

**role_permissions table**:
```sql
CREATE TABLE role_permissions (
    role_id INTEGER NOT NULL,
    permission_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (role_id, permission_id),
    FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE,
    FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
);
```

**user_roles table**:
```sql
CREATE TABLE user_roles (
    user_id INTEGER NOT NULL,
    role_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id, role_id),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE,
    INDEX idx_user_id (user_id)
);
```

**user_permissions table** (direct permissions):
```sql
CREATE TABLE user_permissions (
    user_id INTEGER NOT NULL,
    permission_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id, permission_id),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE,
    INDEX idx_user_id (user_id)
);
```

**resource_ownership table**:
```sql
CREATE TABLE resource_ownership (
    resource_type VARCHAR(255) NOT NULL,
    resource_id INTEGER NOT NULL,
    owner_id INTEGER NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (resource_type, resource_id),
    FOREIGN KEY (owner_id) REFERENCES users(id) ON DELETE CASCADE,
    INDEX idx_owner_id (owner_id)
);
```

**authorization_audit_log table**:
```sql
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
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL,
    INDEX idx_user_id (user_id),
    INDEX idx_permission (permission),
    INDEX idx_granted (granted),
    INDEX idx_created_at (created_at)
);
```

### Configuration File Structure

**config/authorization.yaml**:
```yaml
authorization:
  cache:
    enabled: true
    ttl: 300  # seconds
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

## Correctness Properties

*A property is a characteristic or behavior that should hold true across all valid executions of a system—essentially, a formal statement about what the system should do. Properties serve as the bridge between human-readable specifications and machine-verifiable correctness guarantees.*


### Property 1: Unique role name enforcement
*For any* role creation, the system should enforce unique role names and reject attempts to create roles with duplicate names.
**Validates: Requirements 1.1**

### Property 2: Permission-role association
*For any* permission assigned to a role, the association should be stored and the permission should be retrievable from that role.
**Validates: Requirements 1.2**

### Property 3: Role assignment grants permissions
*For any* user assigned a role, the user should have all permissions associated with that role.
**Validates: Requirements 1.3**

### Property 4: Multiple roles grant union of permissions
*For any* user with multiple roles, the user should have all permissions from all assigned roles (union).
**Validates: Requirements 1.4**

### Property 5: Role deletion preserves users
*For any* role deletion, all user-role assignments should be removed but the users themselves should remain in the system.
**Validates: Requirements 1.5**

### Property 6: Permission removal from role revokes user access
*For any* permission removed from a role, users who have that role (and no other source of the permission) should lose that permission.
**Validates: Requirements 1.6**

### Property 7: Direct permission storage
*For any* permission granted directly to a user, the user-permission association should be stored and retrievable.
**Validates: Requirements 2.1**

### Property 8: Combined permission checking
*For any* user permission check, the system should consider both role-based and direct permissions.
**Validates: Requirements 2.2**

### Property 9: Direct permission revocation isolation
*For any* direct permission revoked from a user, the user's role-based permissions should remain unaffected.
**Validates: Requirements 2.3**

### Property 10: Duplicate permission handling
*For any* user with the same permission from both a role and direct assignment, the system should treat it as a single permission without duplication issues.
**Validates: Requirements 2.4**

### Property 11: Resource ownership recording
*For any* resource creation, the owner user ID should be recorded and associated with the resource.
**Validates: Requirements 3.1**

### Property 12: Ownership verification
*For any* ownership-based permission check, the system should verify the requesting user ID matches the resource owner ID.
**Validates: Requirements 3.2**

### Property 13: Owner implicit permissions
*For any* resource owned by a user, the owner should have implicit permissions (read, update, delete) for that resource.
**Validates: Requirements 3.3**

### Property 14: Non-owner permission denial
*For any* user who is not the owner of a resource, ownership-based permissions should be denied unless other permissions grant access.
**Validates: Requirements 3.4**

### Property 15: Ownership transfer updates permissions
*For any* ownership transfer, the new owner should gain implicit permissions and the previous owner should lose them.
**Validates: Requirements 3.5**

### Property 16: Authorization check accepts required parameters
*For any* authorization check, the system should accept user identity, permission name, and optional resource information.
**Validates: Requirements 4.1**

### Property 17: Multi-source permission evaluation
*For any* permission evaluation, the system should check role-based, direct, and ownership-based permissions.
**Validates: Requirements 4.2**

### Property 18: Denial with reason on failure
*For any* authorization check where all permission sources fail, the system should return a denial decision with a reason.
**Validates: Requirements 4.3**

### Property 19: Approval on any success
*For any* authorization check where at least one permission source succeeds, the system should return an approval decision.
**Validates: Requirements 4.4**

### Property 20: Resource-specific checks
*For any* authorization check with a resource provided, the system should include resource-specific checks (ownership, resource-level permissions).
**Validates: Requirements 4.5**

### Property 21: Policy registration and storage
*For any* policy registered, the system should store it with a unique name and make it available for evaluation.
**Validates: Requirements 5.1, 12.1**

### Property 22: Policy invocation with context
*For any* policy evaluation, the system should invoke the policy function with the complete authorization context.
**Validates: Requirements 5.2, 12.2**

### Property 23: Policy true grants access
*For any* policy that returns true, the system should grant access.
**Validates: Requirements 5.3**

### Property 24: Policy false denies access
*For any* policy that returns false, the system should deny access.
**Validates: Requirements 5.4**

### Property 25: Multiple policies require all true
*For any* authorization check with multiple policies, all policies must return true for access to be granted (AND logic).
**Validates: Requirements 5.5**

### Property 26: Policy exception denies access
*For any* policy that throws an exception, the system should log the error and deny access.
**Validates: Requirements 5.6**

### Property 27: Middleware checks before controller
*For any* route with authorization middleware, permission checks should occur before the controller is invoked.
**Validates: Requirements 6.1**

### Property 28: Unauthorized request rejection
*For any* user lacking required permissions, the system should reject the request with a 403 status before reaching the controller.
**Validates: Requirements 6.2, 9.1**

### Property 29: Authorized request proceeds
*For any* user with required permissions, the system should allow the request to proceed to the controller.
**Validates: Requirements 6.3**

### Property 30: Multiple permissions AND logic
*For any* route requiring multiple permissions with AND logic, the user must have all required permissions.
**Validates: Requirements 6.4**

### Property 31: Multiple permissions OR logic
*For any* route configured with OR logic, the user needs only one of the required permissions.
**Validates: Requirements 6.5**

### Property 32: Route permission storage
*For any* route registered with permission requirements, the requirements should be stored and associated with the route.
**Validates: Requirements 7.1**

### Property 33: Automatic permission checking
*For any* request matching a protected route, the system should automatically check the required permissions.
**Validates: Requirements 7.2**

### Property 34: Ownership route parameter extraction
*For any* route requiring ownership, the system should extract the resource ID from route parameters and verify ownership.
**Validates: Requirements 7.3**

### Property 35: Unprotected route access
*For any* route with no permission requirements, all authenticated users should be able to access it.
**Validates: Requirements 7.4**

### Property 36: Permission update immediate effect
*For any* route permission update, subsequent requests should use the new requirements immediately.
**Validates: Requirements 7.5**

### Property 37: Decision caching
*For any* authorization decision made, the system should cache the decision with an appropriate cache key.
**Validates: Requirements 8.1**

### Property 38: Cached decision reuse
*For any* repeated authorization check, the system should return the cached decision without re-evaluation.
**Validates: Requirements 8.2**

### Property 39: User permission change invalidates cache
*For any* change to a user's roles or permissions, all cached decisions for that user should be invalidated.
**Validates: Requirements 8.3**

### Property 40: Role permission change invalidates user caches
*For any* change to a role's permissions, cached decisions for all users with that role should be invalidated.
**Validates: Requirements 8.4**

### Property 41: Caching disabled forces evaluation
*For any* authorization check when caching is disabled, the system should evaluate the check without using cache.
**Validates: Requirements 8.6**

### Property 42: Authorization failure error message
*For any* authorization failure, the system should include an error message indicating insufficient permissions.
**Validates: Requirements 9.2**

### Property 43: No sensitive information in errors
*For any* authorization failure, the error response should not reveal specific permission names or roles to the client.
**Validates: Requirements 9.4**

### Property 44: Authorization decision logging
*For any* authorization check performed, the system should log the decision with user, permission, resource, and result.
**Validates: Requirements 10.1, 10.2**

### Property 45: Audit log completeness
*For any* authorization log entry, it should include timestamp, IP address, user agent, and decision details.
**Validates: Requirements 10.3**

### Property 46: Audit logging all decisions
*For any* authorization decision when audit logging is enabled, the decision should be logged regardless of result.
**Validates: Requirements 10.4**

### Property 47: Audit logging denials only
*For any* authorization decision when audit logging is disabled, only denials should be logged.
**Validates: Requirements 10.5**

### Property 48: Audit log filtering
*For any* audit log query, the system should support filtering by user, permission, resource, and time range.
**Validates: Requirements 10.6**

### Property 49: Configuration completeness
*For any* authorization system initialization, all required configuration values (cache settings, audit settings, default permissions, naming conventions) should be loaded or defaulted.
**Validates: Requirements 11.2, 11.3, 11.4, 11.5**

### Property 50: Configuration defaults
*For any* missing configuration value, the system should use a secure default value.
**Validates: Requirements 11.6**

### Property 51: Policy context availability
*For any* policy evaluation, the policy should have access to request data, user attributes, and resource properties.
**Validates: Requirements 12.3**

### Property 52: Policy composition support
*For any* multiple custom policies, the system should support composition with AND, OR logic.
**Validates: Requirements 12.4**

### Property 53: Policy update invalidates cache
*For any* policy update, cached decisions that depend on that policy should be invalidated.
**Validates: Requirements 12.5**

## Error Handling

### Authorization Exceptions

```cpp
class AuthorizationException : public FrameworkException {
public:
    AuthorizationException(const std::string& message, int statusCode = 403);
};

class InsufficientPermissionsException : public AuthorizationException {
public:
    InsufficientPermissionsException(const std::string& permission = "") 
        : AuthorizationException("Insufficient permissions", 403) {
        _permission = permission;
    }
    std::string getPermission() const { return _permission; }
private:
    std::string _permission;
};

class ResourceNotFoundException : public AuthorizationException {
public:
    ResourceNotFoundException(const std::string& resourceType, int resourceId) 
        : AuthorizationException("Resource not found", 404) {
        _resourceType = resourceType;
        _resourceId = resourceId;
    }
private:
    std::string _resourceType;
    int _resourceId;
};

class PolicyEvaluationException : public AuthorizationException {
public:
    PolicyEvaluationException(const std::string& policyName, const std::string& error) 
        : AuthorizationException("Policy evaluation failed: " + error, 500) {
        _policyName = policyName;
    }
private:
    std::string _policyName;
};
```

### Error Response Format

For authorization failures:
```json
{
    "success": false,
    "error": {
        "code": "insufficient_permissions",
        "message": "You do not have permission to perform this action"
    }
}
```

In development mode with verbose errors:
```json
{
    "success": false,
    "error": {
        "code": "insufficient_permissions",
        "message": "You do not have permission to perform this action",
        "details": {
            "required_permission": "posts.delete",
            "user_permissions": ["posts.read", "posts.create"],
            "user_roles": ["editor"]
        }
    }
}
```

## Testing Strategy

The authorization system will employ a dual testing approach combining unit tests and property-based tests.

### Unit Testing

Unit tests will be written using **Google Test (gtest)**. Unit tests will focus on:

- Specific permission scenarios (user with role, direct permission, ownership)
- Edge cases (empty permissions, wildcard permissions, non-existent resources)
- Policy evaluation with specific contexts
- Cache invalidation scenarios
- Audit log queries with specific filters

Example unit test:
```cpp
TEST(AuthorizationEngineTest, UserWithRoleHasPermission) {
    auto engine = createAuthorizationEngine();
    
    // Create role with permission
    auto role = permRepo->createRole("editor", "Content editor");
    permRepo->addPermissionToRole(role->getId(), Permission("posts.create"));
    
    // Assign role to user
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Check permission
    bool canCreate = engine->can(userId, "posts.create");
    
    EXPECT_TRUE(canCreate);
}

TEST(AuthorizationEngineTest, NonOwnerDeniedOwnershipPermission) {
    auto engine = createAuthorizationEngine();
    
    // Set resource owner
    permRepo->setResourceOwner("posts", 123, ownerId);
    
    // Check permission for different user
    bool canUpdate = engine->can(otherUserId, "posts.update", "posts", 123);
    
    EXPECT_FALSE(canUpdate);
}
```

### Property-Based Testing

Property-based tests will be written using **RapidCheck**. Each property-based test will:

- Run a minimum of **100 iterations**
- Be tagged with the property number and text
- Test universal properties across random inputs

Example property-based test:
```cpp
// Feature: authorization, Property 4: Multiple roles grant union of permissions
TEST(AuthorizationPropertyTest, MultipleRolesGrantUnion) {
    rc::check("user with multiple roles has union of all permissions", [](
        int userId,
        std::vector<std::string> role1Perms,
        std::vector<std::string> role2Perms
    ) {
        RC_PRE(userId > 0);
        RC_PRE(!role1Perms.empty() && !role2Perms.empty());
        
        auto engine = createAuthorizationEngine();
        auto permRepo = engine->getPermissionRepository();
        
        // Create two roles with different permissions
        auto role1 = permRepo->createRole("role1");
        auto role2 = permRepo->createRole("role2");
        
        for (const auto& perm : role1Perms) {
            permRepo->addPermissionToRole(role1->getId(), Permission(perm));
        }
        for (const auto& perm : role2Perms) {
            permRepo->addPermissionToRole(role2->getId(), Permission(perm));
        }
        
        // Assign both roles to user
        permRepo->assignRoleToUser(userId, role1->getId());
        permRepo->assignRoleToUser(userId, role2->getId());
        
        // User should have all permissions from both roles
        for (const auto& perm : role1Perms) {
            RC_ASSERT(engine->can(userId, perm));
        }
        for (const auto& perm : role2Perms) {
            RC_ASSERT(engine->can(userId, perm));
        }
    });
}

// Feature: authorization, Property 38: Cached decision reuse
TEST(AuthorizationCachePropertyTest, CachedDecisionReuse) {
    rc::check("repeated authorization checks return cached decision", [](
        int userId,
        std::string permission
    ) {
        RC_PRE(userId > 0);
        RC_PRE(!permission.empty());
        
        auto engine = createAuthorizationEngine();
        
        // First check
        auto decision1 = engine->authorize(createContext(userId, permission));
        
        // Second check should be cached
        auto decision2 = engine->authorize(createContext(userId, permission));
        
        RC_ASSERT(decision1.granted == decision2.granted);
        RC_ASSERT(decision1.reason == decision2.reason);
    });
}
```

### Integration Testing

Integration tests will verify:
- Complete authorization flow from request to decision
- Middleware integration with routing system
- Cache invalidation across permission changes
- Audit logging to database
- Policy evaluation with real contexts
- Ownership-based authorization with database resources

### Performance Testing

Performance tests will measure:
- Authorization check latency with and without caching
- Cache hit rate under various workloads
- Impact of policy evaluation on performance
- Audit logging overhead
- Concurrent authorization checks

## Implementation Notes

### Security Best Practices

1. **Deny by Default**: Always deny access unless explicitly granted
2. **Principle of Least Privilege**: Grant minimum necessary permissions
3. **Audit Everything**: Log all authorization decisions for security monitoring
4. **Cache Carefully**: Invalidate cache immediately on permission changes
5. **Safe Error Messages**: Never reveal permission details to unauthorized users
6. **Policy Safety**: Catch and log policy exceptions, deny access on error
7. **Ownership Verification**: Always verify ownership claims against database

### Performance Considerations

1. **Caching**: Cache authorization decisions with appropriate TTL
2. **Database Indexes**: Index user_id, role_id, permission columns
3. **Lazy Loading**: Load permissions only when needed
4. **Batch Operations**: Support bulk permission checks
5. **Cache Warming**: Pre-populate cache for common permissions
6. **Audit Async**: Consider async audit logging for high-throughput scenarios

### Integration with Framework

The authorization system integrates with the Poco Web Framework through:

1. **Service Container**: Register authorization services as singletons
2. **Middleware**: Use AuthorizationMiddleware after AuthenticationMiddleware
3. **Controllers**: Access AuthorizationEngine for manual checks
4. **Routing**: Attach permission requirements to route definitions
5. **Configuration**: Load authorization config from main application config
6. **Events**: Trigger authorization events for custom logic

### Example Usage

```cpp
// Bootstrap authorization in main application
void Application::bootstrap() {
    auto& container = getServiceContainer();
    
    // Register authorization services
    container.registerService<PermissionRepository>("permissionRepository", [&]() {
        return std::make_shared<PermissionRepository>(
            container.resolve<DatabaseConnection>("database")
        );
    });
    
    container.registerService<PolicyEngine>("policyEngine", []() {
        auto engine = std::make_shared<PolicyEngine>();
        
        // Register custom policies
        engine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
            auto now = Poco::DateTime();
            int hour = now.hour();
            return hour >= 9 && hour < 17;  // 9 AM to 5 PM
        });
        
        engine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
            // Check if user is in same department as resource
            auto userDept = ctx.user->getAttribute("department");
            auto resourceDept = ctx.resourceAttributes["department"];
            return userDept == resourceDept;
        });
        
        return engine;
    });
    
    container.registerService<AuthorizationCache>("authorizationCache", []() {
        return std::make_shared<AuthorizationCache>(300, 10000);  // 5 min TTL, 10k max
    });
    
    container.registerService<AuthorizationAuditor>("authorizationAuditor", [&]() {
        return std::make_shared<AuthorizationAuditor>(
            container.resolve<DatabaseConnection>("database"),
            true,   // enabled
            false   // don't log granted (only denials)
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
    
    // Register routes with authorization
    auto authzMW = std::make_shared<AuthorizationMiddleware>(
        container.resolve<AuthorizationEngine>("authorizationEngine")
    );
    
    // Protect admin routes
    RoutePermissions adminPerms;
    adminPerms.requiredPermissions = {"admin.access"};
    router->addRoute("GET", "/admin/users", "AdminController", "listUsers")
          ->setMiddleware(authzMW)
          ->setPermissions(adminPerms);
    
    // Protect post editing with ownership
    RoutePermissions postEditPerms;
    postEditPerms.requiredPermissions = {"posts.update"};
    postEditPerms.checkOwnership = true;
    postEditPerms.ownershipResourceType = "posts";
    postEditPerms.ownershipResourceIdParam = "id";
    router->addRoute("PUT", "/posts/:id", "PostController", "update")
          ->setMiddleware(authzMW)
          ->setPermissions(postEditPerms);
    
    // Protect with OR logic (any permission works)
    RoutePermissions moderatorPerms;
    moderatorPerms.requiredPermissions = {"moderator.access", "admin.access"};
    moderatorPerms.requireAll = false;  // OR logic
    router->addRoute("GET", "/moderate", "ModerateController", "index")
          ->setMiddleware(authzMW)
          ->setPermissions(moderatorPerms);
}

// Manual authorization check in controller
class PostController : public BaseController {
public:
    void update() {
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto user = AuthenticationMiddleware::getUser(*_request);
        int postId = std::stoi(_request->getRouteParam("id"));
        
        // Manual check with custom logic
        if (!authzEngine->can(user->getId(), "posts.update", "posts", postId)) {
            throw InsufficientPermissionsException("posts.update");
        }
        
        // Proceed with update
        // ...
    }
};
```

## Future Enhancements

Potential future additions:

1. **Attribute-Based Access Control (ABAC)**: Fine-grained access based on attributes
2. **Hierarchical Roles**: Role inheritance and hierarchy
3. **Time-Based Permissions**: Permissions that expire or activate at specific times
4. **Geo-Based Permissions**: Location-based access control
5. **Permission Templates**: Reusable permission sets
6. **Dynamic Permissions**: Permissions computed at runtime
7. **Permission Delegation**: Users delegating permissions to others
8. **Permission Requests**: Workflow for requesting elevated permissions
9. **Permission Analytics**: Dashboard for permission usage and patterns
10. **External Policy Engines**: Integration with external authorization services (OPA, Casbin)
