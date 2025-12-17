#ifndef DATABASESESSIONSTORAGE_H
#define DATABASESESSIONSTORAGE_H

#include "SessionStorage.h"
#include <string>
#include <memory>
#include <mutex>

// Forward declarations
namespace Poco {
    namespace Data {
        class Session;
    }
}

/**
 * Database-based session storage implementation.
 * Stores session data in a database table.
 * Thread-safe for concurrent access.
 */
class DatabaseSessionStorage : public SessionStorage {
public:
    /**
     * Constructor.
     * @param dbSession Poco database session for executing queries
     * @param tableName Name of the table to store sessions (default: "sessions")
     */
    explicit DatabaseSessionStorage(std::shared_ptr<Poco::Data::Session> dbSession,
                                   const std::string& tableName = "sessions");
    
    /**
     * Save session data to the database.
     * @param id The unique session identifier
     * @param data The serialized session data to store
     */
    void save(const std::string& id, const std::string& data) override;
    
    /**
     * Load session data from the database.
     * @param id The unique session identifier
     * @return The serialized session data, or empty string if not found
     */
    std::string load(const std::string& id) override;
    
    /**
     * Remove session data from the database.
     * @param id The unique session identifier
     */
    void remove(const std::string& id) override;
    
    /**
     * Initialize the sessions table if it doesn't exist.
     * Creates a table with columns: id (VARCHAR PRIMARY KEY), data (TEXT), last_activity (TIMESTAMP)
     */
    void initializeTable();
    
private:
    std::shared_ptr<Poco::Data::Session> _dbSession;
    std::string _tableName;
    std::mutex _mutex;
};

#endif // DATABASESESSIONSTORAGE_H
