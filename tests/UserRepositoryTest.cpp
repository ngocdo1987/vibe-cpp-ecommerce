#include <gtest/gtest.h>
#include "../src/UserRepository.h"
#include "../src/DatabaseConnection.h"
#include "../src/UserIdentity.h"
#include "../src/PasswordHasher.h"
#include <Poco/DateTime.h>
#include <memory>

class UserRepositoryTest : public ::testing::Test {
protected:
    std::shared_ptr<DatabaseConnection> db;
    std::shared_ptr<UserRepository> userRepo;
    std::shared_ptr<PasswordHasher> hasher;
    
    void SetUp() override {
        // Use in-memory SQLite database for testing
        db = std::make_shared<DatabaseConnection>(":memory:");
        db->connect();
        
        // Create users table
        std::string createTableSQL = R"(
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
        )";
        db->execute(createTableSQL, {});
        
        userRepo = std::make_shared<UserRepository>(db);
        hasher = std::make_shared<PasswordHasher>();
    }
    
    void TearDown() override {
        db->disconnect();
    }
    
    int createTestUser(const std::string& username, const std::string& email, 
                       const std::string& password, bool active = true, 
                       bool locked = false, bool disabled = false) {
        UserIdentity user(0, username, email);
        user.setActive(active);
        user.setLocked(locked);
        user.setDisabled(disabled);
        
        std::string passwordHash = hasher->hash(password);
        userRepo->create(user, passwordHash);
        
        auto createdUser = userRepo->findByUsername(username);
        return createdUser ? createdUser->getId() : 0;
    }
};

// Unit test: updateAccountState properly sets flags
// Requirements: 10.1, 10.2
TEST_F(UserRepositoryTest, UpdateAccountStateProperlySetsFlags) {
    // Create a test user with initial state
    int userId = createTestUser("testuser", "test@example.com", "password123", true, false, false);
    ASSERT_GT(userId, 0);
    
    // Verify initial state
    auto user = userRepo->findById(userId);
    ASSERT_NE(user, nullptr);
    EXPECT_TRUE(user->isActive());
    EXPECT_FALSE(user->isLocked());
    EXPECT_FALSE(user->isDisabled());
    
    // Update account state to locked
    bool result = userRepo->updateAccountState(userId, true, true, false);
    EXPECT_TRUE(result);
    
    // Verify the state was updated
    user = userRepo->findById(userId);
    ASSERT_NE(user, nullptr);
    EXPECT_TRUE(user->isActive());
    EXPECT_TRUE(user->isLocked());
    EXPECT_FALSE(user->isDisabled());
    
    // Update account state to disabled
    result = userRepo->updateAccountState(userId, true, false, true);
    EXPECT_TRUE(result);
    
    // Verify the state was updated
    user = userRepo->findById(userId);
    ASSERT_NE(user, nullptr);
    EXPECT_TRUE(user->isActive());
    EXPECT_FALSE(user->isLocked());
    EXPECT_TRUE(user->isDisabled());
    
    // Update account state to inactive
    result = userRepo->updateAccountState(userId, false, false, false);
    EXPECT_TRUE(result);
    
    // Verify the state was updated
    user = userRepo->findById(userId);
    ASSERT_NE(user, nullptr);
    EXPECT_FALSE(user->isActive());
    EXPECT_FALSE(user->isLocked());
    EXPECT_FALSE(user->isDisabled());
}

// Unit test: setLockedUntil sets lock expiration
// Requirements: 10.1, 10.2
TEST_F(UserRepositoryTest, SetLockedUntilSetsLockExpiration) {
    // Create a test user
    int userId = createTestUser("testuser", "test@example.com", "password123", true, false, false);
    ASSERT_GT(userId, 0);
    
    // Set lock expiration to a future date
    Poco::DateTime futureDate;
    futureDate.assign(2099, 12, 31, 23, 59, 59);
    
    bool result = userRepo->setLockedUntil(userId, futureDate);
    EXPECT_TRUE(result);
    
    // Verify the lock expiration was set
    auto user = userRepo->findById(userId);
    ASSERT_NE(user, nullptr);
    
    Poco::DateTime lockedUntil = user->getLockedUntil();
    EXPECT_EQ(lockedUntil.year(), 2099);
    EXPECT_EQ(lockedUntil.month(), 12);
    EXPECT_EQ(lockedUntil.day(), 31);
    EXPECT_EQ(lockedUntil.hour(), 23);
    EXPECT_EQ(lockedUntil.minute(), 59);
    EXPECT_EQ(lockedUntil.second(), 59);
}

// Unit test: setLockedUntil with past date
// Requirements: 10.4
TEST_F(UserRepositoryTest, SetLockedUntilWithPastDate) {
    // Create a test user
    int userId = createTestUser("testuser", "test@example.com", "password123", true, false, false);
    ASSERT_GT(userId, 0);
    
    // Set lock expiration to a past date
    Poco::DateTime pastDate;
    pastDate.assign(2020, 1, 1, 0, 0, 0);
    
    bool result = userRepo->setLockedUntil(userId, pastDate);
    EXPECT_TRUE(result);
    
    // Verify the lock expiration was set
    auto user = userRepo->findById(userId);
    ASSERT_NE(user, nullptr);
    
    Poco::DateTime lockedUntil = user->getLockedUntil();
    EXPECT_EQ(lockedUntil.year(), 2020);
    EXPECT_EQ(lockedUntil.month(), 1);
    EXPECT_EQ(lockedUntil.day(), 1);
}

// Unit test: updateAccountState returns false for non-existent user
TEST_F(UserRepositoryTest, UpdateAccountStateReturnsFalseForNonExistentUser) {
    bool result = userRepo->updateAccountState(99999, true, false, false);
    EXPECT_FALSE(result);
}

// Unit test: setLockedUntil returns false for non-existent user
TEST_F(UserRepositoryTest, SetLockedUntilReturnsFalseForNonExistentUser) {
    Poco::DateTime futureDate;
    futureDate.assign(2099, 12, 31, 23, 59, 59);
    
    bool result = userRepo->setLockedUntil(99999, futureDate);
    EXPECT_FALSE(result);
}
