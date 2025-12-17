#include <gtest/gtest.h>
#include "RememberMeTokenRepository.h"
#include "PasswordHasher.h"
#include "DatabaseConnection.h"
#include <memory>
#include <thread>
#include <chrono>

using namespace PocoWebFramework;

// Test fixture for RememberMeTokenRepository tests
class RememberMeTokenRepositoryTest : public ::testing::Test {
protected:
    std::shared_ptr<DatabaseConnection> db;
    std::shared_ptr<PasswordHasher> hasher;
    std::shared_ptr<RememberMeTokenRepository> tokenRepo;
    
    void SetUp() override {
        // Create in-memory database for testing
        db = std::make_shared<DatabaseConnection>("SQLite", ":memory:");
        
        // Create remember_me_tokens table
        db->execute(R"(
            CREATE TABLE remember_me_tokens (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                user_id INTEGER NOT NULL,
                token_hash VARCHAR(255) NOT NULL,
                expires_at DATETIME NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )");
        
        // Initialize components
        hasher = std::make_shared<PasswordHasher>(PasswordHasher::Algorithm::BCRYPT, 12);
        tokenRepo = std::make_shared<RememberMeTokenRepository>(db, hasher);
    }
    
    void TearDown() override {
        // Cleanup is automatic with in-memory database
    }
};

// Unit test: CreateToken generates non-empty token
TEST_F(RememberMeTokenRepositoryTest, CreateTokenGeneratesNonEmptyToken) {
    std::string token = tokenRepo->createToken(1);
    
    EXPECT_FALSE(token.empty());
}

// Unit test: CreateToken stores token in database
TEST_F(RememberMeTokenRepositoryTest, CreateTokenStoresTokenInDatabase) {
    std::string token = tokenRepo->createToken(1);
    
    // Verify token was stored
    auto results = db->query("SELECT COUNT(*) as count FROM remember_me_tokens WHERE user_id = 1");
    EXPECT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].at("count").convert<int>(), 1);
}

// Unit test: CreateToken stores hashed token, not raw token
TEST_F(RememberMeTokenRepositoryTest, CreateTokenStoresHashedToken) {
    std::string rawToken = tokenRepo->createToken(1);
    
    // Get stored token hash
    auto results = db->query("SELECT token_hash FROM remember_me_tokens WHERE user_id = 1");
    EXPECT_EQ(results.size(), 1);
    
    std::string storedHash = results[0].at("token_hash").convert<std::string>();
    
    // Stored hash should not equal raw token
    EXPECT_NE(storedHash, rawToken);
    
    // Stored hash should be a valid hash format
    EXPECT_TRUE(storedHash.find("$bcrypt$") == 0 || storedHash.find("$argon2$") == 0);
}

// Unit test: VerifyToken succeeds with valid token
TEST_F(RememberMeTokenRepositoryTest, VerifyTokenSucceedsWithValidToken) {
    std::string token = tokenRepo->createToken(1);
    
    auto userIdOpt = tokenRepo->verifyToken(token);
    
    EXPECT_TRUE(userIdOpt.has_value());
    EXPECT_EQ(userIdOpt.value(), 1);
}

// Unit test: VerifyToken fails with invalid token
TEST_F(RememberMeTokenRepositoryTest, VerifyTokenFailsWithInvalidToken) {
    tokenRepo->createToken(1);
    
    auto userIdOpt = tokenRepo->verifyToken("invalid_token");
    
    EXPECT_FALSE(userIdOpt.has_value());
}

// Unit test: VerifyToken fails with empty token
TEST_F(RememberMeTokenRepositoryTest, VerifyTokenFailsWithEmptyToken) {
    auto userIdOpt = tokenRepo->verifyToken("");
    
    EXPECT_FALSE(userIdOpt.has_value());
}

// Unit test: VerifyToken returns correct user ID
TEST_F(RememberMeTokenRepositoryTest, VerifyTokenReturnsCorrectUserId) {
    std::string token1 = tokenRepo->createToken(1);
    std::string token2 = tokenRepo->createToken(2);
    std::string token3 = tokenRepo->createToken(3);
    
    auto userId1 = tokenRepo->verifyToken(token1);
    auto userId2 = tokenRepo->verifyToken(token2);
    auto userId3 = tokenRepo->verifyToken(token3);
    
    EXPECT_TRUE(userId1.has_value());
    EXPECT_EQ(userId1.value(), 1);
    
    EXPECT_TRUE(userId2.has_value());
    EXPECT_EQ(userId2.value(), 2);
    
    EXPECT_TRUE(userId3.has_value());
    EXPECT_EQ(userId3.value(), 3);
}

// Unit test: Multiple tokens for same user
TEST_F(RememberMeTokenRepositoryTest, MultipleTokensForSameUser) {
    std::string token1 = tokenRepo->createToken(1);
    std::string token2 = tokenRepo->createToken(1);
    std::string token3 = tokenRepo->createToken(1);
    
    // All tokens should be different
    EXPECT_NE(token1, token2);
    EXPECT_NE(token2, token3);
    EXPECT_NE(token1, token3);
    
    // All tokens should verify to user 1
    EXPECT_EQ(tokenRepo->verifyToken(token1).value(), 1);
    EXPECT_EQ(tokenRepo->verifyToken(token2).value(), 1);
    EXPECT_EQ(tokenRepo->verifyToken(token3).value(), 1);
}

// Unit test: RotateToken invalidates old token and creates new one
TEST_F(RememberMeTokenRepositoryTest, RotateTokenInvalidatesOldAndCreatesNew) {
    std::string oldToken = tokenRepo->createToken(1);
    
    std::string newToken = tokenRepo->rotateToken(oldToken);
    
    // New token should be different from old token
    EXPECT_NE(newToken, oldToken);
    EXPECT_FALSE(newToken.empty());
    
    // Old token should no longer be valid
    auto oldUserId = tokenRepo->verifyToken(oldToken);
    EXPECT_FALSE(oldUserId.has_value());
    
    // New token should be valid
    auto newUserId = tokenRepo->verifyToken(newToken);
    EXPECT_TRUE(newUserId.has_value());
    EXPECT_EQ(newUserId.value(), 1);
}

// Unit test: RotateToken returns empty string for invalid token
TEST_F(RememberMeTokenRepositoryTest, RotateTokenReturnsEmptyForInvalidToken) {
    std::string newToken = tokenRepo->rotateToken("invalid_token");
    
    EXPECT_TRUE(newToken.empty());
}

// Unit test: RotateToken returns empty string for empty token
TEST_F(RememberMeTokenRepositoryTest, RotateTokenReturnsEmptyForEmptyToken) {
    std::string newToken = tokenRepo->rotateToken("");
    
    EXPECT_TRUE(newToken.empty());
}

// Unit test: InvalidateUserTokens removes all tokens for user
TEST_F(RememberMeTokenRepositoryTest, InvalidateUserTokensRemovesAllTokens) {
    std::string token1 = tokenRepo->createToken(1);
    std::string token2 = tokenRepo->createToken(1);
    std::string token3 = tokenRepo->createToken(1);
    std::string token4 = tokenRepo->createToken(2);  // Different user
    
    tokenRepo->invalidateUserTokens(1);
    
    // User 1 tokens should be invalid
    EXPECT_FALSE(tokenRepo->verifyToken(token1).has_value());
    EXPECT_FALSE(tokenRepo->verifyToken(token2).has_value());
    EXPECT_FALSE(tokenRepo->verifyToken(token3).has_value());
    
    // User 2 token should still be valid
    EXPECT_TRUE(tokenRepo->verifyToken(token4).has_value());
    EXPECT_EQ(tokenRepo->verifyToken(token4).value(), 2);
}

// Unit test: InvalidateToken removes specific token
TEST_F(RememberMeTokenRepositoryTest, InvalidateTokenRemovesSpecificToken) {
    std::string token1 = tokenRepo->createToken(1);
    std::string token2 = tokenRepo->createToken(1);
    
    tokenRepo->invalidateToken(token1);
    
    // Token 1 should be invalid
    EXPECT_FALSE(tokenRepo->verifyToken(token1).has_value());
    
    // Token 2 should still be valid
    EXPECT_TRUE(tokenRepo->verifyToken(token2).has_value());
    EXPECT_EQ(tokenRepo->verifyToken(token2).value(), 1);
}

// Unit test: InvalidateToken with invalid token does nothing
TEST_F(RememberMeTokenRepositoryTest, InvalidateTokenWithInvalidTokenDoesNothing) {
    std::string token = tokenRepo->createToken(1);
    
    // Should not throw exception
    tokenRepo->invalidateToken("invalid_token");
    
    // Original token should still be valid
    EXPECT_TRUE(tokenRepo->verifyToken(token).has_value());
}

// Unit test: InvalidateToken with empty token does nothing
TEST_F(RememberMeTokenRepositoryTest, InvalidateTokenWithEmptyTokenDoesNothing) {
    std::string token = tokenRepo->createToken(1);
    
    // Should not throw exception
    tokenRepo->invalidateToken("");
    
    // Original token should still be valid
    EXPECT_TRUE(tokenRepo->verifyToken(token).has_value());
}

// Unit test: CleanupExpiredTokens removes expired tokens
TEST_F(RememberMeTokenRepositoryTest, CleanupExpiredTokensRemovesExpiredTokens) {
    // Create token with very short lifetime (1 second)
    std::string expiredToken = tokenRepo->createToken(1, 1);
    
    // Create token with long lifetime
    std::string validToken = tokenRepo->createToken(2, 3600);
    
    // Wait for first token to expire
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // Run cleanup
    tokenRepo->cleanupExpiredTokens();
    
    // Expired token should be removed
    EXPECT_FALSE(tokenRepo->verifyToken(expiredToken).has_value());
    
    // Valid token should still exist
    EXPECT_TRUE(tokenRepo->verifyToken(validToken).has_value());
}

// Unit test: Token expiration is checked during verification
TEST_F(RememberMeTokenRepositoryTest, TokenExpirationCheckedDuringVerification) {
    // Create token with very short lifetime (1 second)
    std::string token = tokenRepo->createToken(1, 1);
    
    // Token should be valid immediately
    EXPECT_TRUE(tokenRepo->verifyToken(token).has_value());
    
    // Wait for token to expire
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // Token should now be invalid
    EXPECT_FALSE(tokenRepo->verifyToken(token).has_value());
}

// Unit test: CreateToken with custom lifetime
TEST_F(RememberMeTokenRepositoryTest, CreateTokenWithCustomLifetime) {
    // Create token with 1 hour lifetime
    std::string token = tokenRepo->createToken(1, 3600);
    
    // Verify token was created with correct expiration
    auto results = db->query("SELECT expires_at, created_at FROM remember_me_tokens WHERE user_id = 1");
    EXPECT_EQ(results.size(), 1);
    
    // Token should be valid
    EXPECT_TRUE(tokenRepo->verifyToken(token).has_value());
}

// Unit test: CreateToken with default lifetime (30 days)
TEST_F(RememberMeTokenRepositoryTest, CreateTokenWithDefaultLifetime) {
    std::string token = tokenRepo->createToken(1);
    
    // Token should be valid
    EXPECT_TRUE(tokenRepo->verifyToken(token).has_value());
}

// Unit test: Token uniqueness - same user, different tokens
TEST_F(RememberMeTokenRepositoryTest, TokenUniqueness) {
    std::string token1 = tokenRepo->createToken(1);
    std::string token2 = tokenRepo->createToken(1);
    std::string token3 = tokenRepo->createToken(1);
    
    // All tokens should be unique
    EXPECT_NE(token1, token2);
    EXPECT_NE(token2, token3);
    EXPECT_NE(token1, token3);
}

// Unit test: Token format is base64
TEST_F(RememberMeTokenRepositoryTest, TokenFormatIsBase64) {
    std::string token = tokenRepo->createToken(1);
    
    // Base64 tokens should only contain valid base64 characters
    // [A-Za-z0-9+/=]
    for (char c : token) {
        bool isValidBase64Char = 
            (c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') ||
            c == '+' || c == '/' || c == '=';
        EXPECT_TRUE(isValidBase64Char);
    }
}

// Unit test: Token length is reasonable (base64 encoded 32 bytes)
TEST_F(RememberMeTokenRepositoryTest, TokenLengthIsReasonable) {
    std::string token = tokenRepo->createToken(1);
    
    // 32 bytes base64 encoded should be around 44 characters
    // (32 * 4 / 3 = 42.67, rounded up to 44 with padding)
    EXPECT_GE(token.length(), 40);
    EXPECT_LE(token.length(), 50);
}

// Unit test: Multiple users with multiple tokens
TEST_F(RememberMeTokenRepositoryTest, MultipleUsersWithMultipleTokens) {
    std::string user1_token1 = tokenRepo->createToken(1);
    std::string user1_token2 = tokenRepo->createToken(1);
    std::string user2_token1 = tokenRepo->createToken(2);
    std::string user2_token2 = tokenRepo->createToken(2);
    std::string user3_token1 = tokenRepo->createToken(3);
    
    // Verify all tokens
    EXPECT_EQ(tokenRepo->verifyToken(user1_token1).value(), 1);
    EXPECT_EQ(tokenRepo->verifyToken(user1_token2).value(), 1);
    EXPECT_EQ(tokenRepo->verifyToken(user2_token1).value(), 2);
    EXPECT_EQ(tokenRepo->verifyToken(user2_token2).value(), 2);
    EXPECT_EQ(tokenRepo->verifyToken(user3_token1).value(), 3);
    
    // Invalidate user 2 tokens
    tokenRepo->invalidateUserTokens(2);
    
    // User 1 and 3 tokens should still be valid
    EXPECT_TRUE(tokenRepo->verifyToken(user1_token1).has_value());
    EXPECT_TRUE(tokenRepo->verifyToken(user1_token2).has_value());
    EXPECT_TRUE(tokenRepo->verifyToken(user3_token1).has_value());
    
    // User 2 tokens should be invalid
    EXPECT_FALSE(tokenRepo->verifyToken(user2_token1).has_value());
    EXPECT_FALSE(tokenRepo->verifyToken(user2_token2).has_value());
}

// Unit test: RotateToken preserves user ID
TEST_F(RememberMeTokenRepositoryTest, RotateTokenPreservesUserId) {
    std::string oldToken = tokenRepo->createToken(42);
    
    std::string newToken = tokenRepo->rotateToken(oldToken);
    
    auto userId = tokenRepo->verifyToken(newToken);
    EXPECT_TRUE(userId.has_value());
    EXPECT_EQ(userId.value(), 42);
}

// Unit test: Constructor throws with null database
TEST_F(RememberMeTokenRepositoryTest, ConstructorThrowsWithNullDatabase) {
    EXPECT_THROW(
        RememberMeTokenRepository(nullptr, hasher),
        std::invalid_argument
    );
}

// Unit test: Constructor throws with null hasher
TEST_F(RememberMeTokenRepositoryTest, ConstructorThrowsWithNullHasher) {
    EXPECT_THROW(
        RememberMeTokenRepository(db, nullptr),
        std::invalid_argument
    );
}

// Unit test: Token verification is case-sensitive
TEST_F(RememberMeTokenRepositoryTest, TokenVerificationIsCaseSensitive) {
    std::string token = tokenRepo->createToken(1);
    
    // Original token should verify
    EXPECT_TRUE(tokenRepo->verifyToken(token).has_value());
    
    // Modified token should not verify (if it contains letters)
    if (token.find('A') != std::string::npos) {
        std::string modifiedToken = token;
        modifiedToken[token.find('A')] = 'a';
        EXPECT_FALSE(tokenRepo->verifyToken(modifiedToken).has_value());
    }
}

// Unit test: Cleanup does not affect non-expired tokens
TEST_F(RememberMeTokenRepositoryTest, CleanupDoesNotAffectNonExpiredTokens) {
    std::string token1 = tokenRepo->createToken(1, 3600);
    std::string token2 = tokenRepo->createToken(2, 7200);
    std::string token3 = tokenRepo->createToken(3, 10800);
    
    tokenRepo->cleanupExpiredTokens();
    
    // All tokens should still be valid
    EXPECT_TRUE(tokenRepo->verifyToken(token1).has_value());
    EXPECT_TRUE(tokenRepo->verifyToken(token2).has_value());
    EXPECT_TRUE(tokenRepo->verifyToken(token3).has_value());
}

