#include "AuthenticationMiddleware.h"
#include "Session.h"
#include "SessionManager.h"
#include <Poco/Net/HTTPCookie.h>
#include <Poco/Net/NameValueCollection.h>

/**
 * Attribute key for storing user identity in request
 */
static const std::string USER_ATTRIBUTE_KEY = "authenticated_user";

/**
 * Cookie name for remember-me token
 * TODO: Make this configurable via AuthConfig
 */
static const std::string REMEMBER_ME_COOKIE_NAME = "remember_me";

/**
 * Cookie name for session ID
 * TODO: Make this configurable via session config
 */
static const std::string SESSION_COOKIE_NAME = "PHPSESSID";

/**
 * Constructor
 */
AuthenticationMiddleware::AuthenticationMiddleware(
    std::shared_ptr<AuthenticationService> authService,
    std::shared_ptr<SessionManager> sessionMgr,
    const std::string& loginUrl
)
    : _authService(authService)
    , _sessionMgr(sessionMgr)
    , _loginUrl(loginUrl)
    , _requireAuth(true)
{
}

/**
 * Process request before controller
 * 
 * Requirements: 6.1, 6.2, 6.3, 6.4, 6.5
 */
bool AuthenticationMiddleware::handleRequest(
    PocoWebFramework::Request& request,
    PocoWebFramework::Response& response
) {
    std::shared_ptr<UserIdentity> identity = nullptr;
    
    // Step 1: Check session for authenticated user identity (Requirement 6.1)
    std::string sessionId = getSessionId(request);
    if (!sessionId.empty()) {
        // Create a Session object to pass to the authentication service
        Session session(sessionId, _sessionMgr);
        
        // Try to authenticate by session
        identity = _authService->authenticateBySession(session);
    }
    
    // Step 2: Fall back to remember-me token if no session (Requirement 6.3)
    if (!identity) {
        std::string rememberMeToken = getRememberMeToken(request);
        if (!rememberMeToken.empty()) {
            identity = _authService->authenticateByRememberMeToken(rememberMeToken);
            
            // If remember-me authentication succeeded, create a new session
            if (identity && !sessionId.empty()) {
                Session session(sessionId, _sessionMgr);
                // Store the user identity in the session for future requests
                session.set("user_id", identity->getId());
            }
        }
    }
    
    // Step 3: If authenticated, check account state
    if (identity) {
        // Check if account is disabled or locked (Requirement 6.5)
        if (!isAccountValid(identity)) {
            // Reject disabled/locked accounts with 403
            response.setStatus(403, "Forbidden");
            response.sendJson(R"({
                "success": false,
                "error": {
                    "code": "account_unavailable",
                    "message": "Your account is not available. Please contact support."
                }
            })");
            return false;
        }
        
        // Step 4: Attach user identity to request (Requirement 6.2)
        request.setAttribute(USER_ATTRIBUTE_KEY, identity);
        
        // Allow request to proceed
        return true;
    }
    
    // Step 5: Handle unauthenticated requests
    if (_requireAuth) {
        // Reject unauthenticated requests with 401 and redirect to login (Requirement 6.4)
        response.setStatus(401, "Unauthorized");
        
        // Check if this is an AJAX/API request (wants JSON response)
        std::string acceptHeader = request.getHeader("Accept", "");
        bool wantsJson = acceptHeader.find("application/json") != std::string::npos;
        
        if (wantsJson) {
            // Send JSON error for API requests
            response.sendJson(R"({
                "success": false,
                "error": {
                    "code": "authentication_required",
                    "message": "Authentication required. Please log in."
                }
            })");
        } else {
            // Redirect to login page for browser requests
            // Store the original URL for post-login redirect
            std::string returnUrl = request.getURI();
            std::string redirectUrl = _loginUrl;
            if (!returnUrl.empty() && returnUrl != _loginUrl) {
                // Append return URL as query parameter
                redirectUrl += "?return=" + returnUrl;
            }
            response.redirect(redirectUrl, 302);
        }
        
        return false;
    }
    
    // If authentication is not required, allow request to proceed
    // (identity will be nullptr, which is fine for optional auth)
    return true;
}

/**
 * Set whether authentication is required
 */
void AuthenticationMiddleware::requireAuth(bool required) {
    _requireAuth = required;
}

/**
 * Get authenticated user from request
 * 
 * Requirements: 6.2
 */
std::shared_ptr<UserIdentity> AuthenticationMiddleware::getUser(
    const PocoWebFramework::Request& request
) {
    if (!request.hasAttribute(USER_ATTRIBUTE_KEY)) {
        return nullptr;
    }
    
    try {
        std::any attr = request.getAttribute(USER_ATTRIBUTE_KEY);
        return std::any_cast<std::shared_ptr<UserIdentity>>(attr);
    } catch (const std::bad_any_cast&) {
        // Attribute exists but is not a UserIdentity pointer
        return nullptr;
    }
}

/**
 * Check if account is in valid state
 */
bool AuthenticationMiddleware::isAccountValid(
    const std::shared_ptr<UserIdentity>& identity
) {
    if (!identity) {
        return false;
    }
    
    // Check if account is disabled
    if (identity->isDisabled()) {
        return false;
    }
    
    // Check if account is locked
    if (identity->isLocked()) {
        // Check if lock has expired
        Poco::DateTime now;
        Poco::DateTime lockedUntil = identity->getLockedUntil();
        
        // If locked until is in the past, the lock has expired
        // and the account should be considered valid
        if (lockedUntil < now) {
            // Lock has expired, account is valid
            // Note: In a full implementation, we might want to update
            // the database to clear the lock flag here
            return true;
        }
        
        // Lock is still active
        return false;
    }
    
    // Check if account is active
    if (!identity->isActive()) {
        return false;
    }
    
    return true;
}

/**
 * Get remember-me token from request cookies
 */
std::string AuthenticationMiddleware::getRememberMeToken(
    const PocoWebFramework::Request& request
) {
    // Get the Cookie header
    std::string cookieHeader = request.getHeader("Cookie", "");
    if (cookieHeader.empty()) {
        return "";
    }
    
    // Parse cookies using Poco's NameValueCollection
    Poco::Net::NameValueCollection cookies;
    
    // Split cookie header by semicolons
    size_t pos = 0;
    while (pos < cookieHeader.length()) {
        // Find the next semicolon
        size_t semicolon = cookieHeader.find(';', pos);
        if (semicolon == std::string::npos) {
            semicolon = cookieHeader.length();
        }
        
        // Extract cookie pair
        std::string cookiePair = cookieHeader.substr(pos, semicolon - pos);
        
        // Trim whitespace
        size_t start = cookiePair.find_first_not_of(" \t");
        if (start != std::string::npos) {
            cookiePair = cookiePair.substr(start);
        }
        
        // Find the equals sign
        size_t equals = cookiePair.find('=');
        if (equals != std::string::npos) {
            std::string name = cookiePair.substr(0, equals);
            std::string value = cookiePair.substr(equals + 1);
            
            // Check if this is the remember-me cookie
            if (name == REMEMBER_ME_COOKIE_NAME) {
                return value;
            }
        }
        
        // Move to next cookie
        pos = semicolon + 1;
    }
    
    return "";
}

/**
 * Get session ID from request cookies
 */
std::string AuthenticationMiddleware::getSessionId(
    const PocoWebFramework::Request& request
) {
    // Get the Cookie header
    std::string cookieHeader = request.getHeader("Cookie", "");
    if (cookieHeader.empty()) {
        return "";
    }
    
    // Split cookie header by semicolons
    size_t pos = 0;
    while (pos < cookieHeader.length()) {
        // Find the next semicolon
        size_t semicolon = cookieHeader.find(';', pos);
        if (semicolon == std::string::npos) {
            semicolon = cookieHeader.length();
        }
        
        // Extract cookie pair
        std::string cookiePair = cookieHeader.substr(pos, semicolon - pos);
        
        // Trim whitespace
        size_t start = cookiePair.find_first_not_of(" \t");
        if (start != std::string::npos) {
            cookiePair = cookiePair.substr(start);
        }
        
        // Find the equals sign
        size_t equals = cookiePair.find('=');
        if (equals != std::string::npos) {
            std::string name = cookiePair.substr(0, equals);
            std::string value = cookiePair.substr(equals + 1);
            
            // Check if this is the session cookie
            if (name == SESSION_COOKIE_NAME) {
                return value;
            }
        }
        
        // Move to next cookie
        pos = semicolon + 1;
    }
    
    return "";
}
