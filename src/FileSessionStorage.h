#ifndef FILESESSIONSTORAGE_H
#define FILESESSIONSTORAGE_H

#include "SessionStorage.h"
#include <string>
#include <mutex>

/**
 * File-based session storage implementation.
 * Stores session data as individual files in a configured directory.
 * Thread-safe for concurrent access.
 */
class FileSessionStorage : public SessionStorage {
public:
    /**
     * Constructor.
     * @param storagePath Directory path where session files will be stored
     */
    explicit FileSessionStorage(const std::string& storagePath);
    
    /**
     * Save session data to a file.
     * @param id The unique session identifier
     * @param data The serialized session data to store
     */
    void save(const std::string& id, const std::string& data) override;
    
    /**
     * Load session data from a file.
     * @param id The unique session identifier
     * @return The serialized session data, or empty string if file not found
     */
    std::string load(const std::string& id) override;
    
    /**
     * Remove session file from storage.
     * @param id The unique session identifier
     */
    void remove(const std::string& id) override;
    
private:
    /**
     * Get the full file path for a session ID.
     * @param id The session identifier
     * @return Full path to the session file
     */
    std::string getFilePath(const std::string& id) const;
    
    /**
     * Ensure the storage directory exists.
     */
    void ensureDirectoryExists();
    
    std::string _storagePath;
    std::mutex _mutex;
};

#endif // FILESESSIONSTORAGE_H
