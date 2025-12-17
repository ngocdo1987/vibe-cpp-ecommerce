#ifndef USERIDENTITY_H
#define USERIDENTITY_H

#include <string>
#include <Poco/DateTime.h>
#include <Poco/JSON/Object.h>

/**
 * UserIdentity class
 * 
 * Represents an authenticated user in the authentication system.
 * This is a lightweight identity object used for session storage and
 * authentication state management, separate from the database User model.
 * 
 * The identity contains:
 * - User identification (id, username, email)
 * - Account status flags (active, locked, disabled)
 * - Lock expiration timestamp
 * - Serialization support for session storage
 */
class UserIdentity {
public:
    /**
     * Constructor
     * 
     * @param id User's unique identifier
     * @param username User's username
     * @param email User's email address
     */
    UserIdentity(int id, const std::string& username, const std::string& email);
    
    /**
     * Get the user's unique identifier
     * @return User ID
     */
    int getId() const;
    
    /**
     * Get the user's username
     * @return Username
     */
    std::string getUsername() const;
    
    /**
     * Get the user's email address
     * @return Email address
     */
    std::string getEmail() const;
    
    /**
     * Check if the account is active
     * @return true if account is active, false otherwise
     */
    bool isActive() const;
    
    /**
     * Check if the account is locked
     * @return true if account is locked, false otherwise
     */
    bool isLocked() const;
    
    /**
     * Check if the account is disabled
     * @return true if account is disabled, false otherwise
     */
    bool isDisabled() const;
    
    /**
     * Set the account active status
     * @param active Active status
     */
    void setActive(bool active);
    
    /**
     * Set the account locked status
     * @param locked Locked status
     */
    void setLocked(bool locked);
    
    /**
     * Set the account disabled status
     * @param disabled Disabled status
     */
    void setDisabled(bool disabled);
    
    /**
     * Get the timestamp until which the account is locked
     * @return Locked until timestamp
     */
    Poco::DateTime getLockedUntil() const;
    
    /**
     * Set the timestamp until which the account is locked
     * @param until Locked until timestamp
     */
    void setLockedUntil(const Poco::DateTime& until);
    
    /**
     * Serialize the identity to a JSON string for session storage
     * 
     * The serialized format includes all identity attributes in JSON format,
     * allowing the identity to be stored in session and reconstructed later.
     * 
     * @return JSON string representation of the identity
     */
    std::string serialize() const;
    
    /**
     * Deserialize an identity from a JSON string
     * 
     * Reconstructs a UserIdentity object from a JSON string created by serialize().
     * 
     * @param data JSON string representation of the identity
     * @return UserIdentity object
     * @throws Poco::JSON::JSONException if the data is invalid
     */
    static UserIdentity deserialize(const std::string& data);
    
private:
    int _id;
    std::string _username;
    std::string _email;
    bool _active;
    bool _locked;
    bool _disabled;
    Poco::DateTime _lockedUntil;
};

#endif // USERIDENTITY_H
