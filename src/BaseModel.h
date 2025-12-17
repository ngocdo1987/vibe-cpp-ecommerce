#ifndef BASEMODEL_H
#define BASEMODEL_H

#include "DatabaseConnection.h"
#include "QueryBuilder.h"
#include <Poco/Dynamic/Var.h>
#include <string>
#include <map>
#include <memory>
#include <vector>

/**
 * BaseModel class
 * 
 * Implements the Active Record pattern for database operations.
 * Provides CRUD operations (create, read, update, delete) and attribute access.
 * Subclasses must implement tableName() and optionally override primaryKey().
 * 
 * Each model instance corresponds to a database row, with attributes stored
 * in a map. The model tracks whether it's new (not yet persisted) or existing
 * (loaded from database or saved).
 */
class BaseModel {
public:
    /**
     * Constructor
     * 
     * @param db Shared pointer to DatabaseConnection
     */
    explicit BaseModel(std::shared_ptr<DatabaseConnection> db);
    
    /**
     * Virtual destructor for proper cleanup of derived classes
     */
    virtual ~BaseModel() = default;
    
    /**
     * Save the model to the database
     * 
     * If the model is new (no primary key set), performs an INSERT.
     * If the model exists (has primary key), performs an UPDATE.
     * 
     * @return true if save was successful, false otherwise
     */
    bool save();
    
    /**
     * Delete the model from the database
     * 
     * Removes the database row corresponding to this model's primary key.
     * Only works if the model has a primary key value set.
     * 
     * @return true if delete was successful, false otherwise
     */
    bool remove();
    
    /**
     * Find a model by primary key
     * 
     * @param db Shared pointer to DatabaseConnection
     * @param id Primary key value
     * @return Shared pointer to model instance, or nullptr if not found
     */
    static std::shared_ptr<BaseModel> find(std::shared_ptr<DatabaseConnection> db, int id);
    
    /**
     * Get all models from the table
     * 
     * @param db Shared pointer to DatabaseConnection
     * @return Vector of shared pointers to model instances
     */
    static std::vector<std::shared_ptr<BaseModel>> all(std::shared_ptr<DatabaseConnection> db);
    
    /**
     * Set an attribute value
     * 
     * @param key Attribute name (column name)
     * @param value Attribute value
     */
    void set(const std::string& key, const Poco::Dynamic::Var& value);
    
    /**
     * Get an attribute value
     * 
     * @param key Attribute name (column name)
     * @return Attribute value, or empty Var if not found
     */
    Poco::Dynamic::Var get(const std::string& key) const;
    
    /**
     * Check if an attribute exists
     * 
     * @param key Attribute name (column name)
     * @return true if attribute exists, false otherwise
     */
    bool has(const std::string& key) const;
    
    /**
     * Get all attributes
     * 
     * @return Map of all attributes (column name -> value)
     */
    const std::map<std::string, Poco::Dynamic::Var>& attributes() const;
    
    /**
     * Check if the model is new (not yet persisted)
     * 
     * @return true if model is new, false if it exists in database
     */
    bool isNew() const;
    
protected:
    /**
     * Get the table name for this model
     * 
     * Must be implemented by derived classes.
     * 
     * @return Table name
     */
    virtual std::string tableName() const = 0;
    
    /**
     * Get the primary key column name
     * 
     * Default implementation returns "id".
     * Can be overridden by derived classes.
     * 
     * @return Primary key column name
     */
    virtual std::string primaryKey() const;
    
    /**
     * Load attributes from a database row
     * 
     * @param row Map of column names to values
     */
    void loadFromRow(const std::map<std::string, Poco::Dynamic::Var>& row);
    
    /**
     * Mark the model as existing (not new)
     */
    void markAsExisting();
    
    std::map<std::string, Poco::Dynamic::Var> _attributes;
    std::shared_ptr<DatabaseConnection> _db;
    bool _isNew;
};

#endif // BASEMODEL_H
