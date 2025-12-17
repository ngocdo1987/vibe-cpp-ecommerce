#ifndef QUERYBUILDER_H
#define QUERYBUILDER_H

#include "DatabaseConnection.h"
#include <Poco/Dynamic/Var.h>
#include <Poco/JSON/Object.h>
#include <string>
#include <vector>
#include <map>
#include <memory>

/**
 * QueryBuilder class
 * 
 * Provides a fluent interface for constructing SQL queries programmatically.
 * Generates parameterized SQL statements to prevent SQL injection.
 * Supports SELECT, INSERT, UPDATE, DELETE operations with WHERE conditions,
 * ORDER BY, LIMIT, and OFFSET clauses.
 */
class QueryBuilder {
public:
    /**
     * Constructor
     * 
     * @param db Shared pointer to DatabaseConnection
     */
    explicit QueryBuilder(std::shared_ptr<DatabaseConnection> db);
    
    /**
     * Set the table name for the query
     * 
     * @param tableName Name of the database table
     * @return Reference to this QueryBuilder for method chaining
     */
    QueryBuilder& table(const std::string& tableName);
    
    /**
     * Set the columns to select
     * 
     * @param columns Vector of column names (default: {"*"})
     * @return Reference to this QueryBuilder for method chaining
     */
    QueryBuilder& select(const std::vector<std::string>& columns = {"*"});
    
    /**
     * Add a WHERE condition
     * 
     * @param column Column name
     * @param op Comparison operator (=, !=, <, >, <=, >=, LIKE, etc.)
     * @param value Value to compare against
     * @return Reference to this QueryBuilder for method chaining
     */
    QueryBuilder& where(const std::string& column, const std::string& op, 
                       const Poco::Dynamic::Var& value);
    
    /**
     * Set ORDER BY clause
     * 
     * @param column Column name to order by
     * @param direction Sort direction ("ASC" or "DESC", default: "ASC")
     * @return Reference to this QueryBuilder for method chaining
     */
    QueryBuilder& orderBy(const std::string& column, const std::string& direction = "ASC");
    
    /**
     * Set LIMIT clause
     * 
     * @param count Maximum number of rows to return
     * @return Reference to this QueryBuilder for method chaining
     */
    QueryBuilder& limit(int count);
    
    /**
     * Set OFFSET clause
     * 
     * @param count Number of rows to skip
     * @return Reference to this QueryBuilder for method chaining
     */
    QueryBuilder& offset(int count);
    
    /**
     * Execute SELECT query and return all matching rows
     * 
     * @return Vector of result rows as maps (column name -> value)
     */
    std::vector<std::map<std::string, Poco::Dynamic::Var>> get();
    
    /**
     * Execute SELECT query and return first matching row
     * 
     * @return First result row as map (column name -> value), empty map if no results
     */
    std::map<std::string, Poco::Dynamic::Var> first();
    
    /**
     * Insert a new row into the table
     * 
     * @param data Map of column names to values
     * @return Number of rows affected (typically 1)
     */
    int insert(const std::map<std::string, Poco::Dynamic::Var>& data);
    
    /**
     * Update rows matching the WHERE conditions
     * 
     * @param data Map of column names to new values
     * @return Number of rows affected
     */
    int update(const std::map<std::string, Poco::Dynamic::Var>& data);
    
    /**
     * Delete rows matching the WHERE conditions
     * 
     * @return Number of rows affected
     */
    int remove();
    
    /**
     * Build the SQL query string with parameter placeholders
     * 
     * @return SQL query string
     */
    std::string buildSQL() const;
    
    /**
     * Get the parameter values for the current query
     * 
     * @return Vector of parameter values
     */
    std::vector<Poco::Dynamic::Var> getParams() const;
    
private:
    /**
     * Reset the query builder state
     */
    void reset();
    
    /**
     * Build SELECT SQL statement
     */
    std::string buildSelectSQL() const;
    
    /**
     * Build INSERT SQL statement
     */
    std::string buildInsertSQL(const std::map<std::string, Poco::Dynamic::Var>& data) const;
    
    /**
     * Build UPDATE SQL statement
     */
    std::string buildUpdateSQL(const std::map<std::string, Poco::Dynamic::Var>& data) const;
    
    /**
     * Build DELETE SQL statement
     */
    std::string buildDeleteSQL() const;
    
    /**
     * Build WHERE clause
     */
    std::string buildWhereClause() const;
    
    std::shared_ptr<DatabaseConnection> _db;
    std::string _table;
    std::vector<std::string> _selectColumns;
    
    struct WhereClause {
        std::string column;
        std::string op;
        Poco::Dynamic::Var value;
    };
    
    std::vector<WhereClause> _whereClauses;
    std::string _orderColumn;
    std::string _orderDirection;
    int _limitCount;
    int _offsetCount;
    
    // Parameter values for parameterized queries
    mutable std::vector<Poco::Dynamic::Var> _params;
};

#endif // QUERYBUILDER_H
