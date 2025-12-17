/**
 * Password Hasher Demonstration
 * 
 * This example demonstrates the usage of the PasswordHasher class
 * for secure password hashing and verification.
 */

#include "PasswordHasher.h"
#include <iostream>
#include <string>

using namespace PocoWebFramework;

int main() {
    std::cout << "=== PasswordHasher Demonstration ===" << std::endl << std::endl;
    
    // Create a PasswordHasher with default settings (BCRYPT, cost 12)
    PasswordHasher hasher;
    
    // Example 1: Hash a password
    std::cout << "1. Hashing a password:" << std::endl;
    std::string password = "MySecurePassword123!";
    std::string hash = hasher.hash(password);
    std::cout << "   Password: " << password << std::endl;
    std::cout << "   Hash: " << hash << std::endl;
    std::cout << "   Hash length: " << hash.length() << " characters" << std::endl;
    std::cout << std::endl;
    
    // Example 2: Verify correct password
    std::cout << "2. Verifying correct password:" << std::endl;
    bool isValid = hasher.verify(password, hash);
    std::cout << "   Result: " << (isValid ? "VALID ✓" : "INVALID ✗") << std::endl;
    std::cout << std::endl;
    
    // Example 3: Verify incorrect password
    std::cout << "3. Verifying incorrect password:" << std::endl;
    bool isInvalid = hasher.verify("WrongPassword", hash);
    std::cout << "   Result: " << (isInvalid ? "VALID ✓" : "INVALID ✗") << std::endl;
    std::cout << std::endl;
    
    // Example 4: Unique salt generation
    std::cout << "4. Demonstrating unique salt generation:" << std::endl;
    std::string hash1 = hasher.hash(password);
    std::string hash2 = hasher.hash(password);
    std::cout << "   Hash 1: " << hash1 << std::endl;
    std::cout << "   Hash 2: " << hash2 << std::endl;
    std::cout << "   Hashes are different: " << (hash1 != hash2 ? "YES ✓" : "NO ✗") << std::endl;
    std::cout << "   Both verify correctly: " 
              << (hasher.verify(password, hash1) && hasher.verify(password, hash2) ? "YES ✓" : "NO ✗") 
              << std::endl;
    std::cout << std::endl;
    
    // Example 5: Check if rehashing is needed
    std::cout << "5. Checking if rehashing is needed:" << std::endl;
    bool needsRehash = hasher.needsRehash(hash);
    std::cout << "   Current hash needs rehashing: " << (needsRehash ? "YES" : "NO ✓") << std::endl;
    std::cout << std::endl;
    
    // Example 6: Different cost factors
    std::cout << "6. Using different cost factors:" << std::endl;
    PasswordHasher hasher10(PasswordHasher::Algorithm::BCRYPT, 10);
    std::string hash10 = hasher10.hash(password);
    std::cout << "   Hash with cost 10: " << hash10 << std::endl;
    std::cout << "   Hash with cost 12 needs rehashing: " 
              << (hasher.needsRehash(hash10) ? "YES ✓" : "NO ✗") << std::endl;
    std::cout << std::endl;
    
    // Example 7: Using Argon2 algorithm
    std::cout << "7. Using Argon2 algorithm:" << std::endl;
    PasswordHasher argon2Hasher(PasswordHasher::Algorithm::ARGON2, 12);
    std::string argon2Hash = argon2Hasher.hash(password);
    std::cout << "   Argon2 hash: " << argon2Hash << std::endl;
    std::cout << "   Verification: " 
              << (argon2Hasher.verify(password, argon2Hash) ? "VALID ✓" : "INVALID ✗") 
              << std::endl;
    std::cout << std::endl;
    
    // Example 8: Security features
    std::cout << "8. Security features:" << std::endl;
    std::cout << "   ✓ Automatic salt generation (unique per hash)" << std::endl;
    std::cout << "   ✓ Constant-time comparison (prevents timing attacks)" << std::endl;
    std::cout << "   ✓ Configurable cost factor (adjustable security)" << std::endl;
    std::cout << "   ✓ Algorithm identifier in hash (supports migration)" << std::endl;
    std::cout << "   ✓ PBKDF2-HMAC-SHA256 implementation (secure key derivation)" << std::endl;
    std::cout << std::endl;
    
    std::cout << "=== Demonstration Complete ===" << std::endl;
    
    return 0;
}
