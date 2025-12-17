#include "AuthenticationService.h"
#include "Session.h"
#include "UserRepository.h"
#include <Poco/DateTime.h>

/**
 * AuthenticationService implementation
 * 
 * This file implements the complete authentication flow including login, logout,
 * session management, remember-me tokens, CSRF protection, rate limiting,
 * and authentication events.
 */

AuthenticationService::AuthenticationService(
    std::shared_ptr<CredentialValidator> validator,
    std::shared_ptr<SessionManager> sessionMgr,
    std::shared_ptr<RateLimiter> rateLimiter,
    std::shared_ptr<PocoWebFramework::RememberMeTokenRepository> tokenRepo,
    std::shared_ptr<PocoWebFramework::CSRFProtection> csrfProtection,
    std::shared_ptr<PocoWebFramework::AuthEventDispatcher> eventDispatcher
) : _validator(validator),
    _sessionMgr(sessionMgr),
    _rateLimiter(rateLimiter),
    _tokenRepo(tokenRepo),
    _csrfProtection(csrfProtection),
    _eventDispatcher(eventDispatcher) {
}

LoginResult AuthenticationService::login(const LoginRequest& request, Session& session) {
    LoginResult result;
    result.success = false;
    
    // Step 1: Validate CSRF token
    // Requirements: 8.3, 8.5
    if (!_csrfProtection->validateToken(session.getId(), request.csrfToken)) {
        result.errorCode = "csrf_token_mismatch";
        result.errorMessage = "Invalid CSRF token";
        
        // Trigger login failure event
        AuthEventData eventData(AuthEvent::LOGIN_FAILURE);
        eventData.ipAddress = request.ipAddress;
        eventData.metadata["reason"] = "csrf_token_mismatch";
        eventData.metadata["identifier"] = request.identifier;
        _eventDispatcher->dispatch(eventData);
        
        return result;
    }
    
    // Step 2: Check rate limiting
    // Requirements: 9.1, 9.2, 9.3, 9.4
    RateLimitResult rateLimitResult = _rateLimiter->checkLimit(request.ipAddress, request.identifier);
    if (!rateLimitResult.allowed) {
        result.errorCode = "rate_limit_exceeded";
        result.errorMessage = rateLimitResult.errorMessage;
        
        // Trigger login failure event
        AuthEventData eventData(AuthEvent::LOGIN_FAILURE);
        eventData.ipAddress = request.ipAddress;
        eventData.metadata["reason"] = "rate_limit_exceeded";
        eventData.metadata["identifier"] = request.identifier;
        eventData.metadata["backoff_seconds"] = std::to_string(rateLimitResult.backoffSeconds);
        _eventDispatcher->dispatch(eventData);
        
        return result;
    }
    
    // Step 3: Validate credentials
    // Requirements: 3.2, 3.3, 10.1, 10.2
    ValidationResult validationResult = _validator->validate(request.identifier, request.password);
    
    if (!validationResult.success) {
        // Record failed attempt for rate limiting
        // Requirements: 9.1, 9.2
        _rateLimiter->recordFailure(request.ipAddress, request.identifier);
        
        // Return generic error message for security
        // Requirements: 3.6, 12.1, 12.2
        result.errorCode = validationResult.errorCode;
        
        // Use generic message for credential failures, specific for account state issues
        if (validationResult.errorCode == "invalid_credentials") {
            result.errorMessage = "Invalid username or password";
        } else {
            result.errorMessage = validationResult.errorMessage;
        }
        
        // Trigger login failure event
        // Requirements: 11.2
        AuthEventData eventData(AuthEvent::LOGIN_FAILURE);
        eventData.ipAddress = request.ipAddress;
        eventData.metadata["reason"] = validationResult.errorCode;
        eventData.metadata["identifier"] = request.identifier;
        
        // Trigger account locked event if applicable
        // Requirements: 11.4
        if (validationResult.errorCode == "account_locked" && validationResult.identity) {
            AuthEventData lockedEventData(AuthEvent::ACCOUNT_LOCKED, validationResult.identity);
            lockedEventData.ipAddress = request.ipAddress;
            lockedEventData.metadata["locked_until"] = validationResult.identity->getLockedUntil().timestamp().toString();
            _eventDispatcher->dispatch(lockedEventData);
        }
        
        _eventDispatcher->dispatch(eventData);
        
        return result;
    }
    
    // Step 4: Create authenticated session
    // Requirements: 3.4, 4.1
    session.set("user_id", validationResult.identity->getId());
    session.set("username", validationResult.identity->getUsername());
    session.set("authenticated", true);
    
    // Step 5: Generate remember-me token if requested
    // Requirements: 7.1, 7.2, 7.3, 7.4
    if (request.rememberMe) {
        result.rememberMeToken = _tokenRepo->createToken(validationResult.identity->getId());
    }
    
    // Step 6: Reset rate limit counters on success
    // Requirements: 9.5
    _rateLimiter->resetCounters(request.ipAddress, request.identifier);
    
    // Step 7: Trigger login success event
    // Requirements: 11.1
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS, validationResult.identity);
    eventData.ipAddress = request.ipAddress;
    eventData.metadata["remember_me"] = request.rememberMe ? "true" : "false";
    _eventDispatcher->dispatch(eventData);
    
    // Step 8: Return success result
    // Requirements: 3.5
    result.success = true;
    result.identity = validationResult.identity;
    
    return result;
}

void AuthenticationService::logout(Session& session) {
    // Get user identity before clearing session for event
    std::shared_ptr<UserIdentity> identity = authenticateBySession(session);
    
    // Step 1: Get user ID to invalidate remember-me tokens
    int userId = 0;
    if (session.has("user_id")) {
        userId = session.get("user_id").convert<int>();
    }
    
    // Step 2: Remove authentication data from session
    // Requirements: 5.1
    session.set("user_id", Poco::Dynamic::Var());
    session.set("username", Poco::Dynamic::Var());
    session.set("authenticated", Poco::Dynamic::Var());
    
    // Step 3: Invalidate remember-me tokens
    // Requirements: 5.5
    if (userId > 0) {
        _tokenRepo->invalidateUserTokens(userId);
    }
    
    // Step 4: Get old session ID for event
    std::string oldSessionId = session.getId();
    
    // Step 5: Destroy the current session
    // Requirements: 5.2
    session.destroy();
    
    // Step 6: Regenerate session ID to prevent fixation
    // Requirements: 5.3
    session.regenerateId();
    
    // Step 7: Trigger logout event
    // Requirements: 11.3
    if (identity) {
        AuthEventData eventData(AuthEvent::LOGOUT, identity);
        eventData.metadata["old_session_id"] = oldSessionId;
        _eventDispatcher->dispatch(eventData);
    }
}

std::shared_ptr<UserIdentity> AuthenticationService::authenticateBySession(Session& session) {
    // Check if session has authenticated flag
    // Requirements: 4.2, 4.3
    if (!session.has("authenticated") || !session.get("authenticated").convert<bool>()) {
        return nullptr;
    }
    
    // Check if session is expired
    // Requirements: 4.4
    if (session.isExpired()) {
        return nullptr;
    }
    
    // Get user ID from session
    if (!session.has("user_id")) {
        return nullptr;
    }
    
    int userId = session.get("user_id").convert<int>();
    
    // Note: In a full implementation, we would retrieve the full UserIdentity from UserRepository
    // For now, we construct a minimal identity from session data
    if (session.has("username")) {
        std::string username = session.get("username").convert<std::string>();
        std::string email = session.has("email") ? session.get("email").convert<std::string>() : "";
        
        auto identity = std::make_shared<UserIdentity>(userId, username, email);
        return identity;
    }
    
    return nullptr;
}

std::shared_ptr<UserIdentity> AuthenticationService::authenticateByRememberMeToken(const std::string& token) {
    // Verify the remember-me token
    // Requirements: 6.3, 7.5
    auto userIdOpt = _tokenRepo->verifyToken(token);
    
    if (!userIdOpt.has_value()) {
        return nullptr;
    }
    
    int userId = userIdOpt.value();
    
    // Rotate the token for security
    // Requirements: 7.6
    std::string newToken = _tokenRepo->rotateToken(token);
    
    // Trigger remember-me used event
    AuthEventData eventData(AuthEvent::REMEMBER_ME_USED);
    eventData.metadata["user_id"] = std::to_string(userId);
    eventData.metadata["new_token_generated"] = "true";
    _eventDispatcher->dispatch(eventData);
    
    // Note: In a full implementation, we would retrieve the full UserIdentity from UserRepository
    // For now, we return a minimal identity
    // The caller should store the new token in a cookie
    auto identity = std::make_shared<UserIdentity>(userId, "", "");
    return identity;
}

void AuthenticationService::invalidateUserSessions(int userId) {
    // Requirements: 4.5, 10.3
    
    // Step 1: Invalidate all active sessions for this user
    // This ensures that existing sessions cannot be used after account state changes
    _sessionMgr->invalidateUserSessions(userId);
    
    // Step 2: Invalidate remember-me tokens to prevent token-based re-authentication
    _tokenRepo->invalidateUserTokens(userId);
}
