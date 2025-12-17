#ifndef ROUTEPERMISSIONS_H
#define ROUTEPERMISSIONS_H

#include <string>
#include <vector>

/**
 * RoutePermissions structure
 * 
 * Defines the authorization requirements for a specific route.
 * Used by AuthorizationMiddleware to determine what permissions
 * are needed to access a route.
 * 
 * Features:
 * - Multiple permission requirements with AND/OR logic
 * - Ownership-based authorization with route parameter extraction
 * - Custom policy evaluation
 * 
 * Requirements: 6.4, 6.5, 7.1
 */
struct RoutePermissions {
    /**
     * List of permission names required to access this route.
     * Examples: {"posts.create"}, {"admin.access", "moderator.access"}
     * 
     * Requirements: 6.4, 6.5, 7.1
     */
    std::vector<std::string> requiredPermissions;
    
    /**
     * Determines the logic for multiple permissions.
     * 
     * - true (default): User must have ALL required permissions (AND logic)
     * - false: User needs ANY ONE of the required permissions (OR logic)
     * 
     * Requirements: 6.4, 6.5
     */
    bool requireAll = true;
    
    /**
     * Whether to check resource ownership for this route.
     * 
     * When true, the middleware will extract the resource ID from route
     * parameters and verify that the authenticated user owns the resource.
     * 
     * Requirements: 7.1, 7.3
     */
    bool checkOwnership = false;
    
    /**
     * The type of resource to check ownership for.
     * 
     * Examples: "posts", "comments", "documents"
     * Only used when checkOwnership is true.
     * 
     * Requirements: 7.1, 7.3
     */
    std::string ownershipResourceType;
    
    /**
     * The name of the route parameter containing the resource ID.
     * 
     * For a route like "/posts/:id", this would be "id".
     * The middleware will extract this parameter value and use it
     * to verify ownership.
     * 
     * Only used when checkOwnership is true.
     * 
     * Requirements: 7.1, 7.3
     */
    std::string ownershipResourceIdParam;
    
    /**
     * List of custom policy names to evaluate for this route.
     * 
     * Policies are evaluated in addition to permission checks.
     * All policies must pass for authorization to succeed.
     * 
     * Examples: {"business_hours", "ip_whitelist", "own_department"}
     * 
     * Requirements: 7.1
     */
    std::vector<std::string> policies;
};

#endif // ROUTEPERMISSIONS_H
