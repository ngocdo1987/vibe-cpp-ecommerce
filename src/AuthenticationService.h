#ifndef AUTHENTICATIONSERVICE_H
#define AUTHENTICATIONSERVICE_H

#include <string>
#include <memory>
#include "UserIdentity.h"
#include "CredentialValidator.h"
#include "SessionManager.h"
#include "RateLimiter.h"
#include "RememberMeTokenRepository.h"
#include "CSRFProtection.h"
#include "AuthEventDispatcher.h"

/**
 * LoginRequest structure
 * 
 * Represents a login request with all necessary authentication data.
 * This structure encapsulates the credentials and metadata needed
 * for the complete login flow including CSRF protection, rate limiting,
 * and remember-me functionality.
 * 
 * Requirements: 3.1, 3.5
 */
struct LoginRequest {
    std::string identifier;     // Username or email address
    std::string password;       // Plaintext password (will be verified, not stored)
    bool rememberMe;           // Whether to generate a remember-me token
    std::string csrfToken;     // CSRF token from the login form
    std::string ipAddress;     // Client IP address for rate limiting and logging
};

/**
 * LoginResult structure
 * 
 * Represents the result of a login attempt with all relevant data
 * for the response. Contains success status, user identity (if successful),
 * remember-me token (if requested), and error details (if failed).
 * 
 * Requirements: 3.1, 3.5
 */
struct LoginResult {
    bool success;                              // True if login succeeded
    std::shared_ptr<UserIdentity> identity;    // User identity (null if login failed)
    std::string rememberMeToken;               // Raw remember-me token for cookie (empty if not requested or failed)
    std::string errorCode;                     // Error code: "invalid_credentials", "account_locked", "rate_limit_exceeded", etc.
    std::string errorMessage;                  // Human-readable error message
};

/**
 * AuthenticationService class
 * 
 * Orchestrates the complete authentication flow including login, logout,
 * session management, remember-me tokens, CSRF protection, rate limiting,
 * and authentication events.
 * 
 * This is the main entry point for authentication operations in the framework.
 * It coordinates multiple components to provide secure, feature-rich authentication.
 * 
 * Responsibilities:
 * - Orchestrate login flow with CSRF validation, rate limiting, and credential validation
 * - Create authenticated sessions on successful login
 * - Generate remember-me tokens when requested
 * - Trigger authentication events for logging and extensibility
 * - Handle logout with session destruction and token invalidation
 * - Authenticate requests by session or remember-me token
 * - Invalidate sessions when account state changes
 * 
 * Requirements: 3.1, 3.4, 3.5, 3.6, 4.1, 4.2, 4.3, 5.1, 5.2, 5.3, 5.5, 6.3
 */
class AuthenticationService {
public:
    /**
     * Constructor
     * 
     * @param validator Credential validator for password verification
     * @param sessionMgr Session manager for session operations
     * @param rateLimiter Rate limiter for brute force protection
     * @param tokenRepo Remember-me token repository
     * @param csrfProtection CSRF protection for form validation
     * @param eventDispatcher Event dispatcher for authentication hooks
     */
    AuthenticationService(
        std::shared_ptr<CredentialValidator> validator,
        std::shared_ptr<SessionManager> sessionMgr,
        std::shared_ptr<RateLimiter> rateLimiter,
        std::shared_ptr<PocoWebFramework::RememberMeTokenRepository> tokenRepo,
        std::shared_ptr<PocoWebFramework::CSRFProtection> csrfProtection,
        std::shared_ptr<PocoWebFramework::AuthEventDispatcher> eventDispatcher
    );
    
    /**
     * Process a login request
     * 
     * This method orchestrates the complete login flow:
     * 1. Validate CSRF token
     * 2. Check rate limiting
     * 3. Validate credentials
     * 4. Create authenticated session
     * 5. Generate remember-me token if requested
     * 6. Trigger authentication events
     * 7. Return result with identity and tokens
     * 
     * @param request Login request with credentials and metadata
     * @param session Session object to store authentication state
     * @return LoginResult with success status, identity, and tokens
     * 
     * Requirements: 3.1, 3.4, 3.5, 3.6, 4.1
     */
    LoginResult login(const LoginRequest& request, Session& session);
    
    /**
     * Process a logout request
     * 
     * This method:
     * 1. Removes authentication data from session
     * 2. Destroys the current session
     * 3. Regenerates session ID to prevent fixation
     * 4. Invalidates remember-me tokens
     * 5. Triggers logout event
     * 
     * @param session Session object to clear
     * 
     * Requirements: 5.1, 5.2, 5.3, 5.5
     */
    void logout(Session& session);
    
    /**
     * Authenticate a request by session
     * 
     * Retrieves the user identity from the session if present and valid.
     * 
     * @param session Session object to check
     * @return User identity if authenticated, nullptr otherwise
     * 
     * Requirements: 4.2, 4.3
     */
    std::shared_ptr<UserIdentity> authenticateBySession(Session& session);
    
    /**
     * Authenticate a request by remember-me token
     * 
     * Verifies the remember-me token and returns the user identity if valid.
     * Automatically rotates the token for security.
     * 
     * @param token Raw remember-me token from cookie
     * @return User identity if token is valid, nullptr otherwise
     * 
     * Requirements: 6.3
     */
    std::shared_ptr<UserIdentity> authenticateByRememberMeToken(const std::string& token);
    
    /**
     * Invalidate all sessions for a user
     * 
     * Called when account state changes (disabled, locked) to ensure
     * the user cannot access protected resources with existing sessions.
     * 
     * @param userId User ID whose sessions should be invalidated
     * 
     * Requirements: 4.5, 10.3
     */
    void invalidateUserSessions(int userId);
    
private:
    std::shared_ptr<CredentialValidator> _validator;
    std::shared_ptr<SessionManager> _sessionMgr;
    std::shared_ptr<RateLimiter> _rateLimiter;
    std::shared_ptr<PocoWebFramework::RememberMeTokenRepository> _tokenRepo;
    std::shared_ptr<PocoWebFramework::CSRFProtection> _csrfProtection;
    std::shared_ptr<PocoWebFramework::AuthEventDispatcher> _eventDispatcher;
};

#endif // AUTHENTICATIONSERVICE_H
