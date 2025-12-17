#ifndef SESSIONSTORAGE_H
#define SESSIONSTORAGE_H

#include <string>
#include <memory>

/**
 * Abstract base class for session storage backends.
 * Defines the interface for persisting and retrieving session data.
 */
class SessionStorage {
public:
    virtual ~SessionStorage() = default;
    
    /**
     * Save session data to storage.
     * @param id The unique session identifier
     * @param data The serialized session data to store
     */
    virtual void save(const std::string& id, const std::string& data) = 0;
    
    /**
     * Load session data from storage.
     * @param id The unique session identifier
     * @return The serialized session data, or empty string if not found
     */
    virtual std::string load(const std::string& id) = 0;
    
    /**
     * Remove session data from storage.
     * @param id The unique session identifier
     */
    virtual void remove(const std::string& id) = 0;
};

#endif // SESSIONSTORAGE_H
