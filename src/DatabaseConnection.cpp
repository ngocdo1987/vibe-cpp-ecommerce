#include "DatabaseConnection.h"
#include <Poco/Data/RecordSet.h>
#include <Poco/Data/Row.h>
#include <Poco/Data/Column.h>
#include <stdexcept>

DatabaseConnection::DatabaseConnection(const std::string& connector,
                                     const std::string& connectionString,
                                     int minSessions,
                                     int maxSessions,
                                     int idleTime)
    : _connector(connector), _connectionString(connectionString) {
    
    try {
        // Create the session pool with the specified parameters
        _pool = std::make_unique<Poco::Data::SessionPool>(
            connector,
            connectionString,
            minSessions,
            maxSessions,
            idleTime
        );
    } catch (const Poco::Exception& e) {
        throw std::runtime_error("Failed to create database connection pool: " + e.displayText());
    }
}

DatabaseConnection::~DatabaseConnection() {
    // SessionPool destructor will handle cleanup
}

int DatabaseConnection::execute(const std::string& sql) {
    try {
        Poco::Data::Session session = _pool->get();
        Poco::Data::Statement statement(session);
        statement << sql;
        return statement.execute();
    } catch (const Poco::Exception& e) {
        throw std::runtime_error("Failed to execute SQL: " + e.displayText());
    }
}

int DatabaseConnection::execute(const std::string& sql, 
                                const std::vector<Poco::Dynamic::Var>& params) {
    try {
        Poco::Data::Session session = _pool->get();
        Poco::Data::Statement statement(session);
        statement << sql;
        
        // Bind parameters
        for (const auto& param : params) {
            statement, Poco::Data::Keywords::use(param);
        }
        
        return statement.execute();
    } catch (const Poco::Exception& e) {
        throw std::runtime_error("Failed to execute parameterized SQL: " + e.displayText());
    }
}

std::vector<std::map<std::string, Poco::Dynamic::Var>> 
DatabaseConnection::query(const std::string& sql) {
    try {
        Poco::Data::Session session = _pool->get();
        Poco::Data::Statement statement(session);
        statement << sql;
        statement.execute();
        
        Poco::Data::RecordSet recordSet(statement);
        
        std::vector<std::map<std::string, Poco::Dynamic::Var>> results;
        
        // Iterate through all rows
        bool more = recordSet.moveFirst();
        while (more) {
            std::map<std::string, Poco::Dynamic::Var> row;
            
            // Get column count
            size_t columnCount = recordSet.columnCount();
            
            // Extract each column value
            for (size_t i = 0; i < columnCount; ++i) {
                std::string columnName = recordSet.columnName(i);
                Poco::Dynamic::Var value = recordSet[i];
                row[columnName] = value;
            }
            
            results.push_back(row);
            more = recordSet.moveNext();
        }
        
        return results;
    } catch (const Poco::Exception& e) {
        throw std::runtime_error("Failed to execute query: " + e.displayText());
    }
}

std::vector<std::map<std::string, Poco::Dynamic::Var>> 
DatabaseConnection::query(const std::string& sql,
                         const std::vector<Poco::Dynamic::Var>& params) {
    try {
        Poco::Data::Session session = _pool->get();
        Poco::Data::Statement statement(session);
        statement << sql;
        
        // Bind parameters
        for (const auto& param : params) {
            statement, Poco::Data::Keywords::use(param);
        }
        
        statement.execute();
        
        Poco::Data::RecordSet recordSet(statement);
        
        std::vector<std::map<std::string, Poco::Dynamic::Var>> results;
        
        // Iterate through all rows
        bool more = recordSet.moveFirst();
        while (more) {
            std::map<std::string, Poco::Dynamic::Var> row;
            
            // Get column count
            size_t columnCount = recordSet.columnCount();
            
            // Extract each column value
            for (size_t i = 0; i < columnCount; ++i) {
                std::string columnName = recordSet.columnName(i);
                Poco::Dynamic::Var value = recordSet[i];
                row[columnName] = value;
            }
            
            results.push_back(row);
            more = recordSet.moveNext();
        }
        
        return results;
    } catch (const Poco::Exception& e) {
        throw std::runtime_error("Failed to execute parameterized query: " + e.displayText());
    }
}

Poco::Data::Session DatabaseConnection::getSession() {
    try {
        return _pool->get();
    } catch (const Poco::Exception& e) {
        throw std::runtime_error("Failed to get session from pool: " + e.displayText());
    }
}

bool DatabaseConnection::isConnected() const {
    return _pool != nullptr;
}
