#include "LoginController.h"
#include "Session.h"
#include "SessionManager.h"
#include "ConfigLoader.h"
#include <Poco/JSON/Object.h>
#include <stdexcept>
#include <iostream>

namespace PocoWebFramework {

/**
 * Constructor
 */
LoginController::LoginController(std::shared_ptr<Request> request,
                               std::shared_ptr<Response> response,
                               std::shared_ptr<ServiceContainer> container)
    : BaseController(request, response, container) {
}

/**
 * Show login form
 * 
 * Renders the login page with a CSRF token for form protection.
 */
void LoginController::showLoginForm(const std::map<std::string, std::string>& params) {
    (void)params; // Unused
    
    try {
        // Get CSRF protection service
        auto csrfProtection = getCSRFProtection();
        
        // Get session manager and current session
        auto& sessionMgr = session();
        std::string sessionId = sessionMgr.getId();
        
        // Generate CSRF token for this session
        std::string csrfToken = csrfProtection->generateToken(sessionId);
        
        // Prepare data for the view
        ViewData data;
        data["title"] = "Login";
        data["csrf_token"] = csrfToken;
        data["error"] = "";
        
        // Check if there's an error message in the session (from previous failed attempt)
        if (sessionMgr.has(sessionId, "login_error")) {
            data["error"] = sessionMgr.get(sessionId, "login_error").convert<std::string>();
            sessionMgr.remove(sessionId, "login_error");
        }
        
        // Render the login view
        render("login", data);
        
    } catch (const std::exception& e) {
        std::cerr << "Error in showLoginForm: " << e.what() << std::endl;
        
        // Send error response
        _response->setStatus(500);
        ViewData errorData;
        errorData["title"] = "Error";
        errorData["message"] = "An error occurred while loading the login page.";
        render("error", errorData);
    }
}

/**
 * Process login request
 * 
 * Handles POST /login requests with credential validation and session creation.
 */
void LoginController::processLogin(const std::map<std::string, std::string>& params) {
    (void)params; // Unused
    
    try {
        // Get authentication service
        auto authService = getAuthService();
        
        // Get session manager and current session
        auto& sessionMgr = session();
        std::string sessionId = sessionMgr.getId();
        Session sess = sessionMgr.getSession(sessionId);
        
        // Parse login credentials from POST data
        std::string identifier = post("identifier", "");
        std::string password = post("password", "");
        std::string rememberMeStr = post("remember_me", "");
        std::string csrfToken = post("csrf_token", "");
        
        // Determine if remember-me is requested
        bool rememberMe = (rememberMeStr == "1" || rememberMeStr == "true" || rememberMeStr == "on");
        
        // Get client IP address
        std::string ipAddress = _request->getClientAddress();
        
        // Build login request
        LoginRequest loginRequest;
        loginRequest.identifier = identifier;
        loginRequest.password = password;
        loginRequest.rememberMe = rememberMe;
        loginRequest.csrfToken = csrfToken;
        loginRequest.ipAddress = ipAddress;
        
        // Call AuthenticationService.login
        LoginResult result = authService->login(loginRequest, sess);
        
        // Check if client expects JSON response (AJAX request)
        std::string acceptHeader = _request->getHeader("Accept", "");
        bool wantsJson = (acceptHeader.find("application/json") != std::string::npos);
        
        if (result.success) {
            // Login successful
            
            // Set remember-me cookie if token provided
            if (!result.rememberMeToken.empty()) {
                // Get cookie configuration
                std::string cookieName = getConfig("auth.cookie.remember_me_name", "remember_me");
                int cookieLifetime = std::stoi(getConfig("auth.cookie.remember_me_lifetime", "2592000")); // 30 days default
                bool cookieSecure = (getConfig("auth.cookie.secure", "true") == "true");
                bool cookieHttpOnly = (getConfig("auth.cookie.http_only", "true") == "true");
                
                _response->setCookie(cookieName, result.rememberMeToken, cookieLifetime, "/", "", cookieSecure, cookieHttpOnly);
            }
            
            // Get post-login redirect URL
            std::string redirectUrl = getConfig("auth.routes.post_login_redirect", "/dashboard");
            
            if (wantsJson) {
                // Return JSON response for AJAX requests
                Poco::JSON::Object jsonResponse;
                jsonResponse.set("success", true);
                jsonResponse.set("redirect", redirectUrl);
                json(jsonResponse);
            } else {
                // Redirect to post-login URL
                redirect(redirectUrl, 302);
            }
            
        } else {
            // Login failed
            
            if (wantsJson) {
                // Return JSON error response
                Poco::JSON::Object jsonResponse;
                jsonResponse.set("success", false);
                
                Poco::JSON::Object errorObj;
                errorObj.set("code", result.errorCode);
                errorObj.set("message", result.errorMessage);
                jsonResponse.set("error", errorObj);
                
                // Set appropriate HTTP status code
                if (result.errorCode == "rate_limit_exceeded") {
                    _response->setStatus(429);
                } else if (result.errorCode == "account_locked" || result.errorCode == "account_disabled") {
                    _response->setStatus(403);
                } else if (result.errorCode == "csrf_token_mismatch") {
                    _response->setStatus(403);
                } else {
                    _response->setStatus(401);
                }
                
                json(jsonResponse);
            } else {
                // Store error in session and redirect back to login form
                sessionMgr.set(sessionId, "login_error", result.errorMessage);
                redirect("/login", 302);
            }
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error in processLogin: " << e.what() << std::endl;
        
        // Check if client expects JSON
        std::string acceptHeader = _request->getHeader("Accept", "");
        bool wantsJson = (acceptHeader.find("application/json") != std::string::npos);
        
        if (wantsJson) {
            Poco::JSON::Object jsonResponse;
            jsonResponse.set("success", false);
            
            Poco::JSON::Object errorObj;
            errorObj.set("code", "internal_error");
            errorObj.set("message", "An internal error occurred during login.");
            jsonResponse.set("error", errorObj);
            
            _response->setStatus(500);
            json(jsonResponse);
        } else {
            _response->setStatus(500);
            ViewData errorData;
            errorData["title"] = "Error";
            errorData["message"] = "An error occurred during login. Please try again.";
            render("error", errorData);
        }
    }
}

/**
 * Process logout request
 * 
 * Handles POST /logout requests with session destruction and cookie clearing.
 */
void LoginController::processLogout(const std::map<std::string, std::string>& params) {
    (void)params; // Unused
    
    try {
        // Get authentication service
        auto authService = getAuthService();
        
        // Get session manager and current session
        auto& sessionMgr = session();
        std::string sessionId = sessionMgr.getId();
        Session sess = sessionMgr.getSession(sessionId);
        
        // Call AuthenticationService.logout
        authService->logout(sess);
        
        // Clear remember-me cookie
        std::string cookieName = getConfig("auth.cookie.remember_me_name", "remember_me");
        _response->deleteCookie(cookieName, "/", "");
        
        // Get post-logout redirect URL
        std::string redirectUrl = getConfig("auth.routes.post_logout_redirect", "/");
        
        // Redirect to post-logout URL
        redirect(redirectUrl, 302);
        
    } catch (const std::exception& e) {
        std::cerr << "Error in processLogout: " << e.what() << std::endl;
        
        // Even if logout fails, redirect to home page
        redirect("/", 302);
    }
}

/**
 * Get AuthenticationService from service container
 */
std::shared_ptr<AuthenticationService> LoginController::getAuthService() {
    if (!_container->has("authenticationService")) {
        throw std::runtime_error("AuthenticationService is not registered in the service container");
    }
    return _container->resolve<AuthenticationService>("authenticationService");
}

/**
 * Get CSRFProtection from service container
 */
std::shared_ptr<CSRFProtection> LoginController::getCSRFProtection() {
    if (!_container->has("csrfProtection")) {
        throw std::runtime_error("CSRFProtection is not registered in the service container");
    }
    return _container->resolve<CSRFProtection>("csrfProtection");
}

/**
 * Get configuration value with default
 */
std::string LoginController::getConfig(const std::string& key, const std::string& defaultValue) {
    try {
        if (_container->has("config")) {
            auto configLoader = _container->resolve<ConfigLoader>("config");
            return configLoader->get(key, defaultValue);
        }
    } catch (const std::exception& e) {
        std::cerr << "Error loading config key '" << key << "': " << e.what() << std::endl;
    }
    return defaultValue;
}

} // namespace PocoWebFramework
