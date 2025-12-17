#ifndef LOGINCONTROLLER_H
#define LOGINCONTROLLER_H

#include "BaseController.h"
#include "AuthenticationService.h"
#include "CSRFProtection.h"
#include <memory>
#include <map>
#include <string>

namespace PocoWebFramework {

/**
 * LoginController class
 * 
 * Handles user authentication flows including login form display,
 * login processing, and logout. Integrates with AuthenticationService
 * for credential validation, session management, and remember-me tokens.
 * 
 * Responsibilities:
 * - Display login form with CSRF token
 * - Process login POST requests
 * - Set remember-me cookies when requested
 * - Handle logout requests
 * - Clear authentication cookies on logout
 * - Redirect to appropriate URLs after login/logout
 * 
 * Requirements: 3.1, 3.5, 5.4, 8.1
 */
class LoginController : public BaseController {
public:
    /**
     * Constructor
     * 
     * @param request Shared pointer to Request wrapper
     * @param response Shared pointer to Response wrapper
     * @param container Shared pointer to ServiceContainer for dependency resolution
     */
    LoginController(std::shared_ptr<Request> request,
                   std::shared_ptr<Response> response,
                   std::shared_ptr<ServiceContainer> container);
    
    /**
     * Show login form
     * 
     * Renders the login page with a CSRF token for form protection.
     * The CSRF token is generated and stored in the session, then
     * passed to the view for inclusion in the login form.
     * 
     * GET /login
     * 
     * Requirements: 3.1, 8.1
     * 
     * @param params Route parameters (unused)
     */
    void showLoginForm(const std::map<std::string, std::string>& params);
    
    /**
     * Process login request
     * 
     * Handles POST /login requests by:
     * 1. Parsing login credentials from request
     * 2. Calling AuthenticationService.login
     * 3. Setting remember-me cookie if token provided
     * 4. Redirecting to post-login URL on success or returning JSON
     * 5. Returning error response on failure
     * 
     * POST /login
     * 
     * Expected POST parameters:
     * - identifier: Username or email
     * - password: User password
     * - remember_me: "1" or "true" to enable remember-me (optional)
     * - csrf_token: CSRF token from login form
     * 
     * Success response (redirect or JSON):
     * - Redirect: 302 to configured post-login URL
     * - JSON: {"success": true, "redirect": "/dashboard"}
     * 
     * Error response (JSON):
     * - {"success": false, "error": {"code": "...", "message": "..."}}
     * 
     * Requirements: 3.1, 3.5
     * 
     * @param params Route parameters (unused)
     */
    void processLogin(const std::map<std::string, std::string>& params);
    
    /**
     * Process logout request
     * 
     * Handles POST /logout requests by:
     * 1. Calling AuthenticationService.logout
     * 2. Clearing remember-me cookie
     * 3. Redirecting to post-logout URL
     * 
     * POST /logout
     * 
     * Requirements: 5.4
     * 
     * @param params Route parameters (unused)
     */
    void processLogout(const std::map<std::string, std::string>& params);
    
private:
    /**
     * Get AuthenticationService from service container
     * 
     * @return Shared pointer to AuthenticationService
     * @throws std::runtime_error if service not registered
     */
    std::shared_ptr<AuthenticationService> getAuthService();
    
    /**
     * Get CSRFProtection from service container
     * 
     * @return Shared pointer to CSRFProtection
     * @throws std::runtime_error if service not registered
     */
    std::shared_ptr<CSRFProtection> getCSRFProtection();
    
    /**
     * Get configuration value with default
     * 
     * @param key Configuration key
     * @param defaultValue Default value if key not found
     * @return Configuration value or default
     */
    std::string getConfig(const std::string& key, const std::string& defaultValue);
};

} // namespace PocoWebFramework

#endif // LOGINCONTROLLER_H
