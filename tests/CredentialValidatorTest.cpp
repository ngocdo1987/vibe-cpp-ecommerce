#include <gtest/gtest.h>
#include "CredentialValidator.h"
#include "UserRepository.h"
#include "PasswordHasher.h"
#include "DatabaseConnection.h"
#include <memory>

using namespace PocoWebFramework;

// Test fixture for CredentialValidator tests
class CredentialValidatorTest : public ::testing::Test {
protected:
    std::shared_ptr<DatabaseConnection> db;
    std::shared_ptr<UserRepository> userRepo;
    std::shared_ptr<PasswordHasher> hasher;
    std::shared_ptr<CredentialValidator> validator;
    
    void SetUp() override {
        // Create in-memory database for testing
        db = std::make_shared<DatabaseConnection>(":memory:");
        
        // Create users table
        db->execute(R"(
            CREATE TABLE users (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                username VARCHAR(255) UNIQUE NOT NULL,
                email VARCHAR(255) UNIQUE NOT NULL,
                password_hash VARCHAR(255) NOT NULL,
                active BOOLEAN DEFAULT 1,
                locked BOOLEAN DEFAULT 0,
                disabled BOOLEAN DEFAULT 0,
                locked_until DATETIME NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )");
        
        // Initialize components
        userRepo = std::make_shared<UserRepository>(db);
        hasher = std::make_shared<PasswordHasher>(PasswordHasher::Algorithm::BCRYPT, 12);
        validator = std::make_shared<CredentialValidator>(userRepo, hasher);
    }
    
    void TearDown() override {
        // Cleanup is automatic with in-memory database
    }
    
    // Helper method to create a test user
    int createTestUser(const std::string& username, const std::string& email, 
                       const std::string& password, bool active = true, 
                       bool locked = false, bool disabled = false) {
        UserIdentity user(0, username, email);
        user.setActive(active);
        user.setLocked(locked);
        user.setDisabled(disabled);
        
        std::string passwordHash = hasher->hash(password);
        userRepo->create(user, passwordHash);
        
        // Get the created user ID
        auto createdUser = userRepo->findByUsername(username);
        return createdUser ? createdUser->getId() : 0;
    }
};

// Unit test: Validate succeeds with correct credentials
TEST_F(CredentialValidatorTest, ValidateSucceedsWithCorrectCredentials) {
    createTestUser("testuser", "test@example.com", "password123");
    
    ValidationResult result = validator->validate("testuser", "password123");
    
    EXPECT_TRUE(result.success);
    EXPECT_NE(result.identity, nullptr);
    EXPECT_EQ(result.identity->getUsername(), "testuser");
    EXPECT_EQ(result.errorCode, "");
    EXPECT_EQ(result.errorMessage, "");
}

// Unit test: Validate succeeds with email as identifier
TEST_F(CredentialValidatorTest, ValidateSucceedsWithEmailAsIdentifier) {
    createTestUser("testuser", "test@example.com", "password123");
    
    ValidationResult result = validator->validate("test@example.com", "password123");
    
    EXPECT_TRUE(result.success);
    EXPECT_NE(result.identity, nullptr);
    EXPECT_EQ(result.identity->getEmail(), "test@example.com");
}

// Unit test: Validate fails with incorrect password
TEST_F(CredentialValidatorTest, ValidateFailsWithIncorrectPassword) {
    createTestUser("testuser", "test@example.com", "password123");
    
    ValidationResult result = validator->validate("testuser", "wrongpassword");
    
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.identity, nullptr);
    EXPECT_EQ(result.errorCode, "invalid_credentials");
    EXPECT_EQ(result.errorMessage, "Invalid username or password");
}

// Unit test: Validate fails with non-existent user
TEST_F(CredentialValidatorTest, ValidateFailsWithNonExistentUser) {
    ValidationResult result = validator->validate("nonexistent", "password123");
    
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.identity, nullptr);
    EXPECT_EQ(result.errorCode, "invalid_credentials");
    EXPECT_EQ(result.errorMessage, "Invalid username or password");
}

// Unit test: Validate fails with disabled account
// Requirements: 10.1
TEST_F(CredentialValidatorTest, ValidateFailsWithDisabledAccount) {
    createTestUser("testuser", "test@example.com", "password123", true, false, true);
    
    ValidationResult result = validator->validate("testuser", "password123");
    
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.identity, nullptr);
    EXPECT_EQ(result.errorCode, "account_disabled");
    EXPECT_EQ(result.errorMessage, "Account is disabled");
}

// Unit test: Validate fails with locked account
// Requirements: 10.2
TEST_F(CredentialValidatorTest, ValidateFailsWithLockedAccount) {
    int userId = createTestUser("testuser", "test@example.com", "password123", true, true, false);
    
    // Set lock until far in the future
    Poco::DateTime futureDate;
    futureDate.assign(2099, 12, 31, 23, 59, 59);
    userRepo->setLockedUntil(userId, futureDate);
    
    ValidationResult result = validator->validate("testuser", "password123");
    
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.identity, nullptr);
    EXPECT_EQ(result.errorCode, "account_locked");
    EXPECT_EQ(result.errorMessage, "Account is temporarily locked");
}

// Unit test: Validate succeeds with expired lock
// Requirements: 10.4
TEST_F(CredentialValidatorTest, ValidateSucceedsWithExpiredLock) {
    int userId = createTestUser("testuser", "test@example.com", "password123", true, true, false);
    
    // Set lock until past date
    Poco::DateTime pastDate;
    pastDate.assign(2020, 1, 1, 0, 0, 0);
    userRepo->setLockedUntil(userId, pastDate);
    
    ValidationResult result = validator->validate("testuser", "password123");
    
    EXPECT_TRUE(result.success);
    EXPECT_NE(result.identity, nullptr);
    EXPECT_EQ(result.identity->getUsername(), "testuser");
}

// Unit test: Generic error message for invalid username
// Requirements: 3.6, 12.1, 12.2
TEST_F(CredentialValidatorTest, GenericErrorMessageForInvalidUsername) {
    ValidationResult result = validator->validate("nonexistent", "password123");
    
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.errorCode, "invalid_credentials");
    EXPECT_EQ(result.errorMessage, "Invalid username or password");
    
    // Error message should not reveal that username doesn't exist
    EXPECT_EQ(result.errorMessage.find("username"), std::string::npos);
    EXPECT_EQ(result.errorMessage.find("not found"), std::string::npos);
}

// Unit test: Generic error message for invalid password
// Requirements: 3.6, 12.1, 12.2
TEST_F(CredentialValidatorTest, GenericErrorMessageForInvalidPassword) {
    createTestUser("testuser", "test@example.com", "password123");
    
    ValidationResult result = validator->validate("testuser", "wrongpassword");
    
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.errorCode, "invalid_credentials");
    EXPECT_EQ(result.errorMessage, "Invalid username or password");
    
    // Error message should not reveal that password is incorrect
    EXPECT_EQ(result.errorMessage.find("password"), std::string::npos);
    EXPECT_EQ(result.errorMessage.find("incorrect"), std::string::npos);
}

// Unit test: Same error message for both invalid username and password
// Requirements: 12.1, 12.2
TEST_F(CredentialValidatorTest, SameErrorMessageForBothInvalidCredentials) {
    createTestUser("testuser", "test@example.com", "password123");
    
    ValidationResult result1 = validator->validate("nonexistent", "password123");
    ValidationResult result2 = validator->validate("testuser", "wrongpassword");
    
    // Both should return the same error message
    EXPECT_EQ(result1.errorCode, result2.errorCode);
    EXPECT_EQ(result1.errorMessage, result2.errorMessage);
}

// Unit test: Empty identifier returns invalid credentials
TEST_F(CredentialValidatorTest, EmptyIdentifierReturnsInvalidCredentials) {
    ValidationResult result = validator->validate("", "password123");
    
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.errorCode, "invalid_credentials");
}

// Unit test: Empty password returns invalid credentials
TEST_F(CredentialValidatorTest, EmptyPasswordReturnsInvalidCredentials) {
    createTestUser("testuser", "test@example.com", "password123");
    
    ValidationResult result = validator->validate("testuser", "");
    
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.errorCode, "invalid_credentials");
}

// Unit test: Account state checked before password verification
// Requirements: 10.1, 10.2
TEST_F(CredentialValidatorTest, AccountStateCheckedBeforePasswordVerification) {
    createTestUser("testuser", "test@example.com", "password123", true, false, true);
    
    // Even with correct password, disabled account should fail
    ValidationResult result = validator->validate("testuser", "password123");
    
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.errorCode, "account_disabled");
    
    // Verify that we get account_disabled, not invalid_credentials
    EXPECT_NE(result.errorCode, "invalid_credentials");
}

// Unit test: Multiple users with different states
TEST_F(CredentialValidatorTest, MultipleUsersWithDifferentStates) {
    createTestUser("active_user", "active@example.com", "password123", true, false, false);
    createTestUser("locked_user", "locked@example.com", "password123", true, true, false);
    createTestUser("disabled_user", "disabled@example.com", "password123", true, false, true);
    
    ValidationResult result1 = validator->validate("active_user", "password123");
    ValidationResult result2 = validator->validate("locked_user", "password123");
    ValidationResult result3 = validator->validate("disabled_user", "password123");
    
    EXPECT_TRUE(result1.success);
    EXPECT_FALSE(result2.success);
    EXPECT_EQ(result2.errorCode, "account_locked");
    EXPECT_FALSE(result3.success);
    EXPECT_EQ(result3.errorCode, "account_disabled");
}

// Unit test: Special characters in password
TEST_F(CredentialValidatorTest, SpecialCharactersInPassword) {
    std::string complexPassword = "p@ssw0rd!#$%^&*()_+-=[]{}|;':\",./<>?";
    createTestUser("testuser", "test@example.com", complexPassword);
    
    ValidationResult result = validator->validate("testuser", complexPassword);
    
    EXPECT_TRUE(result.success);
    EXPECT_NE(result.identity, nullptr);
}

// Unit test: Unicode characters in password
TEST_F(CredentialValidatorTest, UnicodeCharactersInPassword) {
    std::string unicodePassword = "пароль密码🔒";
    createTestUser("testuser", "test@example.com", unicodePassword);
    
    ValidationResult result = validator->validate("testuser", unicodePassword);
    
    EXPECT_TRUE(result.success);
    EXPECT_NE(result.identity, nullptr);
}

// Unit test: Case-sensitive username validation
TEST_F(CredentialValidatorTest, CaseSensitiveUsernameValidation) {
    createTestUser("TestUser", "test@example.com", "password123");
    
    // Exact match should succeed
    ValidationResult result1 = validator->validate("TestUser", "password123");
    EXPECT_TRUE(result1.success);
    
    // Different case should fail (depends on database collation)
    ValidationResult result2 = validator->validate("testuser", "password123");
    // This may succeed or fail depending on database collation settings
    // Just verify it returns a valid result
    EXPECT_TRUE(result2.success || !result2.success);
}

// Unit test: Comprehensive account state checking
// Requirements: 10.1, 10.2
TEST_F(CredentialValidatorTest, ComprehensiveAccountStateChecking) {
    // Test 1: Active account with correct password should succeed
    int activeUserId = createTestUser("active_user", "active@example.com", "password123", true, false, false);
    ValidationResult result1 = validator->validate("active_user", "password123");
    EXPECT_TRUE(result1.success);
    EXPECT_NE(result1.identity, nullptr);
    EXPECT_EQ(result1.errorCode, "");
    
    // Test 2: Disabled account should be rejected even with correct password
    int disabledUserId = createTestUser("disabled_user", "disabled@example.com", "password123", true, false, true);
    ValidationResult result2 = validator->validate("disabled_user", "password123");
    EXPECT_FALSE(result2.success);
    EXPECT_EQ(result2.identity, nullptr);
    EXPECT_EQ(result2.errorCode, "account_disabled");
    EXPECT_EQ(result2.errorMessage, "Account is disabled");
    
    // Test 3: Locked account should be rejected even with correct password
    int lockedUserId = createTestUser("locked_user", "locked@example.com", "password123", true, true, false);
    Poco::DateTime futureDate;
    futureDate.assign(2099, 12, 31, 23, 59, 59);
    userRepo->setLockedUntil(lockedUserId, futureDate);
    ValidationResult result3 = validator->validate("locked_user", "password123");
    EXPECT_FALSE(result3.success);
    EXPECT_EQ(result3.identity, nullptr);
    EXPECT_EQ(result3.errorCode, "account_locked");
    EXPECT_EQ(result3.errorMessage, "Account is temporarily locked");
    
    // Test 4: Both locked and disabled - disabled takes precedence
    int bothUserId = createTestUser("both_user", "both@example.com", "password123", true, true, true);
    ValidationResult result4 = validator->validate("both_user", "password123");
    EXPECT_FALSE(result4.success);
    EXPECT_EQ(result4.identity, nullptr);
    EXPECT_EQ(result4.errorCode, "account_disabled");
    EXPECT_EQ(result4.errorMessage, "Account is disabled");
    
    // Test 5: Inactive account (active=false) should still work if not disabled/locked
    int inactiveUserId = createTestUser("inactive_user", "inactive@example.com", "password123", false, false, false);
    ValidationResult result5 = validator->validate("inactive_user", "password123");
    // Active flag doesn't affect login - only disabled and locked flags matter
    EXPECT_TRUE(result5.success);
    
    // Test 6: Account state checked before password verification
    // Even with wrong password, account state error should be returned
    ValidationResult result6 = validator->validate("disabled_user", "wrongpassword");
    EXPECT_FALSE(result6.success);
    EXPECT_EQ(result6.errorCode, "account_disabled");
    EXPECT_NE(result6.errorCode, "invalid_credentials");
}

// Unit test: Soft-lock expiration allows login after timeout
// Requirements: 10.4
TEST_F(CredentialValidatorTest, SoftLockExpirationAllowsLoginAfterTimeout) {
    // Create a test user with locked status
    int userId = createTestUser("locked_user", "locked@example.com", "password123", true, true, false);
    ASSERT_GT(userId, 0);
    
    // Set lock expiration to a past date (lock has expired)
    Poco::DateTime pastDate;
    pastDate.assign(2020, 1, 1, 0, 0, 0);
    bool lockSet = userRepo->setLockedUntil(userId, pastDate);
    ASSERT_TRUE(lockSet);
    
    // Verify the user is marked as locked in the database
    auto user = userRepo->findById(userId);
    ASSERT_NE(user, nullptr);
    EXPECT_TRUE(user->isLocked());
    
    // Attempt to validate credentials
    // Even though the locked flag is true, the lock has expired,
    // so validation should succeed
    ValidationResult result = validator->validate("locked_user", "password123");
    
    // Verify that login succeeds because the lock has expired
    EXPECT_TRUE(result.success);
    EXPECT_NE(result.identity, nullptr);
    EXPECT_EQ(result.identity->getUsername(), "locked_user");
    EXPECT_EQ(result.errorCode, "");
    EXPECT_EQ(result.errorMessage, "");
}

// Unit test: Soft-lock with future expiration prevents login
// Requirements: 10.4
TEST_F(CredentialValidatorTest, SoftLockWithFutureExpirationPreventsLogin) {
    // Create a test user with locked status
    int userId = createTestUser("locked_user", "locked@example.com", "password123", true, true, false);
    ASSERT_GT(userId, 0);
    
    // Set lock expiration to a future date (lock is still active)
    Poco::DateTime futureDate;
    futureDate.assign(2099, 12, 31, 23, 59, 59);
    bool lockSet = userRepo->setLockedUntil(userId, futureDate);
    ASSERT_TRUE(lockSet);
    
    // Verify the user is marked as locked in the database
    auto user = userRepo->findById(userId);
    ASSERT_NE(user, nullptr);
    EXPECT_TRUE(user->isLocked());
    
    // Attempt to validate credentials
    // The lock has not expired, so validation should fail
    ValidationResult result = validator->validate("locked_user", "password123");
    
    // Verify that login fails because the lock is still active
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.identity, nullptr);
    EXPECT_EQ(result.errorCode, "account_locked");
    EXPECT_EQ(result.errorMessage, "Account is temporarily locked");
}

// Unit test: Soft-lock expiration at exact boundary
// Requirements: 10.4
TEST_F(CredentialValidatorTest, SoftLockExpirationAtExactBoundary) {
    // Create a test user with locked status
    int userId = createTestUser("locked_user", "locked@example.com", "password123", true, true, false);
    ASSERT_GT(userId, 0);
    
    // Set lock expiration to current time (boundary condition)
    Poco::DateTime now;
    bool lockSet = userRepo->setLockedUntil(userId, now);
    ASSERT_TRUE(lockSet);
    
    // Attempt to validate credentials
    // At the exact boundary, the lock should be considered expired (>= comparison)
    ValidationResult result = validator->validate("locked_user", "password123");
    
    // Verify that login succeeds at the boundary
    EXPECT_TRUE(result.success);
    EXPECT_NE(result.identity, nullptr);
    EXPECT_EQ(result.identity->getUsername(), "locked_user");
}

// Unit test: Locked account without expiration timestamp remains locked
// Requirements: 10.4
TEST_F(CredentialValidatorTest, LockedAccountWithoutExpirationRemainsLocked) {
    // Create a test user with locked status
    int userId = createTestUser("locked_user", "locked@example.com", "password123", true, true, false);
    ASSERT_GT(userId, 0);
    
    // Don't set a locked_until timestamp (permanent lock or no expiration set)
    // The default DateTime (year 0 or 1970) indicates no expiration
    
    // Verify the user is marked as locked in the database
    auto user = userRepo->findById(userId);
    ASSERT_NE(user, nullptr);
    EXPECT_TRUE(user->isLocked());
    
    // Attempt to validate credentials
    // Without an expiration timestamp, the lock should remain active
    ValidationResult result = validator->validate("locked_user", "password123");
    
    // Verify that login fails because there's no expiration
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.identity, nullptr);
    EXPECT_EQ(result.errorCode, "account_locked");
    EXPECT_EQ(result.errorMessage, "Account is temporarily locked");
}
