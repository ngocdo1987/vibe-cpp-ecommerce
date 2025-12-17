#include "AuthorizationHelpers.h"
#include "FrameworkException.h"
#include <stdexcept>

namespace AuthorizationHelpers {

// ========== PermissionChecker Implementation ==========

PermissionChecker::PermissionChecker(int userId, std::shared_ptr<AuthorizationEngine> engine)
    : _userId(userId), _engine(engine) {
    if (!engine) {
        throw std::invalid_argument("Authorization engine cannot be null");
    }
}

PermissionChecker PermissionChecker::forUser(std::shared_ptr<UserIdentity> user,
                                            std::shared_ptr<AuthorizationEngine> engine) {
    if (!user) {
        throw std::invalid_argument("User identity cannot be null");
    }
    return PermissionChecker(user->getId(), engine);
}

PermissionChecker PermissionChecker::forUserId(int userId,
                                              std::shared_ptr<AuthorizationEngine> engine) {
    if (userId <= 0) {
        throw std::invalid_argument("User ID must be positive");
    }
    return PermissionChecker(userId, engine);
}

bool PermissionChecker::can(const std::string& permission) {
    return _engine->can(_userId, permission);
}

bool PermissionChecker::can(const std::string& permission,
                           const std::string& resourceType,
                           int resourceId) {
    return _engine->can(_userId, permission, resourceType, resourceId);
}

bool PermissionChecker::canAny(const std::vector<std::string>& permissions) {
    return _engine->canAny(_userId, permissions);
}

bool PermissionChecker::canAll(const std::vector<std::string>& permissions) {
    return _engine->canAll(_userId, permissions);
}

bool PermissionChecker::owns(const std::string& resourceType, int resourceId) {
    return _engine->owns(_userId, resourceType, resourceId);
}

bool PermissionChecker::satisfiesPolicy(const std::string& policyName,
                                       const AuthorizationContext& context) {
    return _engine->satisfiesPolicy(policyName, context);
}

// ========== RoutePermissionBuilder Implementation ==========

RoutePermissionBuilder::RoutePermissionBuilder() {
    // Initialize with defaults
    _permissions.requireAll = true;
    _permissions.checkOwnership = false;
}

RoutePermissionBuilder& RoutePermissionBuilder::require(const std::string& permission) {
    _permissions.requiredPermissions.push_back(permission);
    _permissions.requireAll = true;
    return *this;
}

RoutePermissionBuilder& RoutePermissionBuilder::requireAll(
    const std::vector<std::string>& permissions) {
    _permissions.requiredPermissions = permissions;
    _permissions.requireAll = true;
    return *this;
}

RoutePermissionBuilder& RoutePermissionBuilder::requireAny(
    const std::vector<std::string>& permissions) {
    _permissions.requiredPermissions = permissions;
    _permissions.requireAll = false;
    return *this;
}

RoutePermissionBuilder& RoutePermissionBuilder::checkOwnership(
    const std::string& resourceType,
    const std::string& resourceIdParam) {
    _permissions.checkOwnership = true;
    _permissions.ownershipResourceType = resourceType;
    _permissions.ownershipResourceIdParam = resourceIdParam;
    return *this;
}

RoutePermissionBuilder& RoutePermissionBuilder::withPolicy(const std::string& policyName) {
    _permissions.policies.push_back(policyName);
    return *this;
}

RoutePermissionBuilder& RoutePermissionBuilder::withPolicies(
    const std::vector<std::string>& policyNames) {
    _permissions.policies.insert(_permissions.policies.end(),
                                policyNames.begin(),
                                policyNames.end());
    return *this;
}

RoutePermissions RoutePermissionBuilder::build() const {
    // Validate configuration
    if (_permissions.requiredPermissions.empty() && _permissions.policies.empty()) {
        throw std::invalid_argument(
            "RoutePermissions must have at least one required permission or policy");
    }
    
    if (_permissions.checkOwnership) {
        if (_permissions.ownershipResourceType.empty()) {
            throw std::invalid_argument(
                "Ownership resource type must be specified when checkOwnership is true");
        }
        if (_permissions.ownershipResourceIdParam.empty()) {
            throw std::invalid_argument(
                "Ownership resource ID parameter must be specified when checkOwnership is true");
        }
    }
    
    return _permissions;
}

// ========== Helper Functions Implementation ==========

void requireAdmin(int userId, std::shared_ptr<AuthorizationEngine> engine) {
    if (!isAdmin(userId, engine)) {
        throw InsufficientPermissionsException("admin.access");
    }
}

void requirePermission(int userId, const std::string& permission,
                      std::shared_ptr<AuthorizationEngine> engine) {
    if (!engine->can(userId, permission)) {
        throw InsufficientPermissionsException(permission);
    }
}

void requireOwnership(int userId, const std::string& resourceType, int resourceId,
                     std::shared_ptr<AuthorizationEngine> engine) {
    if (!engine->owns(userId, resourceType, resourceId)) {
        throw InsufficientPermissionsException(
            "Ownership of " + resourceType + " " + std::to_string(resourceId));
    }
}

} // namespace AuthorizationHelpers
