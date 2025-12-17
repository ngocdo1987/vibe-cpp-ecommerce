#include "AuthorizationEngine.h"
#include <algorithm>

AuthorizationEngine::AuthorizationEngine(
    std::shared_ptr<PermissionRepository> permRepo,
    std::shared_ptr<PolicyEngine> policyEngine,
    std::shared_ptr<AuthorizationCache> cache,
    std::shared_ptr<AuthorizationAuditor> auditor
) : _permRepo(permRepo),
    _policyEngine(policyEngine),
    _cache(cache),
    _auditor(auditor) {
}

AuthorizationDecision AuthorizationEngine::authorize(const AuthorizationContext& context) {
    // Validate that we have a user
    if (!context.user) {
        auto decision = AuthorizationDecision::deny("No user in context");
        _auditor->log(context, decision);
        return decision;
    }
    
    int userId = context.user->getId();
    
    // Build cache key
    CacheKey cacheKey;
    cacheKey.userId = userId;
    cacheKey.permission = context.permission.getName();
    cacheKey.resourceType = context.resourceType.value_or("");
    cacheKey.resourceId = context.resourceId.value_or(0);
    
    // Check cache first
    auto cachedDecision = _cache->get(cacheKey);
    if (cachedDecision.has_value()) {
        // Still log cached decisions for audit trail
        _auditor->log(context, cachedDecision.value());
        return cachedDecision.value();
    }
    
    // Check direct permissions
    if (checkDirectPermissions(userId, context.permission)) {
        auto decision = AuthorizationDecision::allow("User has direct permission");
        decision.matchedPermissions.push_back(context.permission.getName());
        
        // Cache and log the decision
        _cache->put(cacheKey, decision);
        _auditor->log(context, decision);
        return decision;
    }
    
    // Check role-based permissions
    if (checkRolePermissions(userId, context.permission)) {
        auto decision = AuthorizationDecision::allow("User has permission through role");
        decision.matchedPermissions.push_back(context.permission.getName());
        
        // Cache and log the decision
        _cache->put(cacheKey, decision);
        _auditor->log(context, decision);
        return decision;
    }
    
    // Check ownership-based permissions
    if (checkOwnership(context)) {
        auto decision = AuthorizationDecision::allow("User is resource owner");
        decision.matchedPermissions.push_back(context.permission.getName());
        
        // Cache and log the decision
        _cache->put(cacheKey, decision);
        _auditor->log(context, decision);
        return decision;
    }
    
    // Check custom policies
    if (checkPolicies(context)) {
        auto decision = AuthorizationDecision::allow("Policy allows access");
        
        // Cache and log the decision
        _cache->put(cacheKey, decision);
        _auditor->log(context, decision);
        return decision;
    }
    
    // All checks failed - deny access
    auto decision = AuthorizationDecision::deny("Insufficient permissions");
    
    // Cache and log the decision
    _cache->put(cacheKey, decision);
    _auditor->log(context, decision);
    return decision;
}

bool AuthorizationEngine::can(int userId, const std::string& permission) {
    // Create a minimal context for the check
    AuthorizationContext context;
    context.user = std::make_shared<UserIdentity>(userId, "", "");
    context.permission = Permission(permission);
    context.timestamp = Poco::DateTime();
    
    auto decision = authorize(context);
    return decision.granted;
}

bool AuthorizationEngine::can(int userId, const std::string& permission, 
                              const std::string& resourceType, int resourceId) {
    // Create a context with resource information
    AuthorizationContext context;
    context.user = std::make_shared<UserIdentity>(userId, "", "");
    context.permission = Permission(permission);
    context.resourceType = resourceType;
    context.resourceId = resourceId;
    context.timestamp = Poco::DateTime();
    
    auto decision = authorize(context);
    return decision.granted;
}

bool AuthorizationEngine::canAny(int userId, const std::vector<std::string>& permissions) {
    // Check if user has at least one of the permissions
    for (const auto& permission : permissions) {
        if (can(userId, permission)) {
            return true;
        }
    }
    return false;
}

bool AuthorizationEngine::canAll(int userId, const std::vector<std::string>& permissions) {
    // Check if user has all of the permissions
    for (const auto& permission : permissions) {
        if (!can(userId, permission)) {
            return false;
        }
    }
    return true;
}

bool AuthorizationEngine::owns(int userId, const std::string& resourceType, int resourceId) {
    auto ownerId = _permRepo->getResourceOwner(resourceType, resourceId);
    return ownerId.has_value() && ownerId.value() == userId;
}

bool AuthorizationEngine::satisfiesPolicy(const std::string& policyName, 
                                         const AuthorizationContext& context) {
    if (!_policyEngine->hasPolicy(policyName)) {
        return false;
    }
    
    try {
        return _policyEngine->evaluatePolicy(policyName, context);
    } catch (...) {
        // Policy evaluation failed - deny access
        return false;
    }
}

bool AuthorizationEngine::checkDirectPermissions(int userId, const Permission& permission) {
    auto directPermissions = _permRepo->getUserDirectPermissions(userId);
    
    // Check if any direct permission matches
    for (const auto& userPerm : directPermissions) {
        if (userPerm.matches(permission)) {
            return true;
        }
    }
    
    return false;
}

bool AuthorizationEngine::checkRolePermissions(int userId, const Permission& permission) {
    auto roles = _permRepo->getUserRoles(userId);
    
    // Check permissions from all roles
    for (const auto& role : roles) {
        auto rolePermissions = role->getPermissions();
        for (const auto& rolePerm : rolePermissions) {
            if (rolePerm.matches(permission)) {
                return true;
            }
        }
    }
    
    return false;
}

bool AuthorizationEngine::checkOwnership(const AuthorizationContext& context) {
    // Ownership check only applies if we have resource information
    if (!context.resourceType.has_value() || !context.resourceId.has_value()) {
        return false;
    }
    
    // Check if user owns the resource
    auto ownerId = _permRepo->getResourceOwner(
        context.resourceType.value(), 
        context.resourceId.value()
    );
    
    if (!ownerId.has_value()) {
        return false;
    }
    
    if (ownerId.value() != context.user->getId()) {
        return false;
    }
    
    // User owns the resource - check if permission is an implicit owner permission
    // Owners have implicit read, update, and delete permissions
    auto parsed = context.permission.parse();
    std::string action = parsed.second;
    
    // Convert action to lowercase for comparison
    std::transform(action.begin(), action.end(), action.begin(), ::tolower);
    
    if (action == "read" || action == "update" || action == "delete" || 
        action == "view" || action == "edit" || action == "modify") {
        return true;
    }
    
    return false;
}

bool AuthorizationEngine::checkPolicies(const AuthorizationContext& context) {
    // For now, we don't have a way to know which policies should apply
    // This would typically be configured at the route or permission level
    // For this implementation, we return false (no policy-based access)
    // This can be extended in the future to support policy associations
    return false;
}
