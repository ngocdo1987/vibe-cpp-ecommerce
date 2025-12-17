#ifndef USERREPOSITORY_H
#define USERREPOSITORY_H

#include "DatabaseConnection.h"
#include "UserIdentity.h"
#include <memory>
#include <string>
#include <Poco/DateTime.h>

/**
 * UserRepository class
 * 
 * Manages persistence and retrieval of user identities from the database.
 * Provides methods for creating users, updating credentials, managing account states,
 * and finding users by various identifiers.
 * 
 * This repository handles:
 * - User CRUD operations
 * - Password hash management
 * - Account state management (active, locked, disabled)
 * - User lookup by ID, username, email, or generic identifier
 */
class UserRepository {
public:
    /**
     * Constructor
     * 
     * @param db Shared pointer to DatabaseConnection for database operations
     */
    explicit UserRepository(std::shared_ptr<DatabaseConnection> db);
    
    /**
     * Find a user by their unique ID
     * 
     * @param id User's unique identifier
     * @return Shared pointer to UserIdentity if found, nullptr otherwise
     */
    std::shared_ptr<UserIdentity> findById(int id);
    
    /**
     * Find a user by their username
     * 
     * @param username User's username
     * @return Shared pointer to UserIdentity if found, nullptr otherwise
     */
    std::shared_ptr<UserIdentity> findByUsername(const std::string& username);
    
    /**
     * Find a user by their email address
     * 
     * @param email User's email address
     * @return Shared pointer to UserIdentity if found, nullptr otherwise
     */
    std::shared_ptr<UserIdentity> findByEmail(const std::string& email);
    
    /**
     * Find a user by a generic identifier (username or email)
     * 
     * This method attempts to find a user by checking both username and email fields.
     * It's useful for login flows where users can authenticate with either credential.
     * 
     * @param identifier Username or email address
     * @return Shared pointer to UserIdentity if found, nullptr otherwise
     */
    std::shared_ptr<UserIdentity> findByIdentifier(const std::string& identifier);
    
    /**
     * Create a new user with the provided identity and password hash
     * 
     * @param user UserIdentity object containing user information
     * @param passwordHash Hashed password to store
     * @return true if user was created successfully, false otherwise
     * @throws std::runtime_error if username or email already exists
     */
    bool create(const UserIdentity& user, const std::string& passwordHash);
    
    /**
     * Update the password hash for a user
     * 
     * @param userId User's unique identifier
     * @param passwordHash New hashed password
     * @return true if password was updated successfully, false otherwise
     */
    bool updatePasswordHash(int userId, const std::string& passwordHash);
    
    /**
     * Update the account state flags for a user
     * 
     * @param userId User's unique identifier
     * @param active Active status flag
     * @param locked Locked status flag
     * @param disabled Disabled status flag
     * @return true if account state was updated successfully, false otherwise
     */
    bool updateAccountState(int userId, bool active, bool locked, bool disabled);
    
    /**
     * Set the locked until timestamp for a user (soft lock)
     * 
     * @param userId User's unique identifier
     * @param until DateTime until which the account is locked
     * @return true if locked until was set successfully, false otherwise
     */
    bool setLockedUntil(int userId, const Poco::DateTime& until);
    
    /**
     * Get the password hash for a user
     * 
     * This method is used during credential validation to retrieve the stored
     * password hash for comparison with the provided password.
     * 
     * @param userId User's unique identifier
     * @return Password hash string, or empty string if user not found
     */
    std::string getPasswordHash(int userId);
    
private:
    /**
     * Helper method to construct a UserIdentity from a database row
     * 
     * @param row Database row as a map of column names to values
     * @return Shared pointer to UserIdentity
     */
    std::shared_ptr<UserIdentity> constructUserFromRow(
        const std::map<std::string, Poco::Dynamic::Var>& row);
    
    std::shared_ptr<DatabaseConnection> _db;
};

#endif // USERREPOSITORY_H
