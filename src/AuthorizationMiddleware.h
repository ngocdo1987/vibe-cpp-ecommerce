#ifndef AUTHORIZATIONMIDDLEWARE_H
#define AUTHORIZATIONMIDDLEWARE_H

#include "Request.h"
#include "Response.h"
#include "AuthorizationEngine.h"
#include "RoutePermissions.h"
#include "UserIdentity.h"
#include "AuthenticationMiddleware.h"
#include <memory>
#include <string>
#include <vector>

/**
 * AuthorizationMiddleware class
 * 
 * Middleware that intercepts requests to check authorization permissions
 * before allowing access to protected routes. This middleware:
 * 
 * 1. Retrieves authenticated user from request (set by AuthenticationMiddleware)
 * 2. Checks required permissions based on route configuration
 * 3. Supports AND/OR logic for multiple permissions
 * 4. Supports ownership-based authorization with route parameter extraction
 * 5. Evaluates custom policies if configured
 * 6. Rejects unauthorized requests with 403 Forbidden
 * 7. Allows authorized requests to proceed to controller
 * 
 * The middleware must be applied after AuthenticationMiddleware to ensure
 * a user identity is available for authorization checks.
 * 
 * Requirements: 6.1, 6.2, 6.3, 6.4, 6.5, 7.2, 7.3, 7.4
 */
class AuthorizationMiddleware {
public:
    /**
     * Constructor
     * 
     * @param authzEngine Authorization engine for permission checks
     */
    explicit AuthorizationMiddleware(std::shared_ptr<AuthorizationEngine> authzEngine);
    
    /**
     * Process request before controller
     * 
     * This method is called before the controller handles the request.
     * It checks authorization permissions and either:
     * - Allows the request to proceed (returns true)
     * - Rejects the request with 403 Forbidden (returns false)
     * 
     * The authorization flow:
     * 1. Retrieve authenticated user from request
     * 2. If no permissions configured, allow request (unprotected route)
     * 3. Check required permissions (AND or OR logic)
     * 4. Check ownership if configured
     * 5. Evaluate custom policies if configured
     * 6. If authorized, allow request to proceed
     * 7. If unauthorized, reject with 403 and error message
     * 
     * @param request Request object containing user identity and route parameters
     * @param response Response object for sending errors
     * @return true if request should proceed to controller, false if rejected
     * 
     * Requirements: 6.1, 6.2, 6.3, 7.2, 7.4
     */
    bool handleRequest(PocoWebFramework::Request& request, PocoWebFramework::Response& response);
    
    /**
     * Configure permission requirements for the current route
     * 
     * This method sets the authorization requirements that will be checked
     * when handleRequest is called. It should be called before the middleware
     * processes the request (typically during route registration).
     * 
     * @param permissions Route permission configuration
     * 
     * Requirements: 7.1
     */
    void setPermissions(const RoutePermissions& permissions);
    
    /**
     * Get the authorization engine for manual checks in controllers
     * 
     * Controllers can use this method to access the authorization engine
     * for manual permission checks beyond the automatic middleware checks.
     * 
     * @return Shared pointer to the authorization engine
     */
    std::shared_ptr<AuthorizationEngine> getEngine() const;
    
private:
    /**
     * Check if user has required permissions
     * 
     * Evaluates permission requirements based on the configured logic:
     * - AND logic: User must have ALL required permissions
     * - OR logic: User needs ANY ONE of the required permissions
     * 
     * @param user User identity to check permissions for
     * @param perms Route permission configuration
     * @param request Request object for extracting route parameters
     * @return true if user has required permissions, false otherwise
     * 
     * Requirements: 6.4, 6.5, 7.3
     */
    bool checkPermissions(const std::shared_ptr<UserIdentity>& user,
                         const RoutePermissions& perms,
                         const PocoWebFramework::Request& request);
    
    /**
     * Handle authorization failure
     * 
     * Sends a 403 Forbidden response with an appropriate error message.
     * The error message does not reveal specific permission details to
     * maintain security.
     * 
     * @param response Response object for sending error
     * @param reason Reason for authorization failure (for logging)
     * 
     * Requirements: 6.2, 9.2, 9.4
     */
    void handleAuthorizationFailure(PocoWebFramework::Response& response,
                                   const std::string& reason);
    
    /**
     * Format authorization error as JSON
     * 
     * Creates a JSON error response for authorization failures.
     * In production mode, returns a generic error message without sensitive details.
     * In development mode, includes detailed information about the failure.
     * 
     * @param reason Reason for authorization failure
     * @param requiredPermissions List of required permissions (optional)
     * @param userPermissions List of user's permissions (optional, dev mode only)
     * @param userRoles List of user's roles (optional, dev mode only)
     * @param isDevelopment Whether to include detailed information
     * @return JSON string containing the error response
     * 
     * Requirements: 9.2, 9.4, 9.5
     */
    static std::string formatAuthorizationError(
        const std::string& reason,
        const std::vector<std::string>& requiredPermissions = {},
        const std::vector<std::string>& userPermissions = {},
        const std::vector<std::string>& userRoles = {},
        bool isDevelopment = false
    );
    
    std::shared_ptr<AuthorizationEngine> _authzEngine;
    RoutePermissions _permissions;
};

#endif // AUTHORIZATIONMIDDLEWARE_H
