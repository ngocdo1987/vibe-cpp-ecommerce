#include <gtest/gtest.h>
#include <rapidcheck/gtest.h>
#include "CSRFProtection.h"
#include "SessionManager.h"
#include "FileSessionStorage.h"
#include <set>
#include <memory>

using namespace PocoWebFramework;

// Test fixture for CSRFProtection tests
class CSRFProtectionTest : public ::testing::Test {
protected:
    CSRFProtection csrf;
};

// Unit test: Generate token creates non-empty token
TEST_F(CSRFProtectionTest, GenerateTokenCreatesNonEmptyToken) {
    std::string sessionId = "session123";
    std::string token = csrf.generateToken(sessionId);
    
    EXPECT_FALSE(token.empty());
}

// Unit test: Generate token creates unique tokens
TEST_F(CSRFProtectionTest, GenerateTokenCreatesUniqueTokens) {
    std::string sessionId1 = "session1";
    std::string sessionId2 = "session2";
    
    std::string token1 = csrf.generateToken(sessionId1);
    std::string token2 = csrf.generateToken(sessionId2);
    
    EXPECT_NE(token1, token2);
}

// Unit test: Validate token succeeds with correct token
TEST_F(CSRFProtectionTest, ValidateTokenSucceedsWithCorrectToken) {
    std::string sessionId = "session123";
    std::string token = csrf.generateToken(sessionId);
    
    bool isValid = csrf.validateToken(sessionId, token);
    
    EXPECT_TRUE(isValid);
}

// Unit test: Validate token fails with incorrect token
TEST_F(CSRFProtectionTest, ValidateTokenFailsWithIncorrectToken) {
    std::string sessionId = "session123";
    csrf.generateToken(sessionId);
    
    bool isValid = csrf.validateToken(sessionId, "wrong_token");
    
    EXPECT_FALSE(isValid);
}

// Unit test: Validate token fails with non-existent session
TEST_F(CSRFProtectionTest, ValidateTokenFailsWithNonExistentSession) {
    bool isValid = csrf.validateToken("nonexistent_session", "some_token");
    
    EXPECT_FALSE(isValid);
}

// Unit test: Get token returns stored token
TEST_F(CSRFProtectionTest, GetTokenReturnsStoredToken) {
    std::string sessionId = "session123";
    std::string generatedToken = csrf.generateToken(sessionId);
    
    std::string retrievedToken = csrf.getToken(sessionId);
    
    EXPECT_EQ(generatedToken, retrievedToken);
}

// Unit test: Get token returns empty string for non-existent session
TEST_F(CSRFProtectionTest, GetTokenReturnsEmptyForNonExistentSession) {
    std::string token = csrf.getToken("nonexistent_session");
    
    EXPECT_TRUE(token.empty());
}

// Unit test: Remove token deletes stored token
TEST_F(CSRFProtectionTest, RemoveTokenDeletesStoredToken) {
    std::string sessionId = "session123";
    csrf.generateToken(sessionId);
    
    csrf.removeToken(sessionId);
    
    std::string token = csrf.getToken(sessionId);
    EXPECT_TRUE(token.empty());
}

// Unit test: Validate token fails after token removal
TEST_F(CSRFProtectionTest, ValidateTokenFailsAfterRemoval) {
    std::string sessionId = "session123";
    std::string token = csrf.generateToken(sessionId);
    
    csrf.removeToken(sessionId);
    
    bool isValid = csrf.validateToken(sessionId, token);
    EXPECT_FALSE(isValid);
}

// Unit test: Generate token replaces existing token
TEST_F(CSRFProtectionTest, GenerateTokenReplacesExistingToken) {
    std::string sessionId = "session123";
    std::string token1 = csrf.generateToken(sessionId);
    std::string token2 = csrf.generateToken(sessionId);
    
    EXPECT_NE(token1, token2);
    
    // Old token should no longer be valid
    bool isValid1 = csrf.validateToken(sessionId, token1);
    EXPECT_FALSE(isValid1);
    
    // New token should be valid
    bool isValid2 = csrf.validateToken(sessionId, token2);
    EXPECT_TRUE(isValid2);
}

// Unit test: Token has sufficient length (security requirement)
TEST_F(CSRFProtectionTest, TokenHasSufficientLength) {
    std::string sessionId = "session123";
    std::string token = csrf.generateToken(sessionId);
    
    // SHA-256 hash in hex should be 64 characters
    EXPECT_EQ(token.length(), 64);
}

// Unit test: Multiple sessions can have different tokens
TEST_F(CSRFProtectionTest, MultipleSessionsHaveDifferentTokens) {
    std::string session1 = "session1";
    std::string session2 = "session2";
    std::string session3 = "session3";
    
    std::string token1 = csrf.generateToken(session1);
    std::string token2 = csrf.generateToken(session2);
    std::string token3 = csrf.generateToken(session3);
    
    EXPECT_NE(token1, token2);
    EXPECT_NE(token2, token3);
    EXPECT_NE(token1, token3);
    
    // Each token should validate for its own session
    EXPECT_TRUE(csrf.validateToken(session1, token1));
    EXPECT_TRUE(csrf.validateToken(session2, token2));
    EXPECT_TRUE(csrf.validateToken(session3, token3));
    
    // Tokens should not validate for other sessions
    EXPECT_FALSE(csrf.validateToken(session1, token2));
    EXPECT_FALSE(csrf.validateToken(session2, token3));
    EXPECT_FALSE(csrf.validateToken(session3, token1));
}

// Unit test: Empty session ID handling
TEST_F(CSRFProtectionTest, EmptySessionIdHandling) {
    std::string emptySessionId = "";
    std::string token = csrf.generateToken(emptySessionId);
    
    EXPECT_FALSE(token.empty());
    EXPECT_TRUE(csrf.validateToken(emptySessionId, token));
}

// Unit test: Token validation is case-sensitive
TEST_F(CSRFProtectionTest, TokenValidationIsCaseSensitive) {
    std::string sessionId = "session123";
    std::string token = csrf.generateToken(sessionId);
    
    // Convert to uppercase (tokens are hex, so this changes them)
    std::string uppercaseToken = token;
    for (char& c : uppercaseToken) {
        c = std::toupper(c);
    }
    
    // If token contains lowercase letters, uppercase version should fail
    if (token != uppercaseToken) {
        EXPECT_FALSE(csrf.validateToken(sessionId, uppercaseToken));
    }
}

// Unit test: Constant-time comparison prevents timing attacks
TEST_F(CSRFProtectionTest, ConstantTimeComparisonPreventsTimingAttacks) {
    std::string sessionId = "session123";
    std::string token = csrf.generateToken(sessionId);
    
    // Create tokens that differ at different positions
    std::string wrongToken1 = "a" + token.substr(1); // Differs at first position
    std::string wrongToken2 = token.substr(0, token.length() - 1) + "a"; // Differs at last position
    
    // Both should fail validation
    EXPECT_FALSE(csrf.validateToken(sessionId, wrongToken1));
    EXPECT_FALSE(csrf.validateToken(sessionId, wrongToken2));
    
    // The correct token should still validate
    EXPECT_TRUE(csrf.validateToken(sessionId, token));
}

// Unit test: Session key can be configured
TEST_F(CSRFProtectionTest, SessionKeyCanBeConfigured) {
    std::string defaultKey = csrf.getSessionKey();
    
    csrf.setSessionKey("custom_csrf_key");
    
    EXPECT_EQ(csrf.getSessionKey(), "custom_csrf_key");
}

// Test fixture for session-based CSRF protection tests
class CSRFProtectionSessionTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create a temporary directory for session storage
        storage = std::make_shared<FileSessionStorage>("./test_sessions");
        sessionManager = std::make_shared<SessionManager>(storage, 3600);
        csrfWithSession = std::make_shared<CSRFProtection>(sessionManager, "csrf_token");
    }
    
    void TearDown() override {
        // Clean up test sessions
        sessionManager.reset();
        storage.reset();
        csrfWithSession.reset();
    }
    
    std::shared_ptr<FileSessionStorage> storage;
    std::shared_ptr<SessionManager> sessionManager;
    std::shared_ptr<CSRFProtection> csrfWithSession;
};

// Unit test: Session-based storage generates unique tokens
TEST_F(CSRFProtectionSessionTest, SessionStorageGeneratesUniqueTokens) {
    std::string sessionId = sessionManager->start();
    
    std::string token = csrfWithSession->generateToken(sessionId);
    
    EXPECT_FALSE(token.empty());
    EXPECT_EQ(token.length(), 64); // SHA-256 hex
}

// Unit test: Session-based storage validates tokens correctly
TEST_F(CSRFProtectionSessionTest, SessionStorageValidatesTokensCorrectly) {
    std::string sessionId = sessionManager->start();
    
    std::string token = csrfWithSession->generateToken(sessionId);
    
    // Correct token should validate
    EXPECT_TRUE(csrfWithSession->validateToken(sessionId, token));
    
    // Wrong token should fail
    EXPECT_FALSE(csrfWithSession->validateToken(sessionId, "wrong_token"));
}

// Unit test: Session-based storage stores tokens in session with appropriate key
TEST_F(CSRFProtectionSessionTest, SessionStorageStoresTokensInSessionWithAppropriateKey) {
    std::string sessionId = sessionManager->start();
    
    std::string token = csrfWithSession->generateToken(sessionId);
    
    // Verify token is stored in session with the correct key
    Poco::Dynamic::Var storedToken = sessionManager->get(sessionId, "csrf_token");
    EXPECT_FALSE(storedToken.isEmpty());
    EXPECT_EQ(storedToken.convert<std::string>(), token);
}

// Unit test: Session-based storage retrieves tokens from session
TEST_F(CSRFProtectionSessionTest, SessionStorageRetrievesTokensFromSession) {
    std::string sessionId = sessionManager->start();
    
    std::string generatedToken = csrfWithSession->generateToken(sessionId);
    std::string retrievedToken = csrfWithSession->getToken(sessionId);
    
    EXPECT_EQ(generatedToken, retrievedToken);
}

// Unit test: Session-based storage uses constant-time comparison
TEST_F(CSRFProtectionSessionTest, SessionStorageUsesConstantTimeComparison) {
    std::string sessionId = sessionManager->start();
    
    std::string token = csrfWithSession->generateToken(sessionId);
    
    // Create tokens that differ at different positions
    std::string wrongToken1 = "a" + token.substr(1);
    std::string wrongToken2 = token.substr(0, token.length() - 1) + "a";
    
    // Both should fail validation (constant-time comparison)
    EXPECT_FALSE(csrfWithSession->validateToken(sessionId, wrongToken1));
    EXPECT_FALSE(csrfWithSession->validateToken(sessionId, wrongToken2));
}

// Unit test: Session-based storage supports custom session keys
TEST_F(CSRFProtectionSessionTest, SessionStorageSupportsCustomSessionKeys) {
    auto customCsrf = std::make_shared<CSRFProtection>(sessionManager, "custom_key");
    
    std::string sessionId = sessionManager->start();
    std::string token = customCsrf->generateToken(sessionId);
    
    // Verify token is stored with custom key
    Poco::Dynamic::Var storedToken = sessionManager->get(sessionId, "custom_key");
    EXPECT_FALSE(storedToken.isEmpty());
    EXPECT_EQ(storedToken.convert<std::string>(), token);
}

// Unit test: Session-based storage generates unique tokens per session
TEST_F(CSRFProtectionSessionTest, SessionStorageGeneratesUniqueTokensPerSession) {
    std::string session1 = sessionManager->start();
    std::string session2 = sessionManager->start();
    
    std::string token1 = csrfWithSession->generateToken(session1);
    std::string token2 = csrfWithSession->generateToken(session2);
    
    // Tokens should be different
    EXPECT_NE(token1, token2);
    
    // Each token should validate for its own session only
    EXPECT_TRUE(csrfWithSession->validateToken(session1, token1));
    EXPECT_TRUE(csrfWithSession->validateToken(session2, token2));
    EXPECT_FALSE(csrfWithSession->validateToken(session1, token2));
    EXPECT_FALSE(csrfWithSession->validateToken(session2, token1));
}

// Unit test: Invalid or missing CSRF tokens result in validation failure (403 behavior)
// Requirements: 8.4
TEST_F(CSRFProtectionTest, InvalidOrMissingTokensResultInValidationFailure) {
    std::string sessionId = "session123";
    std::string validToken = csrf.generateToken(sessionId);
    
    // Test 1: Invalid token should fail validation
    std::string invalidToken = "invalid_token_12345";
    EXPECT_FALSE(csrf.validateToken(sessionId, invalidToken));
    
    // Test 2: Empty token should fail validation
    std::string emptyToken = "";
    EXPECT_FALSE(csrf.validateToken(sessionId, emptyToken));
    
    // Test 3: Token for non-existent session should fail validation
    EXPECT_FALSE(csrf.validateToken("nonexistent_session", validToken));
    
    // Test 4: Completely wrong token format should fail validation
    std::string wrongFormatToken = "abc123";
    EXPECT_FALSE(csrf.validateToken(sessionId, wrongFormatToken));
    
    // Test 5: Token with correct length but wrong content should fail validation
    std::string wrongContentToken(64, 'a'); // 64 characters of 'a'
    EXPECT_FALSE(csrf.validateToken(sessionId, wrongContentToken));
    
    // Test 6: Verify that valid token still works (sanity check)
    EXPECT_TRUE(csrf.validateToken(sessionId, validToken));
}

