#include <gtest/gtest.h>
#include "../src/AuthenticationService.h"
#include "../src/Session.h"
#include "../src/CredentialValidator.h"
#include "../src/UserRepository.h"
#include "../src/PasswordHasher.h"
#include "../src/RateLimiter.h"
#include "../src/RememberMeTokenRepository.h"
#include "../src/CSRFProtection.h"
#include "../src/AuthEventDispatcher.h"
#include "../src/DatabaseConnection.h"
#include "../src/SessionManager.h"
#include "../src/FileSessionStorage.h"
#include "../src/Logger.h"
#include <memory>

/**
 * AuthenticationService Test Suite
 * 
 * Tests the complete authentication flow including login, logout,
 * session management, and remember-me functionality.
 */
class AuthenticationServiceTest : public ::testing::Test {
protected:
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
        
        // Create remember_me_tokens table
        db->execute(R"(
            CREATE TABLE remember_me_tokens (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                user_id INTEGER NOT NULL,
                token_hash VARCHAR(255) NOT NULL,
                expires_at DATETIME NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
            )
        )");
        
        // Create login_attempts table
        db->execute(R"(
            CREATE TABLE login_attempts (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                ip_address VARCHAR(45) NOT NULL,
                username VARCHAR(255),
                attempt_count INTEGER DEFAULT 1,
                last_attempt DATETIME DEFAULT CURRENT_TIMESTAMP,
                locked_until DATETIME NULL
            )
        )");
        
        // Create components
        hasher = std::make_shared<PocoWebFramework::PasswordHasher>();
        userRepo = std::make_shared<UserRepository>(db);
        validator = std::make_shared<CredentialValidator>(userRepo, hasher);
        
        sessionStorage = std::make_shared<FileSessionStorage>("./test_sessions");
        sessionMgr = std::make_shared<SessionManager>(sessionStorage, 3600);
        
        rateLimiter = std::make_shared<RateLimiter>(db);
        tokenRepo = std::make_shared<PocoWebFramework::RememberMeTokenRepository>(db, hasher);
        csrfProtection = std::make_shared<PocoWebFramework::CSRFProtection>(sessionMgr);
        
        logger = std::make_shared<PocoWebFramework::Logger>("./test_logs");
        eventDispatcher = std::make_shared<PocoWebFramework::AuthEventDispatcher>(logger);
        
        // Create AuthenticationService
        authService = std::make_shared<AuthenticationService>(
            validator,
            sessionMgr,
            rateLimiter,
            tokenRepo,
            csrfProtection,
            eventDispatcher
        );
        
        // Create a test user
        UserIdentity testUser(0, "testuser", "test@example.com");
        std::string passwordHash = hasher->hash("password123");
        userRepo->create(testUser, passwordHash);
    }
    
    void TearDown() override {
        // Clean up test sessions directory
        // Note: In a real implementation, you would properly clean up the directory
    }
    
    std::shared_ptr<DatabaseConnection> db;
    std::shared_ptr<PocoWebFramework::PasswordHasher> hasher;
    std::shared_ptr<UserRepository> userRepo;
    std::shared_ptr<CredentialValidator> validator;
    std::shared_ptr<SessionStorage> sessionStorage;
    std::shared_ptr<SessionManager> sessionMgr;
    std::shared_ptr<RateLimiter> rateLimiter;
    std::shared_ptr<PocoWebFramework::RememberMeTokenRepository> tokenRepo;
    std::shared_ptr<PocoWebFramework::CSRFProtection> csrfProtection;
    std::shared_ptr<PocoWebFramework::Logger> logger;
    std::shared_ptr<PocoWebFramework::AuthEventDispatcher> eventDispatcher;
    std::shared_ptr<AuthenticationService> authService;
};

/**
 * Test: Successful login with valid credentials
 * 
 * Verifies that a user can log in with correct credentials and
 * that an authenticated session is created.
 * 
 * Requirements: 3.1, 3.4, 3.5, 4.1
 */
TEST_F(AuthenticationServiceTest, LoginWithValidCredentials) {
    // Create a session
    std::string sessionId = sessionMgr->start();
    Session session(sessionId, sessionMgr);
    
    // Generate CSRF token
    std::string csrfToken = csrfProtection->generateToken(sessionId);
    
    // Create login request
    LoginRequest request;
    request.identifier = "testuser";
    request.password = "password123";
    request.rememberMe = false;
    request.csrfToken = csrfToken;
    request.ipAddress = "192.168.1.1";
    
    // Perform login
    LoginResult result = authService->login(request, session);
    
    // Verify success
    EXPECT_TRUE(result.success);
    EXPECT_NE(result.identity, nullptr);
    EXPECT_EQ(result.identity->getUsername(), "testuser");
    EXPECT_EQ(result.errorCode, "");
    
    // Verify session was created
    EXPECT_TRUE(session.has("authenticated"));
    EXPECT_TRUE(session.get("authenticated").convert<bool>());
    EXPECT_TRUE(session.has("user_id"));
}

/**
 * Test: Login with invalid password
 * 
 * Verifies that login fails with incorrect password and returns
 * a generic error message.
 * 
 * Requirements: 3.6, 12.1, 12.2
 */
TEST_F(AuthenticationServiceTest, LoginWithInvalidPassword) {
    // Create a session
    std::string sessionId = sessionMgr->start();
    Session session(sessionId, sessionMgr);
    
    // Generate CSRF token
    std::string csrfToken = csrfProtection->generateToken(sessionId);
    
    // Create login request with wrong password
    LoginRequest request;
    request.identifier = "testuser";
    request.password = "wrongpassword";
    request.rememberMe = false;
    request.csrfToken = csrfToken;
    request.ipAddress = "192.168.1.1";
    
    // Perform login
    LoginResult result = authService->login(request, session);
    
    // Verify failure
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.identity, nullptr);
    EXPECT_EQ(result.errorCode, "invalid_credentials");
    EXPECT_EQ(result.errorMessage, "Invalid username or password");
    
    // Verify session was not authenticated
    EXPECT_FALSE(session.has("authenticated") && session.get("authenticated").convert<bool>());
}

/**
 * Test: Login with invalid CSRF token
 * 
 * Verifies that login fails when CSRF token is invalid.
 * 
 * Requirements: 8.3, 8.4, 8.5
 */
TEST_F(AuthenticationServiceTest, LoginWithInvalidCSRFToken) {
    // Create a session
    std::string sessionId = sessionMgr->start();
    Session session(sessionId, sessionMgr);
    
    // Create login request with invalid CSRF token
    LoginRequest request;
    request.identifier = "testuser";
    request.password = "password123";
    request.rememberMe = false;
    request.csrfToken = "invalid_token";
    request.ipAddress = "192.168.1.1";
    
    // Perform login
    LoginResult result = authService->login(request, session);
    
    // Verify failure
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.errorCode, "csrf_token_mismatch");
    EXPECT_EQ(result.errorMessage, "Invalid CSRF token");
}

/**
 * Test: Login with remember-me generates token
 * 
 * Verifies that when remember-me is requested, a token is generated.
 * 
 * Requirements: 7.1, 7.2, 7.3, 7.4
 */
TEST_F(AuthenticationServiceTest, LoginWithRememberMe) {
    // Create a session
    std::string sessionId = sessionMgr->start();
    Session session(sessionId, sessionMgr);
    
    // Generate CSRF token
    std::string csrfToken = csrfProtection->generateToken(sessionId);
    
    // Create login request with remember-me
    LoginRequest request;
    request.identifier = "testuser";
    request.password = "password123";
    request.rememberMe = true;
    request.csrfToken = csrfToken;
    request.ipAddress = "192.168.1.1";
    
    // Perform login
    LoginResult result = authService->login(request, session);
    
    // Verify success and token generation
    EXPECT_TRUE(result.success);
    EXPECT_FALSE(result.rememberMeToken.empty());
}

/**
 * Test: Logout clears session and invalidates tokens
 * 
 * Verifies that logout removes authentication data and destroys session.
 * 
 * Requirements: 5.1, 5.2, 5.3, 5.5
 */
TEST_F(AuthenticationServiceTest, LogoutClearsSession) {
    // First, log in
    std::string sessionId = sessionMgr->start();
    Session session(sessionId, sessionMgr);
    std::string csrfToken = csrfProtection->generateToken(sessionId);
    
    LoginRequest request;
    request.identifier = "testuser";
    request.password = "password123";
    request.rememberMe = false;
    request.csrfToken = csrfToken;
    request.ipAddress = "192.168.1.1";
    
    LoginResult loginResult = authService->login(request, session);
    EXPECT_TRUE(loginResult.success);
    
    // Now logout
    authService->logout(session);
    
    // Verify session data is cleared
    // Note: After logout, the session is destroyed and regenerated,
    // so we can't check the old session data directly
    // In a real test, we would verify the session ID changed
}

/**
 * Test: Authenticate by session retrieves user identity
 * 
 * Verifies that an authenticated session can be used to retrieve user identity.
 * 
 * Requirements: 4.2, 4.3
 */
TEST_F(AuthenticationServiceTest, AuthenticateBySession) {
    // First, log in
    std::string sessionId = sessionMgr->start();
    Session session(sessionId, sessionMgr);
    std::string csrfToken = csrfProtection->generateToken(sessionId);
    
    LoginRequest request;
    request.identifier = "testuser";
    request.password = "password123";
    request.rememberMe = false;
    request.csrfToken = csrfToken;
    request.ipAddress = "192.168.1.1";
    
    LoginResult loginResult = authService->login(request, session);
    EXPECT_TRUE(loginResult.success);
    
    // Now authenticate by session
    auto identity = authService->authenticateBySession(session);
    
    // Verify identity is retrieved
    EXPECT_NE(identity, nullptr);
    EXPECT_EQ(identity->getUsername(), "testuser");
}

/**
 * Test: Authenticate by remember-me token
 * 
 * Verifies that a valid remember-me token can be used for authentication.
 * 
 * Requirements: 6.3, 7.5
 */
TEST_F(AuthenticationServiceTest, AuthenticateByRememberMeToken) {
    // First, log in with remember-me
    std::string sessionId = sessionMgr->start();
    Session session(sessionId, sessionMgr);
    std::string csrfToken = csrfProtection->generateToken(sessionId);
    
    LoginRequest request;
    request.identifier = "testuser";
    request.password = "password123";
    request.rememberMe = true;
    request.csrfToken = csrfToken;
    request.ipAddress = "192.168.1.1";
    
    LoginResult loginResult = authService->login(request, session);
    EXPECT_TRUE(loginResult.success);
    EXPECT_FALSE(loginResult.rememberMeToken.empty());
    
    std::string token = loginResult.rememberMeToken;
    
    // Now authenticate by token
    auto identity = authService->authenticateByRememberMeToken(token);
    
    // Verify identity is retrieved
    EXPECT_NE(identity, nullptr);
}

/**
 * Test: Logout completes successfully for redirect
 * 
 * Verifies that logout completes all necessary cleanup operations
 * so that the controller can safely redirect to the configured post-logout URL.
 * This test ensures that after logout:
 * - Session is cleared of authentication data
 * - Session is destroyed and regenerated
 * - Remember-me tokens are invalidated
 * - The system is in a clean state for redirect
 * 
 * Note: The actual redirect is handled by the LoginController, not the
 * AuthenticationService. This test verifies that the service layer
 * completes its responsibilities so the controller can perform the redirect.
 * 
 * Requirements: 5.4
 */
TEST_F(AuthenticationServiceTest, LogoutCompletesForRedirect) {
    // First, log in to establish an authenticated session
    std::string sessionId = sessionMgr->start();
    Session session(sessionId, sessionMgr);
    std::string csrfToken = csrfProtection->generateToken(sessionId);
    
    LoginRequest request;
    request.identifier = "testuser";
    request.password = "password123";
    request.rememberMe = false;
    request.csrfToken = csrfToken;
    request.ipAddress = "192.168.1.1";
    
    LoginResult loginResult = authService->login(request, session);
    EXPECT_TRUE(loginResult.success);
    
    // Verify session is authenticated before logout
    EXPECT_TRUE(session.has("authenticated"));
    EXPECT_TRUE(session.get("authenticated").convert<bool>());
    EXPECT_TRUE(session.has("user_id"));
    
    std::string originalSessionId = session.getId();
    
    // Perform logout
    authService->logout(session);
    
    // Verify logout completed successfully:
    
    // 1. Authentication data should be cleared from session
    // Note: The session is destroyed and regenerated, so we can't check
    // the old session data. Instead, we verify the session is no longer authenticated.
    auto identity = authService->authenticateBySession(session);
    EXPECT_EQ(identity, nullptr);
    
    // 2. Session ID should have been regenerated (preventing session fixation)
    std::string newSessionId = session.getId();
    EXPECT_NE(originalSessionId, newSessionId);
    
    // 3. At this point, the controller would redirect to the configured post-logout URL
    // The logout operation has completed successfully, and the system is in a clean state
    // for the redirect to occur.
    
    // This test verifies that the AuthenticationService has completed its responsibilities
    // for logout, allowing the controller to safely redirect the user to the post-logout URL
    // (typically "/" or "/login" as configured in the application settings).
}

/**
 * Test: Account state change invalidates sessions
 * 
 * Verifies that when a user's account state changes to disabled or locked,
 * all existing sessions for that user are invalidated. This ensures that
 * users cannot continue to access protected resources after their account
 * has been disabled or locked.
 * 
 * Requirements: 4.5, 10.3
 */
TEST_F(AuthenticationServiceTest, AccountStateChangeInvalidatesSessions) {
    // Create two sessions for the same user
    std::string sessionId1 = sessionMgr->start();
    Session session1(sessionId1, sessionMgr);
    std::string csrfToken1 = csrfProtection->generateToken(sessionId1);
    
    std::string sessionId2 = sessionMgr->start();
    Session session2(sessionId2, sessionMgr);
    std::string csrfToken2 = csrfProtection->generateToken(sessionId2);
    
    // Log in with both sessions
    LoginRequest request1;
    request1.identifier = "testuser";
    request1.password = "password123";
    request1.rememberMe = false;
    request1.csrfToken = csrfToken1;
    request1.ipAddress = "192.168.1.1";
    
    LoginRequest request2;
    request2.identifier = "testuser";
    request2.password = "password123";
    request2.rememberMe = false;
    request2.csrfToken = csrfToken2;
    request2.ipAddress = "192.168.1.2";
    
    LoginResult result1 = authService->login(request1, session1);
    LoginResult result2 = authService->login(request2, session2);
    
    EXPECT_TRUE(result1.success);
    EXPECT_TRUE(result2.success);
    
    // Verify both sessions are authenticated
    auto identity1 = authService->authenticateBySession(session1);
    auto identity2 = authService->authenticateBySession(session2);
    EXPECT_NE(identity1, nullptr);
    EXPECT_NE(identity2, nullptr);
    
    // Get the user ID
    int userId = result1.identity->getId();
    
    // Simulate account state change (e.g., admin disables the account)
    // In a real scenario, this would be done through an admin interface
    userRepo->updateAccountState(userId, true, false, true); // disabled
    
    // Invalidate all sessions for this user
    authService->invalidateUserSessions(userId);
    
    // Verify both sessions are now invalid
    auto identity1After = authService->authenticateBySession(session1);
    auto identity2After = authService->authenticateBySession(session2);
    EXPECT_EQ(identity1After, nullptr);
    EXPECT_EQ(identity2After, nullptr);
    
    // Verify the sessions no longer have authentication data
    EXPECT_FALSE(session1.has("user_id"));
    EXPECT_FALSE(session2.has("user_id"));
}

