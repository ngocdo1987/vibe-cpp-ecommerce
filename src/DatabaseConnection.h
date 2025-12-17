#ifndef DATABASECONNECTION_H
#define DATABASECONNECTION_H

#include <Poco/Data/Session.h>
#include <Poco/Data/SessionPool.h>
#include <Poco/Data/Statement.h>
#include <Poco/Dynamic/Var.h>
#include <string>
#include <memory>
#include <vector>
#include <map>

/**
 * DatabaseConnection class
 * 
 * Wraps Poco::Data::Session for database connectivity with connection pooling.
 * Provides a simplified interface for executing SQL statements and managing
 * database connections efficiently.
 */
class DatabaseConnection {
public:
    /**
     * Constructor
     * 
     * @param connector Database connector string (e.g., "SQLite", "MySQL", "PostgreSQL")
     * @param connectionString Connection string with database credentials and settings
     * @param minSessions Minimum number of sessions in the pool (default: 1)
     * @param maxSessions Maximum number of sessions in the pool (default: 10)
     * @param idleTime Idle time in seconds before a session is closed (default: 60)
     */
    DatabaseConnection(const std::string& connector,
                      const std::string& connectionString,
                      int minSessions = 1,
                      int maxSessions = 10,
                      int idleTime = 60);
    
    /**
     * Destructor
     */
    ~DatabaseConnection();
    
    /**
     * Execute a SQL statement without returning results
     * 
     * @param sql SQL statement to execute
     * @return Number of rows affected
     */
    int execute(const std::string& sql);
    
    /**
     * Execute a parameterized SQL statement without returning results
     * 
     * @param sql SQL statement with placeholders (?)
     * @param params Vector of parameter values
     * @return Number of rows affected
     */
    int execute(const std::string& sql, const std::vector<Poco::Dynamic::Var>& params);
    
    /**
     * Execute a SQL query and return results
     * 
     * @param sql SQL query to execute
     * @return Vector of result rows as maps (column name -> value)
     */
    std::vector<std::map<std::string, Poco::Dynamic::Var>> query(const std::string& sql);
    
    /**
     * Execute a parameterized SQL query and return results
     * 
     * @param sql SQL query with placeholders (?)
     * @param params Vector of parameter values
     * @return Vector of result rows as maps (column name -> value)
     */
    std::vector<std::map<std::string, Poco::Dynamic::Var>> query(
        const std::string& sql,
        const std::vector<Poco::Dynamic::Var>& params);
    
    /**
     * Get a session from the connection pool
     * 
     * @return Poco::Data::Session object
     */
    Poco::Data::Session getSession();
    
    /**
     * Check if the connection pool is active
     * 
     * @return true if pool is active, false otherwise
     */
    bool isConnected() const;
    
private:
    std::unique_ptr<Poco::Data::SessionPool> _pool;
    std::string _connector;
    std::string _connectionString;
};

#endif // DATABASECONNECTION_H
