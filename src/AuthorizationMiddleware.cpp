#include "AuthorizationMiddleware.h"
#include "AuthorizationContext.h"
#include "Permission.h"
#include "ErrorHandler.h"
#include "Application.h"
#include <Poco/JSON/Object.h>
#include <Poco/JSON/Array.h>
#include <Poco/JSON/Stringifier.h>
#include <sstream>

AuthorizationMiddleware::AuthorizationMiddleware(
    std::shared_ptr<AuthorizationEngine> authzEngine
) : _authzEngine(authzEngine) {
}

bool AuthorizationMiddleware::handleRequest(
    PocoWebFramework::Request& request,
    PocoWebFramework::Response& response
) {
    // Get authenticated user from request (set by AuthenticationMiddleware)
    auto user = AuthenticationMiddleware::getUser(request);
    
    // If no user is authenticated, return 401 (should be caught by AuthenticationMiddleware)
    if (!user) {
        response.setStatus(401);
        response.sendJson(R"({"success": false, "error": {"code": "unauthenticated", "message": "Authentication required"}})");
        return false;
    }
    
    // If no permissions are configured, allow access (unprotected route)
    // Requirements: 7.4
    if (_permissions.requiredPermissions.empty() && 
        !_permissions.checkOwnership && 
        _permissions.policies.empty()) {
        return true;
    }
    
    // Check permissions
    if (!checkPermissions(user, _permissions, request)) {
        handleAuthorizationFailure(response, "Insufficient permissions");
        return false;
    }
    
    // All checks passed - allow request to proceed
    return true;
}

void AuthorizationMiddleware::setPermissions(const RoutePermissions& permissions) {
    _permissions = permissions;
}

std::shared_ptr<AuthorizationEngine> AuthorizationMiddleware::getEngine() const {
    return _authzEngine;
}

bool AuthorizationMiddleware::checkPermissions(
    const std::shared_ptr<UserIdentity>& user,
    const RoutePermissions& perms,
    const PocoWebFramework::Request& request
) {
    int userId = user->getId();
    
    // Check required permissions
    if (!perms.requiredPermissions.empty()) {
        if (perms.requireAll) {
            // AND logic: User must have ALL required permissions
            // Requirements: 6.4
            if (!_authzEngine->canAll(userId, perms.requiredPermissions)) {
                return false;
            }
        } else {
            // OR logic: User needs ANY ONE of the required permissions
            // Requirements: 6.5
            if (!_authzEngine->canAny(userId, perms.requiredPermissions)) {
                return false;
            }
        }
    }
    
    // Check ownership if configured
    // Requirements: 7.3
    if (perms.checkOwnership) {
        // Extract resource ID from route parameters
        // Route parameters are stored in request attributes with "route_params" key
        if (request.hasAttribute("route_params")) {
            try {
                auto paramsAny = request.getAttribute("route_params");
                auto params = std::any_cast<std::map<std::string, std::string>>(paramsAny);
                
                // Get the resource ID from the specified parameter
                auto paramIt = params.find(perms.ownershipResourceIdParam);
                if (paramIt != params.end()) {
                    int resourceId = std::stoi(paramIt->second);
                    
                    // Check if user owns the resource
                    if (!_authzEngine->owns(userId, perms.ownershipResourceType, resourceId)) {
                        return false;
                    }
                } else {
                    // Resource ID parameter not found - deny access
                    return false;
                }
            } catch (const std::exception&) {
                // Failed to extract or parse resource ID - deny access
                return false;
            }
        } else {
            // No route parameters available - deny access
            return false;
        }
    }
    
    // Check custom policies if configured
    if (!perms.policies.empty()) {
        // Build authorization context for policy evaluation
        AuthorizationContext context;
        context.user = user;
        context.permission = Permission(""); // No specific permission for policy-only checks
        context.ipAddress = request.getClientAddress();
        context.userAgent = request.getHeader("User-Agent", "");
        context.timestamp = Poco::DateTime();
        
        // Add resource information if ownership check was configured
        if (perms.checkOwnership && request.hasAttribute("route_params")) {
            try {
                auto paramsAny = request.getAttribute("route_params");
                auto params = std::any_cast<std::map<std::string, std::string>>(paramsAny);
                
                auto paramIt = params.find(perms.ownershipResourceIdParam);
                if (paramIt != params.end()) {
                    context.resourceType = perms.ownershipResourceType;
                    context.resourceId = std::stoi(paramIt->second);
                }
            } catch (const std::exception&) {
                // Ignore errors in resource extraction for policy context
            }
        }
        
        // Evaluate all policies (all must pass)
        for (const auto& policyName : perms.policies) {
            if (!_authzEngine->satisfiesPolicy(policyName, context)) {
                return false;
            }
        }
    }
    
    return true;
}

void AuthorizationMiddleware::handleAuthorizationFailure(
    PocoWebFramework::Response& response,
    const std::string& reason
) {
    // Send 403 Forbidden response
    // Requirements: 6.2, 9.1, 9.2
    response.setStatus(403);
    
    // Format error response (production mode - no sensitive details)
    // Requirements: 9.2, 9.4
    std::string errorJson = formatAuthorizationError(reason, {}, {}, {}, false);
    
    response.sendJson(errorJson);
}

std::string AuthorizationMiddleware::formatAuthorizationError(
    const std::string& reason,
    const std::vector<std::string>& requiredPermissions,
    const std::vector<std::string>& userPermissions,
    const std::vector<std::string>& userRoles,
    bool isDevelopment
) {
    // Create base error response
    // Requirements: 9.2
    Poco::JSON::Object errorObj;
    errorObj.set("success", false);
    
    Poco::JSON::Object errorDetails;
    errorDetails.set("code", "insufficient_permissions");
    
    // In production mode, use generic message without revealing sensitive information
    // Requirements: 9.4
    if (!isDevelopment) {
        errorDetails.set("message", "You do not have permission to perform this action");
    } else {
        // In development mode, include detailed information
        // Requirements: 9.5
        errorDetails.set("message", "You do not have permission to perform this action");
        
        // Add detailed information for debugging
        Poco::JSON::Object details;
        
        // Include reason if provided
        if (!reason.empty()) {
            details.set("reason", reason);
        }
        
        // Include required permissions if provided
        if (!requiredPermissions.empty()) {
            Poco::JSON::Array reqPermsArray;
            for (const auto& perm : requiredPermissions) {
                reqPermsArray.add(perm);
            }
            details.set("required_permissions", reqPermsArray);
        }
        
        // Include user's permissions if provided
        if (!userPermissions.empty()) {
            Poco::JSON::Array userPermsArray;
            for (const auto& perm : userPermissions) {
                userPermsArray.add(perm);
            }
            details.set("user_permissions", userPermsArray);
        }
        
        // Include user's roles if provided
        if (!userRoles.empty()) {
            Poco::JSON::Array userRolesArray;
            for (const auto& role : userRoles) {
                userRolesArray.add(role);
            }
            details.set("user_roles", userRolesArray);
        }
        
        errorDetails.set("details", details);
    }
    
    errorObj.set("error", errorDetails);
    
    // Convert to JSON string
    std::ostringstream oss;
    Poco::JSON::Stringifier::stringify(errorObj, oss);
    
    return oss.str();
}
