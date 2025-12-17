#ifndef SESSION_H
#define SESSION_H

#include <string>
#include <memory>
#include "SessionManager.h"
#include <Poco/Dynamic/Var.h>

/**
 * Session class
 * 
 * Wrapper around SessionManager that provides a convenient interface
 * for working with a specific session. This class encapsulates the
 * session ID and provides methods to get/set session data.
 */
class Session {
public:
    /**
     * Constructor
     * 
     * @param sessionId The session identifier
     * @param sessionMgr Shared pointer to SessionManager
     */
    Session(const std::string& sessionId, std::shared_ptr<SessionManager> sessionMgr)
        : _sessionId(sessionId), _sessionMgr(sessionMgr) {}
    
    /**
     * Get the session ID
     * 
     * @return The session identifier
     */
    std::string getId() const { return _sessionId; }
    
    /**
     * Set a value in the session
     * 
     * @param key The data key
     * @param value The value to store
     */
    void set(const std::string& key, const Poco::Dynamic::Var& value) {
        _sessionMgr->set(_sessionId, key, value);
    }
    
    /**
     * Get a value from the session
     * 
     * @param key The data key
     * @return The stored value, or empty Var if not found
     */
    Poco::Dynamic::Var get(const std::string& key) {
        return _sessionMgr->get(_sessionId, key);
    }
    
    /**
     * Check if a key exists in the session
     * 
     * @param key The data key
     * @return true if the key exists, false otherwise
     */
    bool has(const std::string& key) {
        return _sessionMgr->has(_sessionId, key);
    }
    
    /**
     * Destroy this session
     */
    void destroy() {
        _sessionMgr->destroy(_sessionId);
    }
    
    /**
     * Check if this session is expired
     * 
     * @return true if the session is expired, false otherwise
     */
    bool isExpired() {
        return _sessionMgr->isExpired(_sessionId);
    }
    
    /**
     * Regenerate the session ID (for security after privilege changes)
     * 
     * @return New session ID
     */
    std::string regenerateId() {
        // Create a new session
        std::string newId = _sessionMgr->start();
        
        // Note: In a full implementation, we would copy data from old session to new
        // For now, we just return the new ID and the caller should handle data migration
        
        _sessionId = newId;
        return newId;
    }
    
private:
    std::string _sessionId;
    std::shared_ptr<SessionManager> _sessionMgr;
};

#endif // SESSION_H
