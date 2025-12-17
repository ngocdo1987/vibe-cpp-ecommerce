#ifndef SESSIONMANAGER_H
#define SESSIONMANAGER_H

#include "SessionStorage.h"
#include <string>
#include <memory>
#include <map>
#include <vector>
#include <mutex>
#include <chrono>
#include <Poco/Dynamic/Var.h>

/**
 * Manages user sessions with unique ID generation, data storage, and expiration.
 * Provides thread-safe session operations with pluggable storage backends.
 */
class SessionManager {
public:
    /**
     * Constructor.
     * @param storage The session storage backend to use for persistence
     * @param timeout Session timeout in seconds (default: 3600 = 1 hour)
     */
    explicit SessionManager(std::shared_ptr<SessionStorage> storage, int timeout = 3600);
    
    /**
     * Start a new session with a unique identifier.
     * @return The generated unique session ID
     */
    std::string start();
    
    /**
     * Destroy a session and remove all its data.
     * @param sessionId The session identifier to destroy
     */
    void destroy(const std::string& sessionId);
    
    /**
     * Set a value in the session.
     * @param sessionId The session identifier
     * @param key The data key
     * @param value The value to store
     */
    void set(const std::string& sessionId, const std::string& key, 
             const Poco::Dynamic::Var& value);
    
    /**
     * Get a value from the session.
     * @param sessionId The session identifier
     * @param key The data key
     * @return The stored value, or empty Var if not found
     */
    Poco::Dynamic::Var get(const std::string& sessionId, const std::string& key);
    
    /**
     * Check if a key exists in the session.
     * @param sessionId The session identifier
     * @param key The data key
     * @return true if the key exists, false otherwise
     */
    bool has(const std::string& sessionId, const std::string& key);
    
    /**
     * Check if a session is expired based on timeout.
     * @param sessionId The session identifier
     * @return true if the session is expired, false otherwise
     */
    bool isExpired(const std::string& sessionId);
    
    /**
     * Clean up expired sessions.
     * Removes all sessions that have exceeded the timeout.
     */
    void cleanupExpired();
    
    /**
     * Set the session timeout.
     * @param timeout Timeout in seconds
     */
    void setTimeout(int timeout);
    
    /**
     * Get the session timeout.
     * @return Timeout in seconds
     */
    int getTimeout() const;
    
    /**
     * Invalidate all sessions for a specific user.
     * This method iterates through all active sessions and destroys
     * those belonging to the specified user ID.
     * 
     * @param userId The user ID whose sessions should be invalidated
     * 
     * Requirements: 4.5, 10.3
     */
    void invalidateUserSessions(int userId);
    
    /**
     * Get all active session IDs.
     * Returns a list of all session IDs that are currently tracked.
     * 
     * @return Vector of session IDs
     */
    std::vector<std::string> getAllSessionIds();
    
private:
    /**
     * Generate a unique session identifier.
     * Uses UUID v4 format for uniqueness.
     * @return A unique session ID string
     */
    std::string generateSessionId();
    
    /**
     * Load session data from storage.
     * @param sessionId The session identifier
     * @return Map of session data
     */
    std::map<std::string, Poco::Dynamic::Var> loadSessionData(const std::string& sessionId);
    
    /**
     * Save session data to storage.
     * @param sessionId The session identifier
     * @param data The session data to save
     */
    void saveSessionData(const std::string& sessionId, 
                        const std::map<std::string, Poco::Dynamic::Var>& data);
    
    /**
     * Serialize session data to string format.
     * @param data The session data map
     * @return Serialized string representation
     */
    std::string serializeData(const std::map<std::string, Poco::Dynamic::Var>& data);
    
    /**
     * Deserialize session data from string format.
     * @param serialized The serialized string
     * @return Map of session data
     */
    std::map<std::string, Poco::Dynamic::Var> deserializeData(const std::string& serialized);
    
    /**
     * Update the last activity timestamp for a session.
     * @param sessionId The session identifier
     */
    void updateLastActivity(const std::string& sessionId);
    
    /**
     * Get the last activity timestamp for a session.
     * @param sessionId The session identifier
     * @return The last activity time point
     */
    std::chrono::system_clock::time_point getLastActivity(const std::string& sessionId);
    
    std::shared_ptr<SessionStorage> _storage;
    int _timeout; // in seconds
    std::mutex _mutex;
    
    // Track last activity times for expiration checking
    std::map<std::string, std::chrono::system_clock::time_point> _lastActivity;
};

#endif // SESSIONMANAGER_H
