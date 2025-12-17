#ifndef CREDENTIALVALIDATOR_H
#define CREDENTIALVALIDATOR_H

#include <string>
#include <memory>
#include "UserIdentity.h"
#include "UserRepository.h"
#include "PasswordHasher.h"

/**
 * ValidationResult structure
 * 
 * Represents the result of credential validation during login.
 * Contains success status, user identity (if successful), and error details.
 * 
 * Requirements: 3.3
 */
struct ValidationResult {
    bool success;                              // True if validation succeeded
    std::shared_ptr<UserIdentity> identity;    // User identity (null if validation failed)
    std::string errorCode;                     // Error code: "invalid_credentials", "account_locked", "account_disabled"
    std::string errorMessage;                  // Human-readable error message
};

/**
 * CredentialValidator class
 * 
 * Validates user credentials during login by coordinating password verification
 * and account state checking. This class integrates UserRepository for user lookup
 * and PasswordHasher for secure password verification.
 * 
 * Responsibilities:
 * - Find users by login identifier (username or email)
 * - Verify passwords using constant-time comparison
 * - Check account state (active, locked, disabled)
 * - Return appropriate error codes for different failure scenarios
 * 
 * Requirements: 3.2, 3.3, 10.1, 10.2
 */
class CredentialValidator {
public:
    /**
     * Constructor
     * 
     * @param userRepo Shared pointer to UserRepository for user lookup
     * @param hasher Shared pointer to PasswordHasher for password verification
     */
    CredentialValidator(std::shared_ptr<UserRepository> userRepo,
                       std::shared_ptr<PocoWebFramework::PasswordHasher> hasher);
    
    /**
     * Validate user credentials
     * 
     * This method performs the complete credential validation flow:
     * 1. Find user by identifier (username or email)
     * 2. Check account state (not locked, not disabled)
     * 3. Verify password against stored hash
     * 4. Return appropriate result with error codes
     * 
     * Error codes:
     * - "invalid_credentials": User not found or password incorrect
     * - "account_locked": Account is locked (temporarily or until timestamp)
     * - "account_disabled": Account is permanently disabled
     * 
     * @param identifier Username or email address
     * @param password Plaintext password to verify
     * @return ValidationResult with success status, identity, and error details
     * 
     * Requirements: 3.2, 3.3, 10.1, 10.2
     */
    ValidationResult validate(const std::string& identifier, const std::string& password);
    
private:
    /**
     * Check if the account state allows login
     * 
     * Verifies that the account is:
     * - Not disabled
     * - Not locked (or lock has expired)
     * 
     * @param user User identity to check
     * @return true if account state allows login, false otherwise
     * 
     * Requirements: 10.1, 10.2
     */
    bool checkAccountState(const UserIdentity& user);
    
    std::shared_ptr<UserRepository> _userRepo;
    std::shared_ptr<PocoWebFramework::PasswordHasher> _hasher;
};

#endif // CREDENTIALVALIDATOR_H
