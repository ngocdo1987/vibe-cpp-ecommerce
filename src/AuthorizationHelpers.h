#ifndef AUTHORIZATIONHELPERS_H
#define AUTHORIZATIONHELPERS_H

#include "AuthorizationEngine.h"
#include "RoutePermissions.h"
#include "UserIdentity.h"
#include <memory>
#include <string>
#include <vector>
#include <functional>

/**
 * AuthorizationHelpers namespace
 * 
 * Provides helper utilities for common authorization patterns, including:
 * - Fluent API for permission checks
 * - Route permission builder
 * - Common authorization patterns
 * 
 * These helpers simplify authorization code and make it more readable.
 */
namespace AuthorizationHelpers {

/**
 * PermissionChecker class
 * 
 * Fluent API for building and executing permission checks.
 * Provides a chainable interface for complex authorization logic.
 * 
 * Example usage:
 * 
 *   auto checker = PermissionChecker::for(user, authzEngine);
 *   
 *   // Simple check
 *   bool canCreate = checker.can("posts.create");
 *   
 *   // Check with resource
 *   bool canUpdate = checker.can("posts.update").on("posts", 123);
 *   
 *   // Check ownership
 *   bool ownsPost = checker.owns("posts", 123);
 *   
 *   // Check any of multiple permissions
 *   bool isModerator = checker.canAny({"admin.access", "moderator.access"});
 *   
 *   // Check all of multiple permissions
 *   bool canPublish = checker.canAll({"posts.create", "posts.publish"});
 */
class PermissionChecker {
public:
    /**
     * Create a permission checker for a user
     * 
     * @param user User identity to check permissions for
     * @param engine Authorization engine to use for checks
     * @return PermissionChecker instance
     */
    static PermissionChecker forUser(std::shared_ptr<UserIdentity> user,
                                     std::shared_ptr<AuthorizationEngine> engine);
    
    /**
     * Create a permission checker for a user ID
     * 
     * @param userId User's unique identifier
     * @param engine Authorization engine to use for checks
     * @return PermissionChecker instance
     */
    static PermissionChecker forUserId(int userId,
                                       std::shared_ptr<AuthorizationEngine> engine);
    
    /**
     * Check if user has a specific permission
     * 
     * @param permission Permission name to check
     * @return true if user has the permission, false otherwise
     */
    bool can(const std::string& permission);
    
    /**
     * Check if user has a permission for a specific resource
     * 
     * @param permission Permission name to check
     * @param resourceType Type of resource
     * @param resourceId Resource's unique identifier
     * @return true if user has permission for the resource, false otherwise
     */
    bool can(const std::string& permission, 
            const std::string& resourceType, 
            int resourceId);
    
    /**
     * Check if user has ANY of the specified permissions (OR logic)
     * 
     * @param permissions Vector of permission names
     * @return true if user has at least one permission, false otherwise
     */
    bool canAny(const std::vector<std::string>& permissions);
    
    /**
     * Check if user has ALL of the specified permissions (AND logic)
     * 
     * @param permissions Vector of permission names
     * @return true if user has all permissions, false otherwise
     */
    bool canAll(const std::vector<std::string>& permissions);
    
    /**
     * Check if user owns a specific resource
     * 
     * @param resourceType Type of resource
     * @param resourceId Resource's unique identifier
     * @return true if user owns the resource, false otherwise
     */
    bool owns(const std::string& resourceType, int resourceId);
    
    /**
     * Check if user satisfies a specific policy
     * 
     * @param policyName Name of the policy to evaluate
     * @param context Authorization context for policy evaluation
     * @return true if policy allows access, false otherwise
     */
    bool satisfiesPolicy(const std::string& policyName, 
                        const AuthorizationContext& context);
    
    /**
     * Get the user ID being checked
     * 
     * @return User's unique identifier
     */
    int getUserId() const { return _userId; }
    
private:
    /**
     * Private constructor - use static factory methods
     */
    PermissionChecker(int userId, std::shared_ptr<AuthorizationEngine> engine);
    
    int _userId;
    std::shared_ptr<AuthorizationEngine> _engine;
};

/**
 * RoutePermissionBuilder class
 * 
 * Fluent API for building RoutePermissions configurations.
 * Provides a chainable interface for configuring route authorization.
 * 
 * Example usage:
 * 
 *   auto perms = RoutePermissionBuilder()
 *       .require("posts.update")
 *       .checkOwnership("posts", "id")
 *       .build();
 *   
 *   auto perms = RoutePermissionBuilder()
 *       .requireAny({"admin.access", "moderator.access"})
 *       .withPolicy("business_hours")
 *       .build();
 */
class RoutePermissionBuilder {
public:
    /**
     * Constructor
     */
    RoutePermissionBuilder();
    
    /**
     * Require a single permission
     * 
     * @param permission Permission name required for the route
     * @return Reference to this builder for chaining
     */
    RoutePermissionBuilder& require(const std::string& permission);
    
    /**
     * Require multiple permissions (AND logic by default)
     * 
     * @param permissions Vector of permission names
     * @return Reference to this builder for chaining
     */
    RoutePermissionBuilder& requireAll(const std::vector<std::string>& permissions);
    
    /**
     * Require any of multiple permissions (OR logic)
     * 
     * @param permissions Vector of permission names
     * @return Reference to this builder for chaining
     */
    RoutePermissionBuilder& requireAny(const std::vector<std::string>& permissions);
    
    /**
     * Enable ownership checking for the route
     * 
     * @param resourceType Type of resource to check ownership for
     * @param resourceIdParam Name of the route parameter containing resource ID
     * @return Reference to this builder for chaining
     */
    RoutePermissionBuilder& checkOwnership(const std::string& resourceType,
                                          const std::string& resourceIdParam);
    
    /**
     * Add a custom policy to evaluate
     * 
     * @param policyName Name of the policy to evaluate
     * @return Reference to this builder for chaining
     */
    RoutePermissionBuilder& withPolicy(const std::string& policyName);
    
    /**
     * Add multiple custom policies to evaluate
     * 
     * @param policyNames Vector of policy names
     * @return Reference to this builder for chaining
     */
    RoutePermissionBuilder& withPolicies(const std::vector<std::string>& policyNames);
    
    /**
     * Build the RoutePermissions configuration
     * 
     * @return Configured RoutePermissions structure
     */
    RoutePermissions build() const;
    
private:
    RoutePermissions _permissions;
};

/**
 * Common authorization patterns as helper functions
 */

/**
 * Check if user is an administrator
 * 
 * @param userId User's unique identifier
 * @param engine Authorization engine
 * @return true if user has admin.access permission, false otherwise
 */
inline bool isAdmin(int userId, std::shared_ptr<AuthorizationEngine> engine) {
    return engine->can(userId, "admin.access");
}

/**
 * Check if user is a moderator or administrator
 * 
 * @param userId User's unique identifier
 * @param engine Authorization engine
 * @return true if user has moderator.access or admin.access, false otherwise
 */
inline bool isModerator(int userId, std::shared_ptr<AuthorizationEngine> engine) {
    return engine->canAny(userId, {"moderator.access", "admin.access"});
}

/**
 * Check if user can manage a specific resource type
 * 
 * @param userId User's unique identifier
 * @param resourceType Type of resource (e.g., "posts", "users")
 * @param engine Authorization engine
 * @return true if user has create, update, and delete permissions, false otherwise
 */
inline bool canManage(int userId, const std::string& resourceType,
                     std::shared_ptr<AuthorizationEngine> engine) {
    std::vector<std::string> permissions = {
        resourceType + ".create",
        resourceType + ".update",
        resourceType + ".delete"
    };
    return engine->canAll(userId, permissions);
}

/**
 * Check if user can view a specific resource type
 * 
 * @param userId User's unique identifier
 * @param resourceType Type of resource
 * @param engine Authorization engine
 * @return true if user has read permission, false otherwise
 */
inline bool canView(int userId, const std::string& resourceType,
                   std::shared_ptr<AuthorizationEngine> engine) {
    return engine->can(userId, resourceType + ".read");
}

/**
 * Check if user can edit a specific resource (permission + ownership)
 * 
 * @param userId User's unique identifier
 * @param resourceType Type of resource
 * @param resourceId Resource's unique identifier
 * @param engine Authorization engine
 * @return true if user has update permission and owns the resource, false otherwise
 */
inline bool canEdit(int userId, const std::string& resourceType, int resourceId,
                   std::shared_ptr<AuthorizationEngine> engine) {
    return engine->can(userId, resourceType + ".update", resourceType, resourceId);
}

/**
 * Check if user can delete a specific resource (permission + ownership)
 * 
 * @param userId User's unique identifier
 * @param resourceType Type of resource
 * @param resourceId Resource's unique identifier
 * @param engine Authorization engine
 * @return true if user has delete permission and owns the resource, false otherwise
 */
inline bool canDelete(int userId, const std::string& resourceType, int resourceId,
                     std::shared_ptr<AuthorizationEngine> engine) {
    return engine->can(userId, resourceType + ".delete", resourceType, resourceId);
}

/**
 * Require admin access or throw exception
 * 
 * @param userId User's unique identifier
 * @param engine Authorization engine
 * @throws InsufficientPermissionsException if user is not an admin
 */
void requireAdmin(int userId, std::shared_ptr<AuthorizationEngine> engine);

/**
 * Require specific permission or throw exception
 * 
 * @param userId User's unique identifier
 * @param permission Permission name required
 * @param engine Authorization engine
 * @throws InsufficientPermissionsException if user lacks the permission
 */
void requirePermission(int userId, const std::string& permission,
                      std::shared_ptr<AuthorizationEngine> engine);

/**
 * Require resource ownership or throw exception
 * 
 * @param userId User's unique identifier
 * @param resourceType Type of resource
 * @param resourceId Resource's unique identifier
 * @param engine Authorization engine
 * @throws InsufficientPermissionsException if user doesn't own the resource
 */
void requireOwnership(int userId, const std::string& resourceType, int resourceId,
                     std::shared_ptr<AuthorizationEngine> engine);

} // namespace AuthorizationHelpers

#endif // AUTHORIZATIONHELPERS_H
