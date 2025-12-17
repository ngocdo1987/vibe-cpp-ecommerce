#ifndef USER_MODEL_H
#define USER_MODEL_H

#include "../../src/BaseModel.h"
#include "../../src/DatabaseConnection.h"
#include <string>
#include <memory>

/**
 * User - Example model demonstrating Active Record pattern
 * 
 * Represents a user in the system with basic attributes:
 * - id (primary key)
 * - username
 * - email
 * - created_at
 */
class User : public BaseModel {
public:
    /**
     * Constructor
     * @param db Shared pointer to DatabaseConnection
     */
    explicit User(std::shared_ptr<DatabaseConnection> db);
    
    /**
     * Get the table name for this model
     * @return Table name "users"
     */
    std::string tableName() const override;
    
    /**
     * Convenience methods for accessing user attributes
     */
    int getId() const;
    void setId(int id);
    
    std::string getUsername() const;
    void setUsername(const std::string& username);
    
    std::string getEmail() const;
    void setEmail(const std::string& email);
    
    std::string getCreatedAt() const;
    void setCreatedAt(const std::string& createdAt);
    
    /**
     * Find a user by username
     * @param db Database connection
     * @param username Username to search for
     * @return Shared pointer to User, or nullptr if not found
     */
    static std::shared_ptr<User> findByUsername(
        std::shared_ptr<DatabaseConnection> db,
        const std::string& username);
    
    /**
     * Find a user by email
     * @param db Database connection
     * @param email Email to search for
     * @return Shared pointer to User, or nullptr if not found
     */
    static std::shared_ptr<User> findByEmail(
        std::shared_ptr<DatabaseConnection> db,
        const std::string& email);
    
    /**
     * Get all users
     * @param db Database connection
     * @return Vector of User pointers
     */
    static std::vector<std::shared_ptr<User>> getAllUsers(
        std::shared_ptr<DatabaseConnection> db);
};

// Implementation

User::User(std::shared_ptr<DatabaseConnection> db) 
    : BaseModel(db) {
}

std::string User::tableName() const {
    return "users";
}

int User::getId() const {
    if (has("id")) {
        return get("id").convert<int>();
    }
    return 0;
}

void User::setId(int id) {
    set("id", id);
}

std::string User::getUsername() const {
    if (has("username")) {
        return get("username").convert<std::string>();
    }
    return "";
}

void User::setUsername(const std::string& username) {
    set("username", username);
}

std::string User::getEmail() const {
    if (has("email")) {
        return get("email").convert<std::string>();
    }
    return "";
}

void User::setEmail(const std::string& email) {
    set("email", email);
}

std::string User::getCreatedAt() const {
    if (has("created_at")) {
        return get("created_at").convert<std::string>();
    }
    return "";
}

void User::setCreatedAt(const std::string& createdAt) {
    set("created_at", createdAt);
}

std::shared_ptr<User> User::findByUsername(
    std::shared_ptr<DatabaseConnection> db,
    const std::string& username) {
    
    try {
        QueryBuilder qb(db);
        auto result = qb.table("users")
                       .where("username", "=", username)
                       .first();
        
        if (!result.empty()) {
            auto user = std::make_shared<User>(db);
            std::map<std::string, Poco::Dynamic::Var> row;
            for (auto it = result.begin(); it != result.end(); ++it) {
                row[it->first] = it->second;
            }
            user->loadFromRow(row);
            user->markAsExisting();
            return user;
        }
    } catch (const std::exception& e) {
        // Log error in real application
        std::cerr << "Error finding user by username: " << e.what() << std::endl;
    }
    
    return nullptr;
}

std::shared_ptr<User> User::findByEmail(
    std::shared_ptr<DatabaseConnection> db,
    const std::string& email) {
    
    try {
        QueryBuilder qb(db);
        auto result = qb.table("users")
                       .where("email", "=", email)
                       .first();
        
        if (!result.empty()) {
            auto user = std::make_shared<User>(db);
            std::map<std::string, Poco::Dynamic::Var> row;
            for (auto it = result.begin(); it != result.end(); ++it) {
                row[it->first] = it->second;
            }
            user->loadFromRow(row);
            user->markAsExisting();
            return user;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error finding user by email: " << e.what() << std::endl;
    }
    
    return nullptr;
}

std::vector<std::shared_ptr<User>> User::getAllUsers(
    std::shared_ptr<DatabaseConnection> db) {
    
    std::vector<std::shared_ptr<User>> users;
    
    try {
        QueryBuilder qb(db);
        auto results = qb.table("users")
                        .orderBy("created_at", "DESC")
                        .get();
        
        for (const auto& result : results) {
            auto user = std::make_shared<User>(db);
            std::map<std::string, Poco::Dynamic::Var> row;
            for (auto it = result.begin(); it != result.end(); ++it) {
                row[it->first] = it->second;
            }
            user->loadFromRow(row);
            user->markAsExisting();
            users.push_back(user);
        }
    } catch (const std::exception& e) {
        std::cerr << "Error getting all users: " << e.what() << std::endl;
    }
    
    return users;
}

#endif // USER_MODEL_H
