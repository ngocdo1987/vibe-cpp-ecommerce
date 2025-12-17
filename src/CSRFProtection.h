#ifndef CSRFPROTECTION_H
#define CSRFPROTECTION_H

#include <string>
#include <map>
#include <mutex>
#include <memory>

// Forward declaration to avoid circular dependency
class SessionManager;

namespace PocoWebFramework {

/**
 * CSRFProtection provides protection against Cross-Site Request Forgery (CSRF) attacks
 * by generating and validating unique tokens for each session.
 * 
 * Supports two storage modes:
 * 1. Internal storage (default) - stores tokens in internal map
 * 2. Session storage - stores tokens directly in SessionManager
 */
class CSRFProtection {
public:
    /**
     * Default constructor - uses internal storage.
     */
    CSRFProtection() = default;
    
    /**
     * Constructor with SessionManager - uses session storage.
     * 
     * @param sessionManager The session manager to use for token storage
     * @param sessionKey The key name to use for storing tokens in session (default: "csrf_token")
     */
    explicit CSRFProtection(std::shared_ptr<SessionManager> sessionManager, 
                           const std::string& sessionKey = "csrf_token");
    
    ~CSRFProtection() = default;
    
    /**
     * Generate a unique CSRF token for a session.
     * Uses secure random values to create unpredictable tokens.
     * Each call generates a new unique token per session.
     * 
     * Requirements: 8.1, 8.2
     * 
     * @param sessionId The session identifier
     * @return A unique CSRF token string
     */
    std::string generateToken(const std::string& sessionId);
    
    /**
     * Validate a CSRF token against the stored token for a session.
     * Uses constant-time comparison to prevent timing attacks.
     * 
     * Requirements: 8.3, 8.5
     * 
     * @param sessionId The session identifier
     * @param token The token to validate
     * @return true if the token is valid, false otherwise
     */
    bool validateToken(const std::string& sessionId, const std::string& token);
    
    /**
     * Get the stored token for a session.
     * 
     * @param sessionId The session identifier
     * @return The stored token, or empty string if no token exists
     */
    std::string getToken(const std::string& sessionId) const;
    
    /**
     * Remove the token for a session (e.g., when session is destroyed).
     * 
     * @param sessionId The session identifier
     */
    void removeToken(const std::string& sessionId);
    
    /**
     * Set the session key name for storing tokens.
     * Only applicable when using session storage mode.
     * 
     * @param sessionKey The key name to use
     */
    void setSessionKey(const std::string& sessionKey);
    
    /**
     * Get the current session key name.
     * 
     * @return The session key name
     */
    std::string getSessionKey() const;
    
private:
    /**
     * Generate a secure random token string.
     * 
     * @return A cryptographically secure random token
     */
    std::string generateSecureToken() const;
    
    /**
     * Perform constant-time string comparison to prevent timing attacks.
     * 
     * @param a First string
     * @param b Second string
     * @return true if strings are equal, false otherwise
     */
    bool constantTimeCompare(const std::string& a, const std::string& b) const;
    
    // Storage for session tokens (sessionId -> token) - used in internal storage mode
    mutable std::map<std::string, std::string> _tokens;
    
    // Mutex for thread-safe token storage access
    mutable std::mutex _mutex;
    
    // Optional SessionManager for session-based storage
    std::shared_ptr<SessionManager> _sessionManager;
    
    // Key name for storing tokens in session
    std::string _sessionKey;
};

} // namespace PocoWebFramework

#endif // CSRFPROTECTION_H
