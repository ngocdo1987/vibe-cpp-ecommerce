#include <gtest/gtest.h>
#include "AuthErrorFormatter.h"
#include "Poco/JSON/Object.h"
#include "Poco/DateTime.h"
#include "Poco/DateTimeFormatter.h"
#include "Poco/DateTimeFormat.h"
#include <sstream>

/**
 * Test fixture for AuthErrorFormatter tests
 */
class AuthErrorFormatterTest : public ::testing::Test {
protected:
    /**
     * Helper to convert JSON object to string for inspection
     */
    std::string jsonToString(const Poco::JSON::Object& obj) {
        std::ostringstream oss;
        obj.stringify(oss);
        return oss.str();
    }
    
    /**
     * Helper to check if JSON has expected structure
     */
    bool hasErrorStructure(const Poco::JSON::Object& obj) {
        return obj.has("success") && 
               obj.has("error") &&
               obj.get("success").convert<bool>() == false;
    }
};

/**
 * Test generic error formatting
 * 
 * Requirements: 12.1
 */
TEST_F(AuthErrorFormatterTest, FormatGenericError) {
    auto result = AuthErrorFormatter::formatError("test_error", "Test error message");
    
    EXPECT_TRUE(hasErrorStructure(result));
    
    auto errorObj = result.getObject("error");
    ASSERT_NE(errorObj, nullptr);
    EXPECT_EQ(errorObj->getValue<std::string>("code"), "test_error");
    EXPECT_EQ(errorObj->getValue<std::string>("message"), "Test error message");
}

/**
 * Test invalid credentials error formatting
 * 
 * Ensures generic message that doesn't reveal whether username or password was incorrect.
 * 
 * Requirements: 12.1
 */
TEST_F(AuthErrorFormatterTest, FormatInvalidCredentialsError) {
    auto result = AuthErrorFormatter::formatInvalidCredentialsError();
    
    EXPECT_TRUE(hasErrorStructure(result));
    
    auto errorObj = result.getObject("error");
    ASSERT_NE(errorObj, nullptr);
    EXPECT_EQ(errorObj->getValue<std::string>("code"), "invalid_credentials");
    
    // Message should be generic
    std::string message = errorObj->getValue<std::string>("message");
    EXPECT_EQ(message, "Invalid username or password.");
    
    // Should not contain words like "username" or "password" alone
    EXPECT_NE(message.find("username or password"), std::string::npos);
}

/**
 * Test account locked error formatting
 * 
 * Should include specific details about when the account will be unlocked.
 * 
 * Requirements: 12.3
 */
TEST_F(AuthErrorFormatterTest, FormatAccountLockedError) {
    Poco::DateTime lockedUntil(2024, 12, 17, 10, 30, 0);
    auto result = AuthErrorFormatter::formatAccountLockedError(lockedUntil);
    
    EXPECT_TRUE(hasErrorStructure(result));
    
    auto errorObj = result.getObject("error");
    ASSERT_NE(errorObj, nullptr);
    EXPECT_EQ(errorObj->getValue<std::string>("code"), "account_locked");
    
    // Should have specific message about account being locked
    std::string message = errorObj->getValue<std::string>("message");
    EXPECT_NE(message.find("locked"), std::string::npos);
    
    // Should include locked_until timestamp
    EXPECT_TRUE(errorObj->has("locked_until"));
    std::string lockedUntilStr = errorObj->getValue<std::string>("locked_until");
    EXPECT_FALSE(lockedUntilStr.empty());
    
    // Verify it's in ISO 8601 format
    std::string expectedFormat = Poco::DateTimeFormatter::format(
        lockedUntil,
        Poco::DateTimeFormat::ISO8601_FORMAT
    );
    EXPECT_EQ(lockedUntilStr, expectedFormat);
}

/**
 * Test account disabled error formatting
 * 
 * Should provide specific message that the account is disabled.
 * 
 * Requirements: 12.3
 */
TEST_F(AuthErrorFormatterTest, FormatAccountDisabledError) {
    auto result = AuthErrorFormatter::formatAccountDisabledError();
    
    EXPECT_TRUE(hasErrorStructure(result));
    
    auto errorObj = result.getObject("error");
    ASSERT_NE(errorObj, nullptr);
    EXPECT_EQ(errorObj->getValue<std::string>("code"), "account_disabled");
    
    // Should have specific message about account being disabled
    std::string message = errorObj->getValue<std::string>("message");
    EXPECT_NE(message.find("disabled"), std::string::npos);
}

/**
 * Test rate limit error formatting
 * 
 * Should include retry-after time in seconds.
 * 
 * Requirements: 12.4
 */
TEST_F(AuthErrorFormatterTest, FormatRateLimitError) {
    int retryAfter = 900; // 15 minutes
    auto result = AuthErrorFormatter::formatRateLimitError(retryAfter);
    
    EXPECT_TRUE(hasErrorStructure(result));
    
    auto errorObj = result.getObject("error");
    ASSERT_NE(errorObj, nullptr);
    EXPECT_EQ(errorObj->getValue<std::string>("code"), "rate_limit_exceeded");
    
    // Should have message about too many attempts
    std::string message = errorObj->getValue<std::string>("message");
    EXPECT_NE(message.find("Too many"), std::string::npos);
    EXPECT_NE(message.find("15 minute"), std::string::npos);
    
    // Should include retry_after field
    EXPECT_TRUE(errorObj->has("retry_after"));
    EXPECT_EQ(errorObj->getValue<int>("retry_after"), retryAfter);
}

/**
 * Test rate limit error with seconds
 * 
 * Requirements: 12.4
 */
TEST_F(AuthErrorFormatterTest, FormatRateLimitErrorWithSeconds) {
    int retryAfter = 30; // 30 seconds
    auto result = AuthErrorFormatter::formatRateLimitError(retryAfter);
    
    auto errorObj = result.getObject("error");
    ASSERT_NE(errorObj, nullptr);
    
    // Should show seconds when less than a minute
    std::string message = errorObj->getValue<std::string>("message");
    EXPECT_NE(message.find("30 second"), std::string::npos);
    
    EXPECT_EQ(errorObj->getValue<int>("retry_after"), retryAfter);
}

/**
 * Test CSRF error formatting
 */
TEST_F(AuthErrorFormatterTest, FormatCSRFError) {
    auto result = AuthErrorFormatter::formatCSRFError();
    
    EXPECT_TRUE(hasErrorStructure(result));
    
    auto errorObj = result.getObject("error");
    ASSERT_NE(errorObj, nullptr);
    EXPECT_EQ(errorObj->getValue<std::string>("code"), "csrf_token_mismatch");
    
    // Should have message about security token
    std::string message = errorObj->getValue<std::string>("message");
    EXPECT_NE(message.find("token"), std::string::npos);
}

/**
 * Test status code mapping
 */
TEST_F(AuthErrorFormatterTest, GetStatusCodeForError) {
    EXPECT_EQ(AuthErrorFormatter::getStatusCodeForError("invalid_credentials"), 401);
    EXPECT_EQ(AuthErrorFormatter::getStatusCodeForError("account_locked"), 403);
    EXPECT_EQ(AuthErrorFormatter::getStatusCodeForError("account_disabled"), 403);
    EXPECT_EQ(AuthErrorFormatter::getStatusCodeForError("csrf_token_mismatch"), 403);
    EXPECT_EQ(AuthErrorFormatter::getStatusCodeForError("rate_limit_exceeded"), 429);
    EXPECT_EQ(AuthErrorFormatter::getStatusCodeForError("unknown_error"), 401); // Default
}

/**
 * Test that all error responses have consistent structure
 */
TEST_F(AuthErrorFormatterTest, ConsistentErrorStructure) {
    auto errors = {
        AuthErrorFormatter::formatInvalidCredentialsError(),
        AuthErrorFormatter::formatAccountDisabledError(),
        AuthErrorFormatter::formatCSRFError(),
        AuthErrorFormatter::formatRateLimitError(60),
        AuthErrorFormatter::formatAccountLockedError(Poco::DateTime())
    };
    
    for (const auto& error : errors) {
        // All should have success = false
        EXPECT_FALSE(error.getValue<bool>("success"));
        
        // All should have error object
        EXPECT_TRUE(error.has("error"));
        auto errorObj = error.getObject("error");
        ASSERT_NE(errorObj, nullptr);
        
        // All error objects should have code and message
        EXPECT_TRUE(errorObj->has("code"));
        EXPECT_TRUE(errorObj->has("message"));
        
        // Code and message should not be empty
        EXPECT_FALSE(errorObj->getValue<std::string>("code").empty());
        EXPECT_FALSE(errorObj->getValue<std::string>("message").empty());
    }
}
