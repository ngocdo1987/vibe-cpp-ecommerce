#ifndef AUTHORIZATIONCONTEXT_H
#define AUTHORIZATIONCONTEXT_H

#include "UserIdentity.h"
#include "Permission.h"
#include <memory>
#include <optional>
#include <string>
#include <map>
#include <Poco/DateTime.h>

/**
 * AuthorizationContext structure
 * 
 * Encapsulates all information needed for making an authorization decision.
 * This context is passed to policy evaluators and the authorization engine
 * to determine whether a user has permission to perform an action.
 * 
 * The context includes:
 * - User identity (who is making the request)
 * - Permission being checked (what action is being requested)
 * - Optional resource information (what resource is being accessed)
 * - Request context (IP address, user agent, additional request data)
 * - Timestamp (when the authorization check occurred)
 */
struct AuthorizationContext {
    /**
     * The authenticated user making the request.
     * This should be populated from the authentication middleware.
     */
    std::shared_ptr<UserIdentity> user;
    
    /**
     * The permission being checked.
     * This represents the action the user wants to perform.
     */
    Permission permission;
    
    /**
     * Optional resource type (e.g., "posts", "users", "documents").
     * Used for ownership-based and resource-specific authorization.
     */
    std::optional<std::string> resourceType;
    
    /**
     * Optional resource ID.
     * Used to identify the specific resource instance being accessed.
     */
    std::optional<int> resourceId;
    
    /**
     * Additional resource attributes for policy evaluation.
     * Can include properties like department, status, visibility, etc.
     */
    std::map<std::string, std::string> resourceAttributes;
    
    /**
     * IP address of the client making the request.
     * Used for audit logging and IP-based policies.
     */
    std::string ipAddress;
    
    /**
     * User agent string from the HTTP request.
     * Used for audit logging and device-based policies.
     */
    std::string userAgent;
    
    /**
     * Additional request data for policy evaluation.
     * Can include query parameters, headers, or other request context.
     */
    std::map<std::string, std::string> requestData;
    
    /**
     * Timestamp when the authorization check was initiated.
     * Used for audit logging and time-based policies.
     */
    Poco::DateTime timestamp;
};

#endif // AUTHORIZATIONCONTEXT_H
