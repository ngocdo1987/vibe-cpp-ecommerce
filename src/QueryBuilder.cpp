#include "QueryBuilder.h"
#include <sstream>
#include <stdexcept>
#include <algorithm>

QueryBuilder::QueryBuilder(std::shared_ptr<DatabaseConnection> db)
    : _db(db), _limitCount(-1), _offsetCount(0) {
    if (!db) {
        throw std::invalid_argument("DatabaseConnection cannot be null");
    }
}

QueryBuilder& QueryBuilder::table(const std::string& tableName) {
    if (tableName.empty()) {
        throw std::invalid_argument("Table name cannot be empty");
    }
    _table = tableName;
    return *this;
}

QueryBuilder& QueryBuilder::select(const std::vector<std::string>& columns) {
    if (columns.empty()) {
        throw std::invalid_argument("Select columns cannot be empty");
    }
    _selectColumns = columns;
    return *this;
}

QueryBuilder& QueryBuilder::where(const std::string& column, const std::string& op, 
                                 const Poco::Dynamic::Var& value) {
    if (column.empty()) {
        throw std::invalid_argument("Column name cannot be empty");
    }
    if (op.empty()) {
        throw std::invalid_argument("Operator cannot be empty");
    }
    
    WhereClause clause;
    clause.column = column;
    clause.op = op;
    clause.value = value;
    _whereClauses.push_back(clause);
    
    return *this;
}

QueryBuilder& QueryBuilder::orderBy(const std::string& column, const std::string& direction) {
    if (column.empty()) {
        throw std::invalid_argument("Order by column cannot be empty");
    }
    
    std::string upperDirection = direction;
    std::transform(upperDirection.begin(), upperDirection.end(), 
                  upperDirection.begin(), ::toupper);
    
    if (upperDirection != "ASC" && upperDirection != "DESC") {
        throw std::invalid_argument("Order direction must be ASC or DESC");
    }
    
    _orderColumn = column;
    _orderDirection = upperDirection;
    
    return *this;
}

QueryBuilder& QueryBuilder::limit(int count) {
    if (count < 0) {
        throw std::invalid_argument("Limit count cannot be negative");
    }
    _limitCount = count;
    return *this;
}

QueryBuilder& QueryBuilder::offset(int count) {
    if (count < 0) {
        throw std::invalid_argument("Offset count cannot be negative");
    }
    _offsetCount = count;
    return *this;
}

std::vector<std::map<std::string, Poco::Dynamic::Var>> QueryBuilder::get() {
    std::string sql = buildSelectSQL();
    std::vector<Poco::Dynamic::Var> params = getParams();
    
    std::vector<std::map<std::string, Poco::Dynamic::Var>> results;
    
    if (params.empty()) {
        results = _db->query(sql);
    } else {
        results = _db->query(sql, params);
    }
    
    reset();
    return results;
}

std::map<std::string, Poco::Dynamic::Var> QueryBuilder::first() {
    // Temporarily set limit to 1
    int originalLimit = _limitCount;
    _limitCount = 1;
    
    std::string sql = buildSelectSQL();
    std::vector<Poco::Dynamic::Var> params = getParams();
    
    // Restore original limit
    _limitCount = originalLimit;
    
    std::vector<std::map<std::string, Poco::Dynamic::Var>> results;
    
    if (params.empty()) {
        results = _db->query(sql);
    } else {
        results = _db->query(sql, params);
    }
    
    reset();
    
    if (results.empty()) {
        return std::map<std::string, Poco::Dynamic::Var>();
    }
    
    return results[0];
}

int QueryBuilder::insert(const std::map<std::string, Poco::Dynamic::Var>& data) {
    if (data.empty()) {
        throw std::invalid_argument("Insert data cannot be empty");
    }
    
    std::string sql = buildInsertSQL(data);
    
    // Build parameter list from data values
    std::vector<Poco::Dynamic::Var> params;
    for (const auto& pair : data) {
        params.push_back(pair.second);
    }
    
    int result = _db->execute(sql, params);
    reset();
    return result;
}

int QueryBuilder::update(const std::map<std::string, Poco::Dynamic::Var>& data) {
    if (data.empty()) {
        throw std::invalid_argument("Update data cannot be empty");
    }
    
    std::string sql = buildUpdateSQL(data);
    
    // Build parameter list: first the update values, then the where values
    std::vector<Poco::Dynamic::Var> params;
    for (const auto& pair : data) {
        params.push_back(pair.second);
    }
    
    // Add WHERE clause parameters
    for (const auto& clause : _whereClauses) {
        params.push_back(clause.value);
    }
    
    int result = _db->execute(sql, params);
    reset();
    return result;
}

int QueryBuilder::remove() {
    std::string sql = buildDeleteSQL();
    std::vector<Poco::Dynamic::Var> params = getParams();
    
    int result;
    if (params.empty()) {
        result = _db->execute(sql);
    } else {
        result = _db->execute(sql, params);
    }
    
    reset();
    return result;
}

std::string QueryBuilder::buildSQL() const {
    return buildSelectSQL();
}

std::vector<Poco::Dynamic::Var> QueryBuilder::getParams() const {
    _params.clear();
    
    // Add WHERE clause parameters
    for (const auto& clause : _whereClauses) {
        _params.push_back(clause.value);
    }
    
    return _params;
}

void QueryBuilder::reset() {
    _table.clear();
    _selectColumns.clear();
    _whereClauses.clear();
    _orderColumn.clear();
    _orderDirection.clear();
    _limitCount = -1;
    _offsetCount = 0;
    _params.clear();
}

std::string QueryBuilder::buildSelectSQL() const {
    if (_table.empty()) {
        throw std::runtime_error("Table name must be set before building query");
    }
    
    std::ostringstream sql;
    sql << "SELECT ";
    
    // Add columns
    if (_selectColumns.empty()) {
        sql << "*";
    } else {
        for (size_t i = 0; i < _selectColumns.size(); ++i) {
            if (i > 0) sql << ", ";
            sql << _selectColumns[i];
        }
    }
    
    sql << " FROM " << _table;
    
    // Add WHERE clause
    if (!_whereClauses.empty()) {
        sql << buildWhereClause();
    }
    
    // Add ORDER BY
    if (!_orderColumn.empty()) {
        sql << " ORDER BY " << _orderColumn << " " << _orderDirection;
    }
    
    // Add LIMIT
    if (_limitCount >= 0) {
        sql << " LIMIT " << _limitCount;
    }
    
    // Add OFFSET
    if (_offsetCount > 0) {
        sql << " OFFSET " << _offsetCount;
    }
    
    return sql.str();
}

std::string QueryBuilder::buildInsertSQL(const std::map<std::string, Poco::Dynamic::Var>& data) const {
    if (_table.empty()) {
        throw std::runtime_error("Table name must be set before building query");
    }
    
    std::ostringstream sql;
    sql << "INSERT INTO " << _table << " (";
    
    // Add column names
    size_t i = 0;
    for (const auto& pair : data) {
        if (i > 0) sql << ", ";
        sql << pair.first;
        ++i;
    }
    
    sql << ") VALUES (";
    
    // Add parameter placeholders
    for (size_t j = 0; j < data.size(); ++j) {
        if (j > 0) sql << ", ";
        sql << "?";
    }
    
    sql << ")";
    
    return sql.str();
}

std::string QueryBuilder::buildUpdateSQL(const std::map<std::string, Poco::Dynamic::Var>& data) const {
    if (_table.empty()) {
        throw std::runtime_error("Table name must be set before building query");
    }
    
    std::ostringstream sql;
    sql << "UPDATE " << _table << " SET ";
    
    // Add column = ? pairs
    size_t i = 0;
    for (const auto& pair : data) {
        if (i > 0) sql << ", ";
        sql << pair.first << " = ?";
        ++i;
    }
    
    // Add WHERE clause
    if (!_whereClauses.empty()) {
        sql << buildWhereClause();
    }
    
    return sql.str();
}

std::string QueryBuilder::buildDeleteSQL() const {
    if (_table.empty()) {
        throw std::runtime_error("Table name must be set before building query");
    }
    
    std::ostringstream sql;
    sql << "DELETE FROM " << _table;
    
    // Add WHERE clause
    if (!_whereClauses.empty()) {
        sql << buildWhereClause();
    }
    
    return sql.str();
}

std::string QueryBuilder::buildWhereClause() const {
    std::ostringstream where;
    where << " WHERE ";
    
    for (size_t i = 0; i < _whereClauses.size(); ++i) {
        if (i > 0) where << " AND ";
        where << _whereClauses[i].column << " " << _whereClauses[i].op << " ?";
    }
    
    return where.str();
}
