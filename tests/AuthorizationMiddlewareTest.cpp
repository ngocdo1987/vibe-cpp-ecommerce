#include <gtest/gtest.h>
#include "AuthorizationMiddleware.h"
#include "AuthorizationEngine.h"
#include "PermissionRepository.h"
#include "PolicyEngine.h"
#include "AuthorizationCache.h"
#include "AuthorizationAuditor.h"
#include "DatabaseConnection.h"
#include "Request.h"
#include "Response.h"
#include "UserIdentity.h"
#include <Poco/Net/HTTPServerRequest.h>
#include <Poco/Net/HTTPServerResponse.h>
#include <Poco/Net/HTTPRequestHandler.h>
#include <memory>
#include <sstream>

/**
 * AuthorizationMiddleware Test Suite
 * 
 * Tests for the AuthorizationMiddleware class that verifies:
 * - Middleware checks permissions before controller
 * - Unauthorized requests are rejected with 403
 * - Authorized requests proceed to controller
 * - AND/OR logic for multiple permissions
 * - Ownership-based authorization with route parameter extraction
 * - Unprotected routes allow all authenticated users
 * 
 * Requirements: 6.1, 6.2, 6.3, 6.4, 6.5, 7.2, 7.3, 7.4
 */

// Mock HTTP request/response for testing
class MockHTTPServerRequest : public Poco::Net::HTTPServerRequest {
public:
    MockHTTPServerRequest() : _istream(std::cin) {}
    
    std::istream& stream() override { return _istream; }
    const Poco::Net::SocketAddress& clientAddress() const override {
        static Poco::Net::SocketAddress addr("127.0.0.1:8080");
        return addr;
    }
    const Poco::Net::SocketAddress& serverAddress() const override {
        static Poco::Net::SocketAddress addr("127.0.0.1:8080");
        return addr;
    }
    
private:
    std::istream& _istream;
};

class MockHTTPServerResponse : public Poco::Net::HTTPServerResponse {
public:
    MockHTTPServerResponse() : _ostream(_buffer) {}
    
    std::ostream& send() override { return _ostream; }
    
    std::string getBody() const { return _buffer.str(); }
    
private:
    std::ostringstream _buffer;
    std::ostream& _ostream;
};

// Test fixture
class AuthorizationMiddlewareTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create in-memory database
        db = std::make_shared<DatabaseConnection>(":memory:");
        
        // Create authorization tables
        createAuthorizationTables();
        
        // Create authorization components
        permRepo = std::make_shared<PermissionRepository>(db);
        policyEngine = std::make_shared<PolicyEngine>();
        cache = std::make_shared<AuthorizationCache>(300, 10000);
        auditor = std::make_shared<AuthorizationAuditor>(db, true, false);
        authzEngine = std::make_shared<AuthorizationEngine>(permRepo, policyEngine, cache, auditor);
        
        // Create middleware
        middleware = std::make_shared<AuthorizationMiddleware>(authzEngine);
    }
    
    void createAuthorizationTables() {
        db->execute(R"(
            CREATE TABLE roles (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name VARCHAR(255) UNIQUE NOT NULL,
                description TEXT,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )");
        
        db->execute(R"(
            CREATE TABLE permissions (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name VARCHAR(255) UNIQUE NOT NULL,
                description TEXT,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )");
        
        db->execute(R"(
            CREATE TABLE role_permissions (
                role_id INTEGER NOT NULL,
                permission_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (role_id, permission_id),
                FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE,
                FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
            )
        )");
        
        db->execute(R"(
            CREATE TABLE user_roles (
                user_id INTEGER NOT NULL,
                role_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (user_id, role_id),
                FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE
            )
        )");
        
        db->execute(R"(
            CREATE TABLE user_permissions (
                user_id INTEGER NOT NULL,
                permission_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (user_id, permission_id),
                FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
            )
        )");
        
        db->execute(R"(
            CREATE TABLE resource_ownership (
                resource_type VARCHAR(255) NOT NULL,
                resource_id INTEGER NOT NULL,
                owner_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (resource_type, resource_id)
            )
        )");
        
        db->execute(R"(
            CREATE TABLE authorization_audit_log (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                user_id INTEGER,
                username VARCHAR(255),
                permission VARCHAR(255) NOT NULL,
                resource_type VARCHAR(255),
                resource_id INTEGER,
                granted BOOLEAN NOT NULL,
                reason TEXT,
                ip_address VARCHAR(45),
                user_agent TEXT,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )");
    }
    
    std::shared_ptr<DatabaseConnection> db;
    std::shared_ptr<PermissionRepository> permRepo;
    std::shared_ptr<PolicyEngine> policyEngine;
    std::shared_ptr<AuthorizationCache> cache;
    std::shared_ptr<AuthorizationAuditor> auditor;
    std::shared_ptr<AuthorizationEngine> authzEngine;
    std::shared_ptr<AuthorizationMiddleware> middleware;
};

/**
 * Test: Unprotected route allows authenticated users
 * 
 * Verifies that when no permissions are configured, all authenticated
 * users can access the route.
 * 
 * Requirements: 7.4
 */
TEST_F(AuthorizationMiddlewareTest, UnprotectedRouteAllowsAuthenticatedUsers) {
    // Create mock request/response
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Attach authenticated user to request
    auto user = std::make_shared<UserIdentity>(1, "testuser", "test@example.com");
    request.setAttribute("authenticated_user", user);
    
    // No permissions configured (unprotected route)
    RoutePermissions perms;
    middleware->setPermissions(perms);
    
    // Should allow access
    bool result = middleware->handleRequest(request, response);
    
    EXPECT_TRUE(result);
}

/**
 * Test: Unauthenticated request is rejected
 * 
 * Verifies that requests without an authenticated user are rejected
 * with a 401 status code.
 * 
 * Requirements: 6.2
 */
TEST_F(AuthorizationMiddlewareTest, UnauthenticatedRequestRejected) {
    // Create mock request/response
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // No user attached to request
    
    // Configure permissions
    RoutePermissions perms;
    perms.requiredPermissions = {"posts.read"};
    middleware->setPermissions(perms);
    
    // Should reject with 401
    bool result = middleware->handleRequest(request, response);
    
    EXPECT_FALSE(result);
    EXPECT_EQ(response.getStatus(), 401);
}

/**
 * Test: Authorized user with permission proceeds
 * 
 * Verifies that users with required permissions are allowed to proceed.
 * 
 * Requirements: 6.3
 */
TEST_F(AuthorizationMiddlewareTest, AuthorizedUserProceeds) {
    // Create user with permission
    int userId = 1;
    auto role = permRepo->createRole("editor", "Content editor");
    permRepo->addPermissionToRole(role->getId(), Permission("posts.create"));
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Create mock request/response
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Attach authenticated user to request
    auto user = std::make_shared<UserIdentity>(userId, "testuser", "test@example.com");
    request.setAttribute("authenticated_user", user);
    
    // Configure permissions
    RoutePermissions perms;
    perms.requiredPermissions = {"posts.create"};
    middleware->setPermissions(perms);
    
    // Should allow access
    bool result = middleware->handleRequest(request, response);
    
    EXPECT_TRUE(result);
}

/**
 * Test: Unauthorized user is rejected with 403
 * 
 * Verifies that users without required permissions are rejected
 * with a 403 Forbidden status.
 * 
 * Requirements: 6.2, 9.1
 */
TEST_F(AuthorizationMiddlewareTest, UnauthorizedUserRejected) {
    // Create user without permission
    int userId = 1;
    
    // Create mock request/response
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Attach authenticated user to request
    auto user = std::make_shared<UserIdentity>(userId, "testuser", "test@example.com");
    request.setAttribute("authenticated_user", user);
    
    // Configure permissions
    RoutePermissions perms;
    perms.requiredPermissions = {"posts.delete"};
    middleware->setPermissions(perms);
    
    // Should reject with 403
    bool result = middleware->handleRequest(request, response);
    
    EXPECT_FALSE(result);
    EXPECT_EQ(response.getStatus(), 403);
}

/**
 * Test: Multiple permissions with AND logic
 * 
 * Verifies that when requireAll is true, the user must have ALL
 * required permissions.
 * 
 * Requirements: 6.4
 */
TEST_F(AuthorizationMiddlewareTest, MultiplePermissionsANDLogic) {
    // Create user with only one of two required permissions
    int userId = 1;
    auto role = permRepo->createRole("editor", "Content editor");
    permRepo->addPermissionToRole(role->getId(), Permission("posts.create"));
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Create mock request/response
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Attach authenticated user to request
    auto user = std::make_shared<UserIdentity>(userId, "testuser", "test@example.com");
    request.setAttribute("authenticated_user", user);
    
    // Configure permissions with AND logic
    RoutePermissions perms;
    perms.requiredPermissions = {"posts.create", "posts.publish"};
    perms.requireAll = true;  // AND logic
    middleware->setPermissions(perms);
    
    // Should reject because user doesn't have posts.publish
    bool result = middleware->handleRequest(request, response);
    
    EXPECT_FALSE(result);
    EXPECT_EQ(response.getStatus(), 403);
}

/**
 * Test: Multiple permissions with OR logic
 * 
 * Verifies that when requireAll is false, the user needs only ONE
 * of the required permissions.
 * 
 * Requirements: 6.5
 */
TEST_F(AuthorizationMiddlewareTest, MultiplePermissionsORLogic) {
    // Create user with one of two required permissions
    int userId = 1;
    auto role = permRepo->createRole("editor", "Content editor");
    permRepo->addPermissionToRole(role->getId(), Permission("posts.create"));
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Create mock request/response
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Attach authenticated user to request
    auto user = std::make_shared<UserIdentity>(userId, "testuser", "test@example.com");
    request.setAttribute("authenticated_user", user);
    
    // Configure permissions with OR logic
    RoutePermissions perms;
    perms.requiredPermissions = {"posts.create", "posts.publish"};
    perms.requireAll = false;  // OR logic
    middleware->setPermissions(perms);
    
    // Should allow because user has posts.create
    bool result = middleware->handleRequest(request, response);
    
    EXPECT_TRUE(result);
}

/**
 * Test: Ownership-based authorization with route parameters
 * 
 * Verifies that the middleware can extract resource IDs from route
 * parameters and check ownership.
 * 
 * Requirements: 7.3
 */
TEST_F(AuthorizationMiddlewareTest, OwnershipBasedAuthorization) {
    // Create user and resource ownership
    int userId = 1;
    int resourceId = 123;
    permRepo->setResourceOwner("posts", resourceId, userId);
    
    // Create mock request/response
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Attach authenticated user to request
    auto user = std::make_shared<UserIdentity>(userId, "testuser", "test@example.com");
    request.setAttribute("authenticated_user", user);
    
    // Attach route parameters to request
    std::map<std::string, std::string> routeParams;
    routeParams["id"] = std::to_string(resourceId);
    request.setAttribute("route_params", routeParams);
    
    // Configure ownership check
    RoutePermissions perms;
    perms.checkOwnership = true;
    perms.ownershipResourceType = "posts";
    perms.ownershipResourceIdParam = "id";
    middleware->setPermissions(perms);
    
    // Should allow because user owns the resource
    bool result = middleware->handleRequest(request, response);
    
    EXPECT_TRUE(result);
}

/**
 * Test: Non-owner is denied ownership-based access
 * 
 * Verifies that users who don't own a resource are denied access
 * when ownership checking is enabled.
 * 
 * Requirements: 7.3
 */
TEST_F(AuthorizationMiddlewareTest, NonOwnerDeniedOwnershipAccess) {
    // Create user and resource owned by different user
    int userId = 1;
    int ownerId = 2;
    int resourceId = 123;
    permRepo->setResourceOwner("posts", resourceId, ownerId);
    
    // Create mock request/response
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Attach authenticated user to request
    auto user = std::make_shared<UserIdentity>(userId, "testuser", "test@example.com");
    request.setAttribute("authenticated_user", user);
    
    // Attach route parameters to request
    std::map<std::string, std::string> routeParams;
    routeParams["id"] = std::to_string(resourceId);
    request.setAttribute("route_params", routeParams);
    
    // Configure ownership check
    RoutePermissions perms;
    perms.checkOwnership = true;
    perms.ownershipResourceType = "posts";
    perms.ownershipResourceIdParam = "id";
    middleware->setPermissions(perms);
    
    // Should deny because user doesn't own the resource
    bool result = middleware->handleRequest(request, response);
    
    EXPECT_FALSE(result);
    EXPECT_EQ(response.getStatus(), 403);
}

/**
 * Test: Get authorization engine
 * 
 * Verifies that controllers can access the authorization engine
 * for manual permission checks.
 */
TEST_F(AuthorizationMiddlewareTest, GetAuthorizationEngine) {
    auto engine = middleware->getEngine();
    
    EXPECT_NE(engine, nullptr);
    EXPECT_EQ(engine, authzEngine);
}

/**
 * Test: Authorization middleware executes after authentication
 * 
 * Verifies that authorization middleware depends on authentication
 * middleware having already executed and attached a user identity
 * to the request. This test ensures proper middleware ordering.
 * 
 * The test demonstrates that:
 * 1. Authorization middleware expects an authenticated user in the request
 * 2. Without authentication (no user attached), authorization returns 401
 * 3. With authentication (user attached), authorization can proceed
 * 
 * This enforces that AuthenticationMiddleware must run before
 * AuthorizationMiddleware in the middleware chain.
 * 
 * Requirements: 6.6
 */
TEST_F(AuthorizationMiddlewareTest, AuthorizationExecutesAfterAuthentication) {
    // Create mock request/response
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    PocoWebFramework::Request request(mockReq);
    PocoWebFramework::Response response(mockResp);
    
    // Configure permissions (protected route)
    RoutePermissions perms;
    perms.requiredPermissions = {"posts.read"};
    middleware->setPermissions(perms);
    
    // SCENARIO 1: No user attached (authentication middleware hasn't run)
    // Authorization should fail with 401, indicating authentication is required first
    bool result = middleware->handleRequest(request, response);
    
    EXPECT_FALSE(result);
    EXPECT_EQ(response.getStatus(), 401);
    
    // SCENARIO 2: User attached (authentication middleware has run)
    // Now authorization can proceed with permission checks
    MockHTTPServerResponse mockResp2;
    PocoWebFramework::Response response2(mockResp2);
    
    // Create user with permission
    int userId = 1;
    auto role = permRepo->createRole("reader", "Content reader");
    permRepo->addPermissionToRole(role->getId(), Permission("posts.read"));
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Attach authenticated user (simulating AuthenticationMiddleware having run)
    auto user = std::make_shared<UserIdentity>(userId, "testuser", "test@example.com");
    request.setAttribute("authenticated_user", user);
    
    // Now authorization can check permissions
    result = middleware->handleRequest(request, response2);
    
    EXPECT_TRUE(result);
    
    // This test demonstrates that authorization middleware depends on
    // authentication middleware having already executed, enforcing the
    // correct middleware ordering: Authentication -> Authorization
}

/**
 * Test: Format authorization error in production mode
 * 
 * Verifies that error responses in production mode do not reveal
 * sensitive information like specific permissions or roles.
 * 
 * Requirements: 9.2, 9.4
 */
TEST_F(AuthorizationMiddlewareTest, FormatAuthorizationErrorProductionMode) {
    // Format error in production mode (isDevelopment = false)
    std::string errorJson = AuthorizationMiddleware::formatAuthorizationError(
        "User lacks required permission",
        {"posts.delete", "posts.publish"},
        {"posts.read", "posts.create"},
        {"editor"},
        false  // production mode
    );
    
    // Parse JSON to verify structure
    EXPECT_NE(errorJson.find("\"success\":false"), std::string::npos);
    EXPECT_NE(errorJson.find("\"code\":\"insufficient_permissions\""), std::string::npos);
    EXPECT_NE(errorJson.find("\"message\":\"You do not have permission to perform this action\""), std::string::npos);
    
    // Verify sensitive information is NOT included in production mode
    EXPECT_EQ(errorJson.find("posts.delete"), std::string::npos);
    EXPECT_EQ(errorJson.find("posts.publish"), std::string::npos);
    EXPECT_EQ(errorJson.find("posts.read"), std::string::npos);
    EXPECT_EQ(errorJson.find("posts.create"), std::string::npos);
    EXPECT_EQ(errorJson.find("editor"), std::string::npos);
    EXPECT_EQ(errorJson.find("details"), std::string::npos);
}

/**
 * Test: Format authorization error in development mode
 * 
 * Verifies that error responses in development mode include detailed
 * information for debugging purposes.
 * 
 * Requirements: 9.5
 */
TEST_F(AuthorizationMiddlewareTest, FormatAuthorizationErrorDevelopmentMode) {
    // Format error in development mode (isDevelopment = true)
    std::string errorJson = AuthorizationMiddleware::formatAuthorizationError(
        "User lacks required permission",
        {"posts.delete", "posts.publish"},
        {"posts.read", "posts.create"},
        {"editor"},
        true  // development mode
    );
    
    // Parse JSON to verify structure
    EXPECT_NE(errorJson.find("\"success\":false"), std::string::npos);
    EXPECT_NE(errorJson.find("\"code\":\"insufficient_permissions\""), std::string::npos);
    EXPECT_NE(errorJson.find("\"message\":\"You do not have permission to perform this action\""), std::string::npos);
    
    // Verify detailed information IS included in development mode
    EXPECT_NE(errorJson.find("\"details\""), std::string::npos);
    EXPECT_NE(errorJson.find("\"reason\":\"User lacks required permission\""), std::string::npos);
    EXPECT_NE(errorJson.find("\"required_permissions\""), std::string::npos);
    EXPECT_NE(errorJson.find("posts.delete"), std::string::npos);
    EXPECT_NE(errorJson.find("posts.publish"), std::string::npos);
    EXPECT_NE(errorJson.find("\"user_permissions\""), std::string::npos);
    EXPECT_NE(errorJson.find("posts.read"), std::string::npos);
    EXPECT_NE(errorJson.find("posts.create"), std::string::npos);
    EXPECT_NE(errorJson.find("\"user_roles\""), std::string::npos);
    EXPECT_NE(errorJson.find("editor"), std::string::npos);
}

/**
 * Test: Format authorization error with minimal information
 * 
 * Verifies that the error formatter works correctly when only
 * a reason is provided without additional details.
 * 
 * Requirements: 9.2
 */
TEST_F(AuthorizationMiddlewareTest, FormatAuthorizationErrorMinimalInfo) {
    // Format error with only reason, no permissions or roles
    std::string errorJson = AuthorizationMiddleware::formatAuthorizationError(
        "Access denied",
        {},  // no required permissions
        {},  // no user permissions
        {},  // no user roles
        false  // production mode
    );
    
    // Parse JSON to verify structure
    EXPECT_NE(errorJson.find("\"success\":false"), std::string::npos);
    EXPECT_NE(errorJson.find("\"code\":\"insufficient_permissions\""), std::string::npos);
    EXPECT_NE(errorJson.find("\"message\":\"You do not have permission to perform this action\""), std::string::npos);
    
    // Verify no details section
    EXPECT_EQ(errorJson.find("\"details\""), std::string::npos);
}

/**
 * Test: Format authorization error with partial information in development mode
 * 
 * Verifies that the error formatter correctly handles cases where only
 * some optional parameters are provided in development mode.
 * 
 * Requirements: 9.5
 */
TEST_F(AuthorizationMiddlewareTest, FormatAuthorizationErrorPartialInfoDevelopment) {
    // Format error with only required permissions, no user permissions or roles
    std::string errorJson = AuthorizationMiddleware::formatAuthorizationError(
        "Missing permission",
        {"admin.access"},  // required permissions
        {},  // no user permissions
        {},  // no user roles
        true  // development mode
    );
    
    // Parse JSON to verify structure
    EXPECT_NE(errorJson.find("\"success\":false"), std::string::npos);
    EXPECT_NE(errorJson.find("\"details\""), std::string::npos);
    EXPECT_NE(errorJson.find("\"reason\":\"Missing permission\""), std::string::npos);
    EXPECT_NE(errorJson.find("\"required_permissions\""), std::string::npos);
    EXPECT_NE(errorJson.find("admin.access"), std::string::npos);
    
    // Verify user_permissions and user_roles are not included when empty
    EXPECT_EQ(errorJson.find("\"user_permissions\""), std::string::npos);
    EXPECT_EQ(errorJson.find("\"user_roles\""), std::string::npos);
}

/**
 * Test: Development mode includes verbose permission details
 * 
 * Verifies that when isDevelopment is true, the error response includes
 * comprehensive debugging information including:
 * - Detailed failure reason
 * - List of required permissions
 * - List of user's current permissions
 * - List of user's roles
 * 
 * This verbose information helps developers quickly identify and fix
 * authorization issues during development.
 * 
 * Requirements: 9.5
 */
TEST_F(AuthorizationMiddlewareTest, DevelopmentModeVerboseErrors) {
    // Test with comprehensive permission and role information
    std::vector<std::string> requiredPerms = {"posts.delete", "posts.publish", "admin.access"};
    std::vector<std::string> userPerms = {"posts.read", "posts.create", "posts.update"};
    std::vector<std::string> userRoles = {"editor", "contributor"};
    std::string reason = "User lacks administrative permissions";
    
    // Format error in development mode
    std::string errorJson = AuthorizationMiddleware::formatAuthorizationError(
        reason,
        requiredPerms,
        userPerms,
        userRoles,
        true  // development mode - verbose
    );
    
    // Verify basic error structure
    EXPECT_NE(errorJson.find("\"success\":false"), std::string::npos);
    EXPECT_NE(errorJson.find("\"code\":\"insufficient_permissions\""), std::string::npos);
    EXPECT_NE(errorJson.find("\"message\":\"You do not have permission to perform this action\""), std::string::npos);
    
    // Verify details section exists
    EXPECT_NE(errorJson.find("\"details\""), std::string::npos);
    
    // Verify detailed reason is included
    EXPECT_NE(errorJson.find("\"reason\":\"User lacks administrative permissions\""), std::string::npos);
    
    // Verify ALL required permissions are included
    EXPECT_NE(errorJson.find("\"required_permissions\""), std::string::npos);
    EXPECT_NE(errorJson.find("posts.delete"), std::string::npos);
    EXPECT_NE(errorJson.find("posts.publish"), std::string::npos);
    EXPECT_NE(errorJson.find("admin.access"), std::string::npos);
    
    // Verify ALL user permissions are included
    EXPECT_NE(errorJson.find("\"user_permissions\""), std::string::npos);
    EXPECT_NE(errorJson.find("posts.read"), std::string::npos);
    EXPECT_NE(errorJson.find("posts.create"), std::string::npos);
    EXPECT_NE(errorJson.find("posts.update"), std::string::npos);
    
    // Verify ALL user roles are included
    EXPECT_NE(errorJson.find("\"user_roles\""), std::string::npos);
    EXPECT_NE(errorJson.find("editor"), std::string::npos);
    EXPECT_NE(errorJson.find("contributor"), std::string::npos);
    
    // Verify the verbose information helps identify the gap
    // (user has posts.* permissions but lacks admin.access)
    // This is the kind of debugging information developers need
}

/**
 * Test: Missing authentication returns 401, not 403
 * 
 * This test verifies the critical distinction between authentication
 * and authorization errors:
 * 
 * - 401 Unauthorized: User is not authenticated (no identity)
 * - 403 Forbidden: User is authenticated but lacks permissions
 * 
 * The test ensures that:
 * 1. When no user is attached to the request (missing authentication),
 *    the middleware returns 401 Unauthorized
 * 2. When a user is attached but lacks permissions (insufficient authorization),
 *    the middleware returns 403 Forbidden
 * 
 * This distinction is important for clients to understand whether they
 * need to authenticate (401) or if they're authenticated but don't have
 * access (403).
 * 
 * Requirements: 9.3
 */
TEST_F(AuthorizationMiddlewareTest, MissingAuthenticationReturns401Not403) {
    // Configure a protected route requiring a permission
    RoutePermissions perms;
    perms.requiredPermissions = {"admin.access"};
    middleware->setPermissions(perms);
    
    // SCENARIO 1: Missing authentication (no user attached)
    // Should return 401 Unauthorized, not 403 Forbidden
    {
        MockHTTPServerRequest mockReq;
        MockHTTPServerResponse mockResp;
        PocoWebFramework::Request request(mockReq);
        PocoWebFramework::Response response(mockResp);
        
        // No user attached to request (not authenticated)
        // Do NOT call: request.setAttribute("authenticated_user", user);
        
        bool result = middleware->handleRequest(request, response);
        
        EXPECT_FALSE(result);
        EXPECT_EQ(response.getStatus(), 401) 
            << "Missing authentication should return 401 Unauthorized, not 403 Forbidden";
    }
    
    // SCENARIO 2: Authenticated but unauthorized (user attached but lacks permission)
    // Should return 403 Forbidden
    {
        MockHTTPServerRequest mockReq;
        MockHTTPServerResponse mockResp;
        PocoWebFramework::Request request(mockReq);
        PocoWebFramework::Response response(mockResp);
        
        // Create authenticated user WITHOUT the required permission
        int userId = 1;
        auto user = std::make_shared<UserIdentity>(userId, "testuser", "test@example.com");
        request.setAttribute("authenticated_user", user);
        
        // User is authenticated but doesn't have admin.access permission
        
        bool result = middleware->handleRequest(request, response);
        
        EXPECT_FALSE(result);
        EXPECT_EQ(response.getStatus(), 403) 
            << "Authenticated user without permission should return 403 Forbidden, not 401 Unauthorized";
    }
    
    // SCENARIO 3: Authenticated and authorized (user attached with permission)
    // Should succeed (no error)
    {
        MockHTTPServerRequest mockReq;
        MockHTTPServerResponse mockResp;
        PocoWebFramework::Request request(mockReq);
        PocoWebFramework::Response response(mockResp);
        
        // Create authenticated user WITH the required permission
        int userId = 2;
        auto role = permRepo->createRole("admin", "Administrator");
        permRepo->addPermissionToRole(role->getId(), Permission("admin.access"));
        permRepo->assignRoleToUser(userId, role->getId());
        
        auto user = std::make_shared<UserIdentity>(userId, "adminuser", "admin@example.com");
        request.setAttribute("authenticated_user", user);
        
        bool result = middleware->handleRequest(request, response);
        
        EXPECT_TRUE(result) 
            << "Authenticated user with permission should be allowed access";
    }
}
