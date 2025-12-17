#include "DatabaseSessionStorage.h"
#include <Poco/Data/Session.h>
#include <Poco/Data/Statement.h>
#include <Poco/Data/RecordSet.h>
#include <Poco/DateTime.h>
#include <Poco/DateTimeFormatter.h>
#include <stdexcept>

using namespace Poco::Data;
using Poco::Data::Keywords::into;
using Poco::Data::Keywords::use;
using Poco::Data::Keywords::now;

DatabaseSessionStorage::DatabaseSessionStorage(
    std::shared_ptr<Poco::Data::Session> dbSession,
    const std::string& tableName)
    : _dbSession(dbSession), _tableName(tableName) {
}

void DatabaseSessionStorage::save(const std::string& id, const std::string& data) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    if (!_dbSession) {
        throw std::runtime_error("Database session is null");
    }
    
    try {
        // Get current timestamp
        Poco::DateTime now;
        std::string timestamp = Poco::DateTimeFormatter::format(now, "%Y-%m-%d %H:%M:%S");
        
        // Try to update existing session first
        Statement update(*_dbSession);
        update << "UPDATE " << _tableName 
               << " SET data = ?, last_activity = ? WHERE id = ?",
               use(data),
               use(timestamp),
               use(id);
        
        size_t rowsAffected = update.execute();
        
        // If no rows were updated, insert new session
        if (rowsAffected == 0) {
            Statement insert(*_dbSession);
            insert << "INSERT INTO " << _tableName 
                   << " (id, data, last_activity) VALUES (?, ?, ?)",
                   use(id),
                   use(data),
                   use(timestamp);
            insert.execute();
        }
    } catch (const Poco::Exception& e) {
        throw std::runtime_error("Failed to save session to database: " + e.displayText());
    }
}

std::string DatabaseSessionStorage::load(const std::string& id) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    if (!_dbSession) {
        throw std::runtime_error("Database session is null");
    }
    
    try {
        std::string data;
        
        Statement select(*_dbSession);
        select << "SELECT data FROM " << _tableName << " WHERE id = ?",
               into(data),
               use(id);
        
        size_t rows = select.execute();
        
        if (rows == 0) {
            return "";
        }
        
        return data;
    } catch (const Poco::Exception& e) {
        throw std::runtime_error("Failed to load session from database: " + e.displayText());
    }
}

void DatabaseSessionStorage::remove(const std::string& id) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    if (!_dbSession) {
        throw std::runtime_error("Database session is null");
    }
    
    try {
        Statement deleteStmt(*_dbSession);
        deleteStmt << "DELETE FROM " << _tableName << " WHERE id = ?",
                   use(id);
        deleteStmt.execute();
    } catch (const Poco::Exception& e) {
        throw std::runtime_error("Failed to remove session from database: " + e.displayText());
    }
}

void DatabaseSessionStorage::initializeTable() {
    if (!_dbSession) {
        throw std::runtime_error("Database session is null");
    }
    
    try {
        // Create table if it doesn't exist
        // Using SQLite-compatible syntax (works with most databases)
        std::string createTableSQL = 
            "CREATE TABLE IF NOT EXISTS " + _tableName + " ("
            "id VARCHAR(255) PRIMARY KEY, "
            "data TEXT, "
            "last_activity TIMESTAMP"
            ")";
        
        Statement create(*_dbSession);
        create << createTableSQL;
        create.execute();
        
        // Create index on last_activity for efficient cleanup queries
        std::string createIndexSQL = 
            "CREATE INDEX IF NOT EXISTS idx_" + _tableName + "_last_activity "
            "ON " + _tableName + " (last_activity)";
        
        Statement createIndex(*_dbSession);
        createIndex << createIndexSQL;
        createIndex.execute();
    } catch (const Poco::Exception& e) {
        throw std::runtime_error("Failed to initialize sessions table: " + e.displayText());
    }
}
