#ifndef AUTHORIZATIONENGINE_H
#define AUTHORIZATIONENGINE_H

#include "AuthorizationContext.h"
#include "AuthorizationDecision.h"
#include "PermissionRepository.h"
#include "PolicyEngine.h"
#include "AuthorizationCache.h"
#include "AuthorizationAuditor.h"
#include <memory>
#include <string>
#include <vector>

/**
 * AuthorizationEngine class
 * 
 * Main entry point for authorization checks in the Poco Web Framework.
 * Coordinates permission checking, policy evaluation, caching, and audit logging
 * to make final authorization decisions.
 * 
 * The engine evaluates authorization through multiple sources:
 * 1. Direct permissions assigned to the user
 * 2. Role-based permissions from assigned roles
 * 3. Ownership-based permissions (if user owns the resource)
 * 4. Custom policy evaluation
 * 
 * Features:
 * - Multi-source permission evaluation
 * - Caching for performance
 * - Comprehensive audit logging
 * - Flexible policy-based authorization
 * - Convenience methods for common checks
 * 
 * Requirements: 3.2, 3.3, 3.4, 3.5, 4.1, 4.2, 4.3, 4.4, 4.5
 */
class AuthorizationEngine {
public:
    /**
     * Construct an authorization engine with required dependencies.
     * 
     * @param permRepo Permission repository for database access
     * @param policyEngine Policy engine for custom policy evaluation
     * @param cache Authorization cache for performance optimization
     * @param auditor Authorization auditor for logging decisions
     */
    AuthorizationEngine(
        std::shared_ptr<PermissionRepository> permRepo,
        std::shared_ptr<PolicyEngine> policyEngine,
        std::shared_ptr<AuthorizationCache> cache,
        std::shared_ptr<AuthorizationAuditor> auditor
    );
    
    /**
     * Main authorization check method.
     * 
     * Evaluates whether the user in the context has permission to perform
     * the requested action. Checks cache first, then evaluates through
     * multiple sources (direct permissions, roles, ownership, policies).
     * Logs the decision to the audit trail.
     * 
     * @param context Authorization context containing user, permission, and resource info
     * @return AuthorizationDecision indicating whether access is granted or denied
     * 
     * Requirements: 4.1, 4.2, 4.3, 4.4, 4.5
     */
    AuthorizationDecision authorize(const AuthorizationContext& context);
    
    /**
     * Simple permission check for a user.
     * 
     * @param userId User's unique identifier
     * @param permission Permission name to check (e.g., "posts.create")
     * @return true if user has the permission, false otherwise
     */
    bool can(int userId, const std::string& permission);
    
    /**
     * Permission check with resource context.
     * 
     * Includes ownership-based and resource-specific authorization.
     * 
     * @param userId User's unique identifier
     * @param permission Permission name to check
     * @param resourceType Type of resource (e.g., "posts")
     * @param resourceId Resource's unique identifier
     * @return true if user has permission for the resource, false otherwise
     */
    bool can(int userId, const std::string& permission, 
            const std::string& resourceType, int resourceId);
    
    /**
     * Check if user has ANY of the specified permissions (OR logic).
     * 
     * @param userId User's unique identifier
     * @param permissions Vector of permission names
     * @return true if user has at least one of the permissions, false otherwise
     */
    bool canAny(int userId, const std::vector<std::string>& permissions);
    
    /**
     * Check if user has ALL of the specified permissions (AND logic).
     * 
     * @param userId User's unique identifier
     * @param permissions Vector of permission names
     * @return true if user has all of the permissions, false otherwise
     */
    bool canAll(int userId, const std::vector<std::string>& permissions);
    
    /**
     * Check if user owns a specific resource.
     * 
     * @param userId User's unique identifier
     * @param resourceType Type of resource
     * @param resourceId Resource's unique identifier
     * @return true if user owns the resource, false otherwise
     * 
     * Requirements: 3.2
     */
    bool owns(int userId, const std::string& resourceType, int resourceId);
    
    /**
     * Check if user satisfies a specific policy.
     * 
     * @param policyName Name of the policy to evaluate
     * @param context Authorization context for policy evaluation
     * @return true if policy allows access, false otherwise
     */
    bool satisfiesPolicy(const std::string& policyName, const AuthorizationContext& context);
    
private:
    /**
     * Check if user has the permission through direct assignment.
     * 
     * @param userId User's unique identifier
     * @param permission Permission to check
     * @return true if user has direct permission, false otherwise
     */
    bool checkDirectPermissions(int userId, const Permission& permission);
    
    /**
     * Check if user has the permission through assigned roles.
     * 
     * @param userId User's unique identifier
     * @param permission Permission to check
     * @return true if user has permission through roles, false otherwise
     */
    bool checkRolePermissions(int userId, const Permission& permission);
    
    /**
     * Check if user has permission through resource ownership.
     * 
     * @param context Authorization context containing user and resource info
     * @return true if user owns the resource and has implicit permissions, false otherwise
     * 
     * Requirements: 3.3, 3.4
     */
    bool checkOwnership(const AuthorizationContext& context);
    
    /**
     * Check if user satisfies custom policies.
     * 
     * @param context Authorization context for policy evaluation
     * @return true if policies allow access, false otherwise
     */
    bool checkPolicies(const AuthorizationContext& context);
    
    std::shared_ptr<PermissionRepository> _permRepo;
    std::shared_ptr<PolicyEngine> _policyEngine;
    std::shared_ptr<AuthorizationCache> _cache;
    std::shared_ptr<AuthorizationAuditor> _auditor;
};

#endif // AUTHORIZATIONENGINE_H
