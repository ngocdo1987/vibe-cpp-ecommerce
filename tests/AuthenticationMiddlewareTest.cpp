#include <gtest/gtest.h>
#include "AuthenticationMiddleware.h"
#include "AuthenticationService.h"
#include "UserIdentity.h"
#include "SessionManager.h"
#include "FileSessionStorage.h"
#include "CredentialValidator.h"
#include "UserRepository.h"
#include "PasswordHasher.h"
#include "RateLimiter.h"
#include "RememberMeTokenRepository.h"
#include "CSRFProtection.h"
#include "AuthEventDispatcher.h"
#include "Request.h"
#include "Response.h"
#include "DatabaseConnection.h"
#include <Poco/Net/HTTPServerRequest.h>
#include <Poco/Net/HTTPServerResponse.h>
#include <Poco/Net/HTTPRequestHandler.h>
#include <memory>
#include <sstream>

/**
 * Mock HTTP Server Request for testing
 */
class MockHTTPServerRequest : public Poco::Net::HTTPServerRequest {
public:
    MockHTTPServerRequest() : _istream(std::ios::in) {
        _method = "GET";
        _uri = "/protected";
    }
    
    void setMethod(const std::string& method) { _method = method; }
    void setURI(const std::string& uri) { _uri = uri; }
    void setHeader(const std::string& name, const std::string& value) {
        _headers[name] = value;
    }
    
    std::istream& stream() override { return _istream; }
    const Poco::Net::SocketAddress& clientAddress() const override {
        static Poco::Net::SocketAddress addr("127.0.0.1:8080");
        return addr;
    }
    const Poco::Net::SocketAddress& serverAddress() const override {
        static Poco::Net::SocketAddress addr("127.0.0.1:8080");
        return addr;
    }
    
    const std::string& getMethod() const { return _method; }
    const std::string& getURI() const { return _uri; }
    const std::string& getVersion() const { 
        static std::string version = "HTTP/1.1";
        return version;
    }
    
    bool has(const std::string& name) const {
        return _headers.find(name) != _headers.end();
    }
    
    const std::string& get(const std::string& name) const {
        auto it = _headers.find(name);
        if (it != _headers.end()) {
            return it->second;
        }
        static std::string empty;
        return empty;
    }
    
    NameValueCollection::ConstIterator begin() const {
        return _headers.begin();
    }
    
    NameValueCollection::ConstIterator end() const {
        return _headers.end();
    }
    
private:
    std::string _method;
    std::string _uri;
    std::istringstream _istream;
    Poco::Net::NameValueCollection _headers;
};

/**
 * Mock HTTP Server Response for testing
 */
class MockHTTPServerResponse : public Poco::Net::HTTPServerResponse {
public:
    MockHTTPServerResponse() : _ostream(std::ios::out), _status(200) {}
    
    void sendContinue() override {}
    std::ostream& send() override { return _ostream; }
    void sendFile(const std::string&, const std::string&) override {}
    void sendBuffer(const void*, std::size_t) override {}
    void redirect(const std::string& uri, HTTPStatus status = HTTP_FOUND) override {
        _redirectUri = uri;
        _status = status;
    }
    void requireAuthentication(const std::string&) override {}
    
    void setStatus(HTTPStatus status) { _status = status; }
    void setReason(const std::string& reason) { _reason = reason; }
    HTTPStatus getStatus() const { return _status; }
    const std::string& getReason() const { return _reason; }
    
    void setContentLength(std::streamsize) override {}
    void setContentType(const std::string&) override {}
    void setChunkedTransferEncoding(bool) override {}
    
    void set(const std::string& name, const std::string& value) {
        _headers[name] = value;
    }
    
    std::string getRedirectUri() const { return _redirectUri; }
    std::string getOutput() const { return _ostream.str(); }
    
private:
    std::ostringstream _ostream;
    HTTPStatus _status;
    std::string _reason;
    std::string _redirectUri;
    Poco::Net::NameValueCollection _headers;
};

/**
 * Test fixture for AuthenticationMiddleware
 */
class AuthenticationMiddlewareTest : public ::testing::Test {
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
                locked_until DATETIME NULL
            )
        )");
        
        // Create session storage
        sessionStorage = std::make_shared<FileSessionStorage>("./test_sessions");
        sessionMgr = std::make_shared<SessionManager>(sessionStorage, 3600);
        
        // Create authentication components
        hasher = std::make_shared<PasswordHasher>(PasswordHasher::Algorithm::BCRYPT, 4);
        userRepo = std::make_shared<UserRepository>(db);
        validator = std::make_shared<CredentialValidator>(userRepo, hasher);
        rateLimiter = std::make_shared<RateLimiter>(db);
        
        // Create remember-me token repository
        db->execute(R"(
            CREATE TABLE remember_me_tokens (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                user_id INTEGER NOT NULL,
                token_hash VARCHAR(255) NOT NULL,
                expires_at DATETIME NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )");
        tokenRepo = std::make_shared<PocoWebFramework::RememberMeTokenRepository>(db, hasher);
        
        // Create CSRF protection
        csrfProtection = std::make_shared<PocoWebFramework::CSRFProtection>();
        
        // Create event dispatcher
        eventDispatcher = std::make_shared<PocoWebFramework::AuthEventDispatcher>();
        
        // Create authentication service
        authService = std::make_shared<AuthenticationService>(
            validator, sessionMgr, rateLimiter, tokenRepo, csrfProtection, eventDispatcher
        );
        
        // Create middleware
        middleware = std::make_shared<AuthenticationMiddleware>(authService, sessionMgr, "/login");
        
        // Create test user
        UserIdentity testUser(1, "testuser", "test@example.com");
        std::string passwordHash = hasher->hash("password123");
        userRepo->create(testUser, passwordHash);
    }
    
    void TearDown() override {
        // Clean up test sessions
        // Note: In a real implementation, we'd clean up the test_sessions directory
    }
    
    std::shared_ptr<DatabaseConnection> db;
    std::shared_ptr<FileSessionStorage> sessionStorage;
    std::shared_ptr<SessionManager> sessionMgr;
    std::shared_ptr<PasswordHasher> hasher;
    std::shared_ptr<UserRepository> userRepo;
    std::shared_ptr<CredentialValidator> validator;
    std::shared_ptr<RateLimiter> rateLimiter;
    std::shared_ptr<PocoWebFramework::RememberMeTokenRepository> tokenRepo;
    std::shared_ptr<PocoWebFramework::CSRFProtection> csrfProtection;
    std::shared_ptr<PocoWebFramework::AuthEventDispatcher> eventDispatcher;
    std::shared_ptr<AuthenticationService> authService;
    std::shared_ptr<AuthenticationMiddleware> middleware;
};

/**
 * Test: Unauthenticated request is rejected with 401
 * Requirements: 6.4
 */
TEST_F(AuthenticationMiddlewareTest, UnauthenticatedRequestRejected) {
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Process request without authentication
    bool allowed = middleware->handleRequest(request, response);
    
    // Should be rejected
    EXPECT_FALSE(allowed);
    EXPECT_EQ(mockResp.getStatus(), Poco::Net::HTTPResponse::HTTP_UNAUTHORIZED);
}

/**
 * Test: Authenticated request proceeds with identity attached
 * Requirements: 6.2
 */
TEST_F(AuthenticationMiddlewareTest, AuthenticatedRequestProceeds) {
    // Create a session with authenticated user
    std::string sessionId = sessionMgr->start();
    Session session(sessionId, sessionMgr);
    session.set("user_id", 1);
    
    // Create request with session cookie
    MockHTTPServerRequest mockReq;
    mockReq.setHeader("Cookie", "PHPSESSID=" + sessionId);
    MockHTTPServerResponse mockResp;
    
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Process request
    bool allowed = middleware->handleRequest(request, response);
    
    // Should be allowed
    EXPECT_TRUE(allowed);
    
    // User identity should be attached to request
    auto user = AuthenticationMiddleware::getUser(request);
    EXPECT_NE(user, nullptr);
    EXPECT_EQ(user->getId(), 1);
    EXPECT_EQ(user->getUsername(), "testuser");
}

/**
 * Test: Disabled account is rejected with 403
 * Requirements: 6.5, 10.1
 */
TEST_F(AuthenticationMiddlewareTest, DisabledAccountRejected) {
    // Create a session with authenticated user
    std::string sessionId = sessionMgr->start();
    Session session(sessionId, sessionMgr);
    session.set("user_id", 1);
    
    // Disable the user account
    userRepo->updateAccountState(1, true, false, true);
    
    // Create request with session cookie
    MockHTTPServerRequest mockReq;
    mockReq.setHeader("Cookie", "PHPSESSID=" + sessionId);
    MockHTTPServerResponse mockResp;
    
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Process request
    bool allowed = middleware->handleRequest(request, response);
    
    // Should be rejected
    EXPECT_FALSE(allowed);
    EXPECT_EQ(mockResp.getStatus(), Poco::Net::HTTPResponse::HTTP_FORBIDDEN);
}

/**
 * Test: Optional authentication allows unauthenticated requests
 */
TEST_F(AuthenticationMiddlewareTest, OptionalAuthenticationAllowsUnauthenticated) {
    // Configure middleware to not require authentication
    middleware->requireAuth(false);
    
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Process request without authentication
    bool allowed = middleware->handleRequest(request, response);
    
    // Should be allowed
    EXPECT_TRUE(allowed);
    
    // User identity should be nullptr
    auto user = AuthenticationMiddleware::getUser(request);
    EXPECT_EQ(user, nullptr);
}

/**
 * Test: getUser returns nullptr for unauthenticated request
 * Requirements: 6.2
 */
TEST_F(AuthenticationMiddlewareTest, GetUserReturnsNullForUnauthenticated) {
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    
    PocoWebFramework::Request request(mockReq);
    
    // Get user without authentication
    auto user = AuthenticationMiddleware::getUser(request);
    
    // Should be nullptr
    EXPECT_EQ(user, nullptr);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
