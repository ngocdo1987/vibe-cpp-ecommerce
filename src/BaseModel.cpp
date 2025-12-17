#include "BaseModel.h"
#include <stdexcept>

BaseModel::BaseModel(std::shared_ptr<DatabaseConnection> db)
    : _db(db), _isNew(true) {
    if (!db) {
        throw std::invalid_argument("DatabaseConnection cannot be null");
    }
}

bool BaseModel::save() {
    if (!_db) {
        return false;
    }
    
    try {
        QueryBuilder qb(_db);
        qb.table(tableName());
        
        if (_isNew) {
            // INSERT operation for new models
            int rowsAffected = qb.insert(_attributes);
            
            if (rowsAffected > 0) {
                _isNew = false;
                return true;
            }
            return false;
        } else {
            // UPDATE operation for existing models
            // Need to have primary key to update
            std::string pk = primaryKey();
            if (!has(pk)) {
                return false;
            }
            
            // Build a map without the primary key for the update
            std::map<std::string, Poco::Dynamic::Var> updateData;
            for (const auto& attr : _attributes) {
                if (attr.first != pk) {
                    updateData[attr.first] = attr.second;
                }
            }
            
            // Add WHERE clause for primary key
            qb.where(pk, "=", _attributes.at(pk));
            
            int rowsAffected = qb.update(updateData);
            return rowsAffected > 0;
        }
    } catch (const std::exception& e) {
        // Log error or handle as needed
        return false;
    }
}

bool BaseModel::remove() {
    if (!_db || _isNew) {
        return false;
    }
    
    std::string pk = primaryKey();
    if (!has(pk)) {
        return false;
    }
    
    try {
        QueryBuilder qb(_db);
        qb.table(tableName());
        qb.where(pk, "=", _attributes.at(pk));
        
        int rowsAffected = qb.remove();
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        return false;
    }
}

std::shared_ptr<BaseModel> BaseModel::find(std::shared_ptr<DatabaseConnection> db, int id) {
    if (!db) {
        return nullptr;
    }
    
    try {
        // Note: This is a static method, so we can't access instance members
        // In a real implementation, derived classes would override this method
        // For now, this is a placeholder that demonstrates the pattern
        return nullptr;
    } catch (const std::exception& e) {
        return nullptr;
    }
}

std::vector<std::shared_ptr<BaseModel>> BaseModel::all(std::shared_ptr<DatabaseConnection> db) {
    if (!db) {
        return {};
    }
    
    try {
        // Note: This is a static method, so we can't access instance members
        // In a real implementation, derived classes would override this method
        // For now, this is a placeholder that demonstrates the pattern
        return {};
    } catch (const std::exception& e) {
        return {};
    }
}

void BaseModel::set(const std::string& key, const Poco::Dynamic::Var& value) {
    _attributes[key] = value;
}

Poco::Dynamic::Var BaseModel::get(const std::string& key) const {
    auto it = _attributes.find(key);
    if (it != _attributes.end()) {
        return it->second;
    }
    return Poco::Dynamic::Var();
}

bool BaseModel::has(const std::string& key) const {
    return _attributes.find(key) != _attributes.end();
}

const std::map<std::string, Poco::Dynamic::Var>& BaseModel::attributes() const {
    return _attributes;
}

bool BaseModel::isNew() const {
    return _isNew;
}

std::string BaseModel::primaryKey() const {
    return "id";
}

void BaseModel::loadFromRow(const std::map<std::string, Poco::Dynamic::Var>& row) {
    _attributes = row;
    _isNew = false;
}

void BaseModel::markAsExisting() {
    _isNew = false;
}
