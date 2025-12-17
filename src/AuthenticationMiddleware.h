#ifndef AUTHENTICATIONMIDDLEWARE_H
#define AUTHENTICATIONMIDDLEWARE_H

#include <string>
#include <memory>
#include "Request.h"
#include "Response.h"
#include "AuthenticationService.h"
#include "UserIdentity.h"

/**
 * AuthenticationMiddleware class
 * 
 * Middleware that intercepts requests to protected routes and verifies
 * authentication status. This middleware:
 * 
 * 1. Checks for authenticated session
 * 2. Falls back to remember-me token if no session
 * 3. Attaches user identity to request if authenticated
 * 4. Rejects unauthenticated requests with 401 and redirects to login
 * 5. Rejects disabled/locked accounts with 403
 * 
 * The middleware can be configured to require authentication or allow
 * unauthenticated requests to pass through (useful for optional authentication).
 * 
 * Responsibilities:
 * - Intercept requests before they reach controllers
 * - Verify authentication status via session or remember-me token
 * - Attach user identity to request for controller access
 * - Handle authentication failures with appropriate redirects/errors
 * - Check account state (disabled, locked) and reject if necessary
 * 
 * Requirements: 6.1, 6.2, 6.3, 6.4, 6.5
 */
class AuthenticationMiddleware {
public:
    /**
     * Constructor
     * 
     * @param authService Authentication service for verifying credentials
     * @param sessionMgr Session manager for accessing session data
     * @param loginUrl URL to redirect to when authentication is required (default: "/login")
     */
    AuthenticationMiddleware(
        std::shared_ptr<AuthenticationService> authService,
        std::shared_ptr<SessionManager> sessionMgr,
        const std::string& loginUrl = "/login"
    );
    
    /**
     * Process request before controller
     * 
     * This method is called before the controller handles the request.
     * It checks authentication status and either:
     * - Allows the request to proceed (returns true)
     * - Rejects the request with redirect/error (returns false)
     * 
     * The authentication flow:
     * 1. Check session for authenticated user identity
     * 2. If no session, check for remember-me token
     * 3. If authenticated, attach identity to request and allow
     * 4. If not authenticated and auth required, reject with 401 and redirect
     * 5. If authenticated but account disabled/locked, reject with 403
     * 
     * @param request Request object to check and potentially modify
     * @param response Response object for sending errors/redirects
     * @return true if request should proceed to controller, false if rejected
     * 
     * Requirements: 6.1, 6.2, 6.3, 6.4, 6.5
     */
    bool handleRequest(PocoWebFramework::Request& request, PocoWebFramework::Response& response);
    
    /**
     * Set whether authentication is required
     * 
     * When true (default), unauthenticated requests are rejected.
     * When false, unauthenticated requests are allowed to proceed
     * (but identity is still attached if available).
     * 
     * @param required Whether authentication is required
     */
    void requireAuth(bool required = true);
    
    /**
     * Get authenticated user from request
     * 
     * Static helper method to retrieve the user identity that was
     * attached to the request by this middleware. Returns nullptr
     * if no user is authenticated.
     * 
     * Usage in controllers:
     * ```cpp
     * auto user = AuthenticationMiddleware::getUser(request);
     * if (user) {
     *     // User is authenticated
     *     std::string username = user->getUsername();
     * }
     * ```
     * 
     * @param request Request object to retrieve user from
     * @return User identity if authenticated, nullptr otherwise
     * 
     * Requirements: 6.2
     */
    static std::shared_ptr<UserIdentity> getUser(const PocoWebFramework::Request& request);
    
private:
    std::shared_ptr<AuthenticationService> _authService;
    std::shared_ptr<SessionManager> _sessionMgr;
    std::string _loginUrl;
    bool _requireAuth;
    
    /**
     * Check if account is in valid state (not disabled or locked)
     * 
     * @param identity User identity to check
     * @return true if account is valid, false if disabled or locked
     */
    bool isAccountValid(const std::shared_ptr<UserIdentity>& identity);
    
    /**
     * Get remember-me token from request cookies
     * 
     * @param request Request object to extract cookie from
     * @return Remember-me token value, or empty string if not found
     */
    std::string getRememberMeToken(const PocoWebFramework::Request& request);
    
    /**
     * Get session ID from request cookies
     * 
     * @param request Request object to extract session cookie from
     * @return Session ID, or empty string if not found
     */
    std::string getSessionId(const PocoWebFramework::Request& request);
};

#endif // AUTHENTICATIONMIDDLEWARE_H
