#include <gtest/gtest.h>
#include "FrameworkException.h"

// Test FrameworkException base class
TEST(FrameworkExceptionTest, BaseExceptionWithDefaultStatusCode) {
    FrameworkException ex("Test error");
    
    EXPECT_STREQ(ex.what(), "Test error");
    EXPECT_EQ(ex.statusCode(), 500);
}

TEST(FrameworkExceptionTest, BaseExceptionWithCustomStatusCode) {
    FrameworkException ex("Custom error", 418);
    
    EXPECT_STREQ(ex.what(), "Custom error");
    EXPECT_EQ(ex.statusCode(), 418);
}

// Test NotFoundException
TEST(FrameworkExceptionTest, NotFoundException) {
    NotFoundException ex("Resource not found");
    
    EXPECT_STREQ(ex.what(), "Resource not found");
    EXPECT_EQ(ex.statusCode(), 404);
}

// Test ValidationException
TEST(FrameworkExceptionTest, ValidationException) {
    ValidationException ex("Validation failed");
    
    EXPECT_STREQ(ex.what(), "Validation failed");
    EXPECT_EQ(ex.statusCode(), 422);
}

// Test UnauthorizedException
TEST(FrameworkExceptionTest, UnauthorizedException) {
    UnauthorizedException ex("Authentication required");
    
    EXPECT_STREQ(ex.what(), "Authentication required");
    EXPECT_EQ(ex.statusCode(), 401);
}

// Test ForbiddenException
TEST(FrameworkExceptionTest, ForbiddenException) {
    ForbiddenException ex("Access denied");
    
    EXPECT_STREQ(ex.what(), "Access denied");
    EXPECT_EQ(ex.statusCode(), 403);
}

// Test exception inheritance
TEST(FrameworkExceptionTest, ExceptionInheritance) {
    try {
        throw NotFoundException("Not found");
    } catch (const FrameworkException& ex) {
        EXPECT_STREQ(ex.what(), "Not found");
        EXPECT_EQ(ex.statusCode(), 404);
    } catch (...) {
        FAIL() << "Should catch as FrameworkException";
    }
}

// Test std::exception inheritance
TEST(FrameworkExceptionTest, StdExceptionInheritance) {
    try {
        throw ValidationException("Invalid input");
    } catch (const std::exception& ex) {
        EXPECT_STREQ(ex.what(), "Invalid input");
    } catch (...) {
        FAIL() << "Should catch as std::exception";
    }
}

// Test AuthenticationException base class
TEST(FrameworkExceptionTest, AuthenticationException) {
    AuthenticationException ex("Auth error");
    
    EXPECT_STREQ(ex.what(), "Auth error");
    EXPECT_EQ(ex.statusCode(), 401);
}

TEST(FrameworkExceptionTest, AuthenticationExceptionWithCustomStatusCode) {
    AuthenticationException ex("Custom auth error", 403);
    
    EXPECT_STREQ(ex.what(), "Custom auth error");
    EXPECT_EQ(ex.statusCode(), 403);
}

// Test InvalidCredentialsException
TEST(FrameworkExceptionTest, InvalidCredentialsException) {
    InvalidCredentialsException ex;
    
    EXPECT_STREQ(ex.what(), "Invalid credentials");
    EXPECT_EQ(ex.statusCode(), 401);
}

// Test AccountLockedException
TEST(FrameworkExceptionTest, AccountLockedException) {
    Poco::DateTime lockedUntil(2024, 12, 17, 10, 30, 0);
    AccountLockedException ex(lockedUntil);
    
    EXPECT_STREQ(ex.what(), "Account is locked");
    EXPECT_EQ(ex.statusCode(), 403);
    EXPECT_EQ(ex.getLockedUntil().year(), 2024);
    EXPECT_EQ(ex.getLockedUntil().month(), 12);
    EXPECT_EQ(ex.getLockedUntil().day(), 17);
    EXPECT_EQ(ex.getLockedUntil().hour(), 10);
    EXPECT_EQ(ex.getLockedUntil().minute(), 30);
}

// Test AccountDisabledException
TEST(FrameworkExceptionTest, AccountDisabledException) {
    AccountDisabledException ex;
    
    EXPECT_STREQ(ex.what(), "Account is disabled");
    EXPECT_EQ(ex.statusCode(), 403);
}

// Test RateLimitExceededException
TEST(FrameworkExceptionTest, RateLimitExceededException) {
    RateLimitExceededException ex(900);
    
    EXPECT_STREQ(ex.what(), "Too many login attempts");
    EXPECT_EQ(ex.statusCode(), 429);
    EXPECT_EQ(ex.getRetryAfter(), 900);
}

// Test CSRFTokenMismatchException
TEST(FrameworkExceptionTest, CSRFTokenMismatchException) {
    CSRFTokenMismatchException ex;
    
    EXPECT_STREQ(ex.what(), "CSRF token mismatch");
    EXPECT_EQ(ex.statusCode(), 403);
}

// Test authentication exception inheritance
TEST(FrameworkExceptionTest, AuthenticationExceptionInheritance) {
    try {
        throw InvalidCredentialsException();
    } catch (const AuthenticationException& ex) {
        EXPECT_STREQ(ex.what(), "Invalid credentials");
        EXPECT_EQ(ex.statusCode(), 401);
    } catch (...) {
        FAIL() << "Should catch as AuthenticationException";
    }
}

// Test authentication exception as FrameworkException
TEST(FrameworkExceptionTest, AuthenticationExceptionAsFrameworkException) {
    try {
        throw RateLimitExceededException(600);
    } catch (const FrameworkException& ex) {
        EXPECT_STREQ(ex.what(), "Too many login attempts");
        EXPECT_EQ(ex.statusCode(), 429);
    } catch (...) {
        FAIL() << "Should catch as FrameworkException";
    }
}

// Test AuthorizationException base class
TEST(FrameworkExceptionTest, AuthorizationException) {
    AuthorizationException ex("Authorization error");
    
    EXPECT_STREQ(ex.what(), "Authorization error");
    EXPECT_EQ(ex.statusCode(), 403);
}

TEST(FrameworkExceptionTest, AuthorizationExceptionWithCustomStatusCode) {
    AuthorizationException ex("Custom authorization error", 500);
    
    EXPECT_STREQ(ex.what(), "Custom authorization error");
    EXPECT_EQ(ex.statusCode(), 500);
}

// Test InsufficientPermissionsException
TEST(FrameworkExceptionTest, InsufficientPermissionsException) {
    InsufficientPermissionsException ex("posts.delete");
    
    EXPECT_STREQ(ex.what(), "Insufficient permissions");
    EXPECT_EQ(ex.statusCode(), 403);
    EXPECT_EQ(ex.getPermission(), "posts.delete");
}

TEST(FrameworkExceptionTest, InsufficientPermissionsExceptionWithoutPermission) {
    InsufficientPermissionsException ex;
    
    EXPECT_STREQ(ex.what(), "Insufficient permissions");
    EXPECT_EQ(ex.statusCode(), 403);
    EXPECT_EQ(ex.getPermission(), "");
}

// Test ResourceNotFoundException
TEST(FrameworkExceptionTest, ResourceNotFoundException) {
    ResourceNotFoundException ex("posts", 123);
    
    EXPECT_STREQ(ex.what(), "Resource not found");
    EXPECT_EQ(ex.statusCode(), 404);
    EXPECT_EQ(ex.getResourceType(), "posts");
    EXPECT_EQ(ex.getResourceId(), 123);
}

// Test PolicyEvaluationException
TEST(FrameworkExceptionTest, PolicyEvaluationException) {
    PolicyEvaluationException ex("business_hours", "Invalid time format");
    
    EXPECT_STREQ(ex.what(), "Policy evaluation failed: Invalid time format");
    EXPECT_EQ(ex.statusCode(), 500);
    EXPECT_EQ(ex.getPolicyName(), "business_hours");
}

// Test authorization exception inheritance
TEST(FrameworkExceptionTest, AuthorizationExceptionInheritance) {
    try {
        throw InsufficientPermissionsException("admin.access");
    } catch (const AuthorizationException& ex) {
        EXPECT_STREQ(ex.what(), "Insufficient permissions");
        EXPECT_EQ(ex.statusCode(), 403);
    } catch (...) {
        FAIL() << "Should catch as AuthorizationException";
    }
}

// Test authorization exception as FrameworkException
TEST(FrameworkExceptionTest, AuthorizationExceptionAsFrameworkException) {
    try {
        throw PolicyEvaluationException("custom_policy", "Evaluation error");
    } catch (const FrameworkException& ex) {
        EXPECT_STREQ(ex.what(), "Policy evaluation failed: Evaluation error");
        EXPECT_EQ(ex.statusCode(), 500);
    } catch (...) {
        FAIL() << "Should catch as FrameworkException";
    }
}

// Test distinguishing between authentication and authorization errors
TEST(FrameworkExceptionTest, AuthenticationVsAuthorizationErrors) {
    // Authentication error (401)
    UnauthorizedException authNEx("Not authenticated");
    EXPECT_EQ(authNEx.statusCode(), 401);
    
    // Authorization error (403)
    InsufficientPermissionsException authZEx("posts.delete");
    EXPECT_EQ(authZEx.statusCode(), 403);
    
    // Verify they are different status codes
    EXPECT_NE(authNEx.statusCode(), authZEx.statusCode());
}
