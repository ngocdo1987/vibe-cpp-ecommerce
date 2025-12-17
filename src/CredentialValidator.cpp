#include "CredentialValidator.h"
#include <Poco/DateTime.h>

CredentialValidator::CredentialValidator(
    std::shared_ptr<UserRepository> userRepo,
    std::shared_ptr<PocoWebFramework::PasswordHasher> hasher)
    : _userRepo(userRepo), _hasher(hasher) {
}

ValidationResult CredentialValidator::validate(const std::string& identifier, const std::string& password) {
    ValidationResult result;
    result.success = false;
    result.identity = nullptr;
    
    // Step 1: Find user by identifier (username or email)
    // Requirements: 3.2
    auto user = _userRepo->findByIdentifier(identifier);
    
    // If user not found, return generic error to prevent username enumeration
    // Requirements: 3.6, 12.1, 12.2
    if (!user) {
        result.errorCode = "invalid_credentials";
        result.errorMessage = "Invalid username or password";
        return result;
    }
    
    // Step 2: Check account state before verifying password
    // Requirements: 10.1, 10.2
    if (!checkAccountState(*user)) {
        // Account is locked or disabled
        if (user->isDisabled()) {
            result.errorCode = "account_disabled";
            result.errorMessage = "Account is disabled";
        } else if (user->isLocked()) {
            result.errorCode = "account_locked";
            result.errorMessage = "Account is temporarily locked";
        }
        return result;
    }
    
    // Step 3: Verify password against stored hash
    // Requirements: 3.3
    std::string storedHash = _userRepo->getPasswordHash(user->getId());
    
    if (storedHash.empty()) {
        // No password hash found (shouldn't happen, but handle gracefully)
        result.errorCode = "invalid_credentials";
        result.errorMessage = "Invalid username or password";
        return result;
    }
    
    // Use constant-time comparison to prevent timing attacks
    bool passwordValid = _hasher->verify(password, storedHash);
    
    if (!passwordValid) {
        // Password incorrect, return generic error
        // Requirements: 3.6, 12.1, 12.2
        result.errorCode = "invalid_credentials";
        result.errorMessage = "Invalid username or password";
        return result;
    }
    
    // Step 4: Success - return user identity
    result.success = true;
    result.identity = user;
    result.errorCode = "";
    result.errorMessage = "";
    
    return result;
}

bool CredentialValidator::checkAccountState(const UserIdentity& user) {
    // Check if account is disabled
    // Requirements: 10.1
    if (user.isDisabled()) {
        return false;
    }
    
    // Check if account is locked
    // Requirements: 10.2
    if (user.isLocked()) {
        // Check if it's a soft lock with expiration
        Poco::DateTime lockedUntil = user.getLockedUntil();
        Poco::DateTime now;
        
        // If locked_until is set and has passed, the lock has expired
        // Requirements: 10.4
        if (lockedUntil.year() > 1970 && now >= lockedUntil) {
            // Lock has expired, allow login
            return true;
        }
        
        // Lock is still active
        return false;
    }
    
    // Account is active and not locked
    return true;
}
