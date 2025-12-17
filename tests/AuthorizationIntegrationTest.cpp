#include <gtest/gtest.h>
#include "../src/PermissionRepository.h"
#include "../src/PolicyEngine.h"
#include "../src/AuthorizationCache.h"
#include "../src/AuthorizationAuditor.h"
#include "../src/AuthorizationEngine.h"
#include "../src/AuthorizationMiddleware.h"
#include "../src/AuthorizationConfig.h"
#include "../src/DatabaseConnection.h"
#include "../src/Permission.h"
#include "../src/Role.h"
#include "../src/UserIdentity.h"
#include "../src/Request.h"
#include "../src/Response.h"
#include <memory>
#include <filesystem>
#include <sstream>
#include <Poco/DateTime.h>
#include <Poco/Net/HTTPServerRequest.h>
#include <Poco/Net/HTTPServerResponse.h>

using namespace PocoWebFramework;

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

/**
 * Integration Test Suite for Authorization System
 * 
 * These tests verify the complete authorization flow from request to decision,
 * testing RBAC, direct permissions, ownership-based authorization, policies,
 * middleware integration, caching, and audit logging.
 * 
 * Requirements: All authorization requirements (1.1-12.5)
 */

// Helper struct to hold mock request/response objects
struct MockRequestResponse {
    MockHTTPServerRequest mockReq;
    MockHTTPServerResponse mockResp;
    std::unique_ptr<Request> request;
    std::unique_ptr<Response> response;
    
    MockRequestResponse() {
        request = std::make_unique<Request>(mockReq);
        response = std::make_unique<Response>(mockResp);
    }
};

// Test fixture for authorization integration tests
class AuthorizationIntegrationTest : public ::testing::Test {
protected:
    std::shared_ptr<DatabaseConnection> db;
    std::shared_ptr<PermissionRepository> permRepo;
    std::shared_ptr<PolicyEngine> policyEngine;
    std::shared_ptr<AuthorizationCache> cache;
    std::shared_ptr<AuthorizationAuditor> auditor;
    std::shared_ptr<AuthorizationEngine> authzEngine;
    std::string testDbPath;
    
    void SetUp() override {
        // Create test database
        testDbPath = "test_authz_integration_" + std::to_string(std::time(nullptr)) + ".db";
        db = std::make_shared<DatabaseConnection>("SQLite", testDbPath);
        
        // Create authorization tables
        createAuthorizationTables();
        
        // Initialize components
        permRepo = std::make_shared<PermissionRepository>(db);
        policyEngine = std::make_shared<PolicyEngine>();
        cache = std::make_shared<AuthorizationCache>(300, 10000);  // 5 min TTL, 10k max
        auditor = std::make_shared<AuthorizationAuditor>(db, true, false);  // enabled, log denials only
        
        authzEngine = std::make_shared<AuthorizationEngine>(
            permRepo, policyEngine, cache, auditor
        );
    }
    
    void TearDown() override {
        // Clean up test database
        if (std::filesystem::exists(testDbPath)) {
            std::filesystem::remove(testDbPath);
        }
    }
    
    void createAuthorizationTables() {
        // Create roles table
        db->execute(R"(
            CREATE TABLE roles (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name VARCHAR(255) UNIQUE NOT NULL,
                description TEXT,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )");
        
        // Create permissions table
        db->execute(R"(
            CREATE TABLE permissions (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name VARCHAR(255) UNIQUE NOT NULL,
                description TEXT,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )");
        
        // Create role_permissions junction table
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
        
        // Create user_roles junction table
        db->execute(R"(
            CREATE TABLE user_roles (
                user_id INTEGER NOT NULL,
                role_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (user_id, role_id),
                FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE
            )
        )");
        
        // Create user_permissions table
        db->execute(R"(
            CREATE TABLE user_permissions (
                user_id INTEGER NOT NULL,
                permission_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (user_id, permission_id),
                FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
            )
        )");
        
        // Create resource_ownership table
        db->execute(R"(
            CREATE TABLE resource_ownership (
                resource_type VARCHAR(255) NOT NULL,
                resource_id INTEGER NOT NULL,
                owner_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (resource_type, resource_id)
            )
        )");
        
        // Create authorization_audit_log table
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
    
    std::shared_ptr<UserIdentity> createTestUser(int userId, const std::string& username) {
        return std::make_shared<UserIdentity>(userId, username, username + "@example.com");
    }
};

/**
 * Integration Test 15.1: Complete RBAC flow
 * 
 * This test verifies the complete Role-Based Access Control flow:
 * 1. Create a role with a unique name
 * 2. Assign permissions to the role
 * 3. Assign the role to a user
 * 4. Verify the user has all permissions from the role
 * 5. Verify authorization check succeeds for role permissions
 * 6. Verify authorization check fails for permissions not in role
 * 
 * This integration test covers the interaction between:
 * - PermissionRepository (role and permission management)
 * - AuthorizationEngine (permission checking)
 * - AuthorizationCache (caching decisions)
 * - AuthorizationAuditor (logging decisions)
 * 
 * Requirements: 1.1, 1.2, 1.3, 1.4
 */
TEST_F(AuthorizationIntegrationTest, CompleteRBACFlow) {
    // Step 1: Create a role with a unique name (Requirement 1.1)
    auto editorRole = permRepo->createRole("editor", "Content editor role");
    ASSERT_NE(editorRole, nullptr);
    EXPECT_EQ(editorRole->getName(), "editor");
    EXPECT_EQ(editorRole->getDescription(), "Content editor role");
    int editorRoleId = editorRole->getId();
    EXPECT_GT(editorRoleId, 0);
    
    // Step 2: Assign permissions to the role (Requirement 1.2)
    Permission createPerm("posts.create", "Create posts");
    Permission updatePerm("posts.update", "Update posts");
    Permission readPerm("posts.read", "Read posts");
    
    bool addResult1 = permRepo->addPermissionToRole(editorRoleId, createPerm);
    bool addResult2 = permRepo->addPermissionToRole(editorRoleId, updatePerm);
    bool addResult3 = permRepo->addPermissionToRole(editorRoleId, readPerm);
    
    EXPECT_TRUE(addResult1);
    EXPECT_TRUE(addResult2);
    EXPECT_TRUE(addResult3);
    
    // Verify permissions were added to role
    auto rolePermissions = permRepo->getRolePermissions(editorRoleId);
    EXPECT_EQ(rolePermissions.size(), 3);
    
    // Step 3: Assign the role to a user (Requirement 1.3)
    int userId = 100;
    bool assignResult = permRepo->assignRoleToUser(userId, editorRoleId);
    EXPECT_TRUE(assignResult);
    
    // Verify role was assigned to user
    auto userRoles = permRepo->getUserRoles(userId);
    EXPECT_EQ(userRoles.size(), 1);
    EXPECT_EQ(userRoles[0]->getId(), editorRoleId);
    EXPECT_EQ(userRoles[0]->getName(), "editor");
    
    // Step 4: Verify the user has all permissions from the role (Requirement 1.3)
    auto userPermissions = permRepo->getAllUserPermissions(userId);
    EXPECT_EQ(userPermissions.size(), 3);
    
    // Verify all role permissions are present
    std::set<std::string> permNames;
    for (const auto& perm : userPermissions) {
        permNames.insert(perm.getName());
    }
    EXPECT_TRUE(permNames.find("posts.create") != permNames.end());
    EXPECT_TRUE(permNames.find("posts.update") != permNames.end());
    EXPECT_TRUE(permNames.find("posts.read") != permNames.end());
    
    // Step 5: Verify authorization check succeeds for role permissions
    bool canCreate = authzEngine->can(userId, "posts.create");
    bool canUpdate = authzEngine->can(userId, "posts.update");
    bool canRead = authzEngine->can(userId, "posts.read");
    
    EXPECT_TRUE(canCreate);
    EXPECT_TRUE(canUpdate);
    EXPECT_TRUE(canRead);
    
    // Step 6: Verify authorization check fails for permissions not in role
    bool canDelete = authzEngine->can(userId, "posts.delete");
    bool canAdmin = authzEngine->can(userId, "admin.access");
    
    EXPECT_FALSE(canDelete);
    EXPECT_FALSE(canAdmin);
    
    // Step 7: Test multiple roles grant union of permissions (Requirement 1.4)
    auto moderatorRole = permRepo->createRole("moderator", "Content moderator");
    ASSERT_NE(moderatorRole, nullptr);
    int moderatorRoleId = moderatorRole->getId();
    
    Permission deletePerm("posts.delete", "Delete posts");
    Permission approvePerm("posts.approve", "Approve posts");
    
    permRepo->addPermissionToRole(moderatorRoleId, deletePerm);
    permRepo->addPermissionToRole(moderatorRoleId, approvePerm);
    
    // Assign second role to user
    permRepo->assignRoleToUser(userId, moderatorRoleId);
    
    // Verify user now has permissions from both roles
    auto allUserPermissions = permRepo->getAllUserPermissions(userId);
    EXPECT_EQ(allUserPermissions.size(), 5);  // 3 from editor + 2 from moderator
    
    // Verify authorization checks succeed for permissions from both roles
    EXPECT_TRUE(authzEngine->can(userId, "posts.create"));   // from editor
    EXPECT_TRUE(authzEngine->can(userId, "posts.update"));   // from editor
    EXPECT_TRUE(authzEngine->can(userId, "posts.read"));     // from editor
    EXPECT_TRUE(authzEngine->can(userId, "posts.delete"));   // from moderator
    EXPECT_TRUE(authzEngine->can(userId, "posts.approve"));  // from moderator
    
    // Step 8: Verify audit log contains authorization decisions
    // Query audit log for this user
    Poco::DateTime from;
    from -= Poco::Timespan(0, 0, 1, 0, 0);  // 1 minute ago
    Poco::DateTime to;
    to += Poco::Timespan(0, 0, 1, 0, 0);  // 1 minute from now
    
    auto auditEntries = auditor->findByUser(userId, from, to);
    
    // We should have audit entries for the denied checks (posts.delete before moderator role, admin.access)
    // Note: By default, auditor only logs denials
    EXPECT_GT(auditEntries.size(), 0);
    
    // Verify audit entries contain expected information
    for (const auto& entry : auditEntries) {
        EXPECT_EQ(entry.userId, userId);
        EXPECT_FALSE(entry.permission.empty());
        EXPECT_FALSE(entry.reason.empty());
    }
}


/**
 * Integration Test 15.2: Direct permissions flow
 * 
 * This test verifies the complete direct permissions flow:
 * 1. Grant a permission directly to a user
 * 2. Verify the permission is stored and retrievable
 * 3. Verify authorization check succeeds for direct permission
 * 4. Combine direct permissions with role permissions
 * 5. Revoke a direct permission
 * 6. Verify revocation doesn't affect role permissions
 * 7. Verify duplicate permissions are handled correctly
 * 
 * This integration test covers the interaction between:
 * - PermissionRepository (direct permission management)
 * - AuthorizationEngine (combined permission checking)
 * - AuthorizationCache (cache invalidation on permission changes)
 * 
 * Requirements: 2.1, 2.2, 2.3, 2.4
 */
TEST_F(AuthorizationIntegrationTest, DirectPermissionsFlow) {
    int userId = 200;
    
    // Step 1: Grant a permission directly to a user (Requirement 2.1)
    Permission directPerm("reports.generate", "Generate reports");
    bool grantResult = permRepo->grantPermissionToUser(userId, directPerm);
    EXPECT_TRUE(grantResult);
    
    // Step 2: Verify the permission is stored and retrievable (Requirement 2.1)
    auto directPermissions = permRepo->getUserDirectPermissions(userId);
    EXPECT_EQ(directPermissions.size(), 1);
    EXPECT_EQ(directPermissions[0].getName(), "reports.generate");
    
    // Step 3: Verify authorization check succeeds for direct permission
    bool canGenerate = authzEngine->can(userId, "reports.generate");
    EXPECT_TRUE(canGenerate);
    
    // Step 4: Combine direct permissions with role permissions (Requirement 2.2)
    // Create a role with permissions
    auto analystRole = permRepo->createRole("analyst", "Data analyst");
    ASSERT_NE(analystRole, nullptr);
    int analystRoleId = analystRole->getId();
    
    Permission viewPerm("reports.view", "View reports");
    Permission exportPerm("reports.export", "Export reports");
    
    permRepo->addPermissionToRole(analystRoleId, viewPerm);
    permRepo->addPermissionToRole(analystRoleId, exportPerm);
    permRepo->assignRoleToUser(userId, analystRoleId);
    
    // Verify user has both direct and role permissions (Requirement 2.2)
    auto allPermissions = permRepo->getAllUserPermissions(userId);
    EXPECT_EQ(allPermissions.size(), 3);  // 1 direct + 2 from role
    
    std::set<std::string> permNames;
    for (const auto& perm : allPermissions) {
        permNames.insert(perm.getName());
    }
    EXPECT_TRUE(permNames.find("reports.generate") != permNames.end());  // direct
    EXPECT_TRUE(permNames.find("reports.view") != permNames.end());      // role
    EXPECT_TRUE(permNames.find("reports.export") != permNames.end());    // role
    
    // Verify authorization checks succeed for both types
    EXPECT_TRUE(authzEngine->can(userId, "reports.generate"));  // direct
    EXPECT_TRUE(authzEngine->can(userId, "reports.view"));      // role
    EXPECT_TRUE(authzEngine->can(userId, "reports.export"));    // role
    
    // Step 5: Revoke a direct permission (Requirement 2.3)
    bool revokeResult = permRepo->revokePermissionFromUser(userId, directPerm);
    EXPECT_TRUE(revokeResult);
    
    // Verify direct permission was revoked
    auto directPermsAfterRevoke = permRepo->getUserDirectPermissions(userId);
    EXPECT_EQ(directPermsAfterRevoke.size(), 0);
    
    // Verify authorization check fails for revoked permission
    bool canGenerateAfterRevoke = authzEngine->can(userId, "reports.generate");
    EXPECT_FALSE(canGenerateAfterRevoke);
    
    // Step 6: Verify revocation doesn't affect role permissions (Requirement 2.3)
    EXPECT_TRUE(authzEngine->can(userId, "reports.view"));
    EXPECT_TRUE(authzEngine->can(userId, "reports.export"));
    
    // Verify role permissions are still present
    auto allPermsAfterRevoke = permRepo->getAllUserPermissions(userId);
    EXPECT_EQ(allPermsAfterRevoke.size(), 2);  // Only role permissions remain
    
    // Step 7: Test duplicate permission handling (Requirement 2.4)
    // Grant a permission that user already has from role
    Permission duplicatePerm("reports.view", "View reports");
    permRepo->grantPermissionToUser(userId, duplicatePerm);
    
    // Verify permission appears only once in combined list
    auto allPermsWithDuplicate = permRepo->getAllUserPermissions(userId);
    EXPECT_EQ(allPermsWithDuplicate.size(), 2);  // Should still be 2, not 3
    
    // Count occurrences of "reports.view"
    int viewPermCount = 0;
    for (const auto& perm : allPermsWithDuplicate) {
        if (perm.getName() == "reports.view") {
            viewPermCount++;
        }
    }
    EXPECT_EQ(viewPermCount, 1);  // Should appear only once
    
    // Verify authorization still works correctly
    EXPECT_TRUE(authzEngine->can(userId, "reports.view"));
    
    // Revoke the direct permission
    permRepo->revokePermissionFromUser(userId, duplicatePerm);
    
    // User should still have permission from role
    EXPECT_TRUE(authzEngine->can(userId, "reports.view"));
}

/**
 * Integration Test 15.3: Ownership-based authorization flow
 * 
 * This test verifies the complete ownership-based authorization flow:
 * 1. Create a resource and record its owner
 * 2. Verify ownership verification works correctly
 * 3. Verify owner has implicit permissions for the resource
 * 4. Verify non-owner is denied ownership-based permissions
 * 5. Transfer ownership to a new user
 * 6. Verify new owner has permissions and old owner loses them
 * 
 * This integration test covers the interaction between:
 * - PermissionRepository (ownership management)
 * - AuthorizationEngine (ownership-based permission checking)
 * - AuthorizationCache (cache invalidation on ownership changes)
 * 
 * Requirements: 3.1, 3.2, 3.3, 3.4, 3.5
 */
TEST_F(AuthorizationIntegrationTest, OwnershipBasedAuthorizationFlow) {
    int ownerId = 300;
    int otherUserId = 301;
    std::string resourceType = "documents";
    int resourceId = 1001;
    
    // Step 1: Create a resource and record its owner (Requirement 3.1)
    bool setOwnerResult = permRepo->setResourceOwner(resourceType, resourceId, ownerId);
    EXPECT_TRUE(setOwnerResult);
    
    // Verify owner was recorded
    auto recordedOwner = permRepo->getResourceOwner(resourceType, resourceId);
    ASSERT_TRUE(recordedOwner.has_value());
    EXPECT_EQ(recordedOwner.value(), ownerId);
    
    // Step 2: Verify ownership verification works correctly (Requirement 3.2)
    bool isOwner = authzEngine->owns(ownerId, resourceType, resourceId);
    EXPECT_TRUE(isOwner);
    
    bool isNotOwner = authzEngine->owns(otherUserId, resourceType, resourceId);
    EXPECT_FALSE(isNotOwner);
    
    // Step 3: Verify owner has implicit permissions for the resource (Requirement 3.3)
    // Owner should be able to read, update, and delete their own resource
    bool canRead = authzEngine->can(ownerId, "documents.read", resourceType, resourceId);
    bool canUpdate = authzEngine->can(ownerId, "documents.update", resourceType, resourceId);
    bool canDelete = authzEngine->can(ownerId, "documents.delete", resourceType, resourceId);
    
    EXPECT_TRUE(canRead);
    EXPECT_TRUE(canUpdate);
    EXPECT_TRUE(canDelete);
    
    // Step 4: Verify non-owner is denied ownership-based permissions (Requirement 3.4)
    bool otherCanRead = authzEngine->can(otherUserId, "documents.read", resourceType, resourceId);
    bool otherCanUpdate = authzEngine->can(otherUserId, "documents.update", resourceType, resourceId);
    bool otherCanDelete = authzEngine->can(otherUserId, "documents.delete", resourceType, resourceId);
    
    EXPECT_FALSE(otherCanRead);
    EXPECT_FALSE(otherCanUpdate);
    EXPECT_FALSE(otherCanDelete);
    
    // Step 5: Transfer ownership to a new user (Requirement 3.5)
    int newOwnerId = 302;
    bool transferResult = permRepo->setResourceOwner(resourceType, resourceId, newOwnerId);
    EXPECT_TRUE(transferResult);
    
    // Verify ownership was transferred
    auto newRecordedOwner = permRepo->getResourceOwner(resourceType, resourceId);
    ASSERT_TRUE(newRecordedOwner.has_value());
    EXPECT_EQ(newRecordedOwner.value(), newOwnerId);
    
    // Step 6: Verify new owner has permissions and old owner loses them (Requirement 3.5)
    // New owner should have implicit permissions
    bool newOwnerCanRead = authzEngine->can(newOwnerId, "documents.read", resourceType, resourceId);
    bool newOwnerCanUpdate = authzEngine->can(newOwnerId, "documents.update", resourceType, resourceId);
    bool newOwnerCanDelete = authzEngine->can(newOwnerId, "documents.delete", resourceType, resourceId);
    
    EXPECT_TRUE(newOwnerCanRead);
    EXPECT_TRUE(newOwnerCanUpdate);
    EXPECT_TRUE(newOwnerCanDelete);
    
    // Old owner should lose implicit permissions
    bool oldOwnerCanRead = authzEngine->can(ownerId, "documents.read", resourceType, resourceId);
    bool oldOwnerCanUpdate = authzEngine->can(ownerId, "documents.update", resourceType, resourceId);
    bool oldOwnerCanDelete = authzEngine->can(ownerId, "documents.delete", resourceType, resourceId);
    
    EXPECT_FALSE(oldOwnerCanRead);
    EXPECT_FALSE(oldOwnerCanUpdate);
    EXPECT_FALSE(oldOwnerCanDelete);
    
    // Verify ownership check reflects the transfer
    EXPECT_TRUE(authzEngine->owns(newOwnerId, resourceType, resourceId));
    EXPECT_FALSE(authzEngine->owns(ownerId, resourceType, resourceId));
    
    // Test with different resource types
    std::string anotherResourceType = "posts";
    int anotherResourceId = 2001;
    
    permRepo->setResourceOwner(anotherResourceType, anotherResourceId, ownerId);
    
    // Verify ownership is resource-type specific
    EXPECT_TRUE(authzEngine->owns(ownerId, anotherResourceType, anotherResourceId));
    EXPECT_FALSE(authzEngine->owns(ownerId, resourceType, resourceId));  // Different resource
    EXPECT_TRUE(authzEngine->owns(newOwnerId, resourceType, resourceId));  // Original resource
}

/**
 * Integration Test 15.4: Policy-based authorization flow
 * 
 * This test verifies the complete policy-based authorization flow:
 * 1. Register custom policies with the policy engine
 * 2. Evaluate a policy that returns true (grants access)
 * 3. Evaluate a policy that returns false (denies access)
 * 4. Test multiple policies with AND logic (all must pass)
 * 5. Test policy exception handling (denies access)
 * 6. Test policy composition with complex logic
 * 7. Verify policy context has access to required information
 * 
 * This integration test covers the interaction between:
 * - PolicyEngine (policy registration and evaluation)
 * - AuthorizationEngine (policy-based authorization)
 * - AuthorizationContext (context passing to policies)
 * - AuthorizationCache (cache invalidation on policy updates)
 * 
 * Requirements: 5.1, 5.2, 5.3, 5.4, 5.5, 5.6, 12.1, 12.2, 12.3, 12.4
 */
TEST_F(AuthorizationIntegrationTest, PolicyBasedAuthorizationFlow) {
    int userId = 400;
    auto user = createTestUser(userId, "policyuser");
    
    // Step 1: Register custom policies with the policy engine (Requirements 5.1, 12.1)
    
    // Policy 1: Business hours policy (9 AM to 5 PM)
    policyEngine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
        int hour = ctx.timestamp.hour();
        return hour >= 9 && hour < 17;
    });
    
    // Policy 2: IP whitelist policy
    policyEngine->registerPolicy("ip_whitelist", [](const AuthorizationContext& ctx) {
        std::vector<std::string> whitelist = {"192.168.1.100", "192.168.1.101", "10.0.0.1"};
        return std::find(whitelist.begin(), whitelist.end(), ctx.ipAddress) != whitelist.end();
    });
    
    // Policy 3: Department policy (user must be in same department as resource)
    policyEngine->registerPolicy("same_department", [](const AuthorizationContext& ctx) {
        if (!ctx.user) return false;
        auto userDept = ctx.user->getAttribute("department");
        auto it = ctx.resourceAttributes.find("department");
        if (it == ctx.resourceAttributes.end()) return false;
        return userDept == it->second;
    });
    
    // Policy 4: Always deny policy (for testing)
    policyEngine->registerPolicy("always_deny", [](const AuthorizationContext& ctx) {
        return false;
    });
    
    // Policy 5: Exception throwing policy (for testing error handling)
    policyEngine->registerPolicy("throws_exception", [](const AuthorizationContext& ctx) {
        throw std::runtime_error("Policy evaluation error");
        return true;
    });
    
    // Verify policies were registered
    EXPECT_TRUE(policyEngine->hasPolicy("business_hours"));
    EXPECT_TRUE(policyEngine->hasPolicy("ip_whitelist"));
    EXPECT_TRUE(policyEngine->hasPolicy("same_department"));
    EXPECT_TRUE(policyEngine->hasPolicy("always_deny"));
    EXPECT_TRUE(policyEngine->hasPolicy("throws_exception"));
    
    // Step 2: Evaluate a policy that returns true (grants access) (Requirements 5.2, 5.3, 12.2)
    AuthorizationContext ctx1;
    ctx1.user = user;
    ctx1.permission = Permission("data.access");
    ctx1.ipAddress = "192.168.1.100";  // In whitelist
    ctx1.timestamp = Poco::DateTime();
    
    bool ipWhitelistResult = policyEngine->evaluatePolicy("ip_whitelist", ctx1);
    EXPECT_TRUE(ipWhitelistResult);
    
    // Verify authorization succeeds when policy passes
    bool satisfiesIpPolicy = authzEngine->satisfiesPolicy("ip_whitelist", ctx1);
    EXPECT_TRUE(satisfiesIpPolicy);
    
    // Step 3: Evaluate a policy that returns false (denies access) (Requirements 5.2, 5.4)
    AuthorizationContext ctx2;
    ctx2.user = user;
    ctx2.permission = Permission("data.access");
    ctx2.ipAddress = "203.0.113.1";  // Not in whitelist
    ctx2.timestamp = Poco::DateTime();
    
    bool ipDeniedResult = policyEngine->evaluatePolicy("ip_whitelist", ctx2);
    EXPECT_FALSE(ipDeniedResult);
    
    // Verify authorization fails when policy fails
    bool satisfiesIpPolicyDenied = authzEngine->satisfiesPolicy("ip_whitelist", ctx2);
    EXPECT_FALSE(satisfiesIpPolicyDenied);
    
    // Step 4: Test multiple policies with AND logic (all must pass) (Requirement 5.5)
    AuthorizationContext ctx3;
    ctx3.user = user;
    ctx3.permission = Permission("sensitive.access");
    ctx3.ipAddress = "192.168.1.100";  // In whitelist
    ctx3.timestamp = Poco::DateTime();
    
    // Set timestamp to business hours
    ctx3.timestamp.assign(2024, 1, 15, 10, 30, 0);  // 10:30 AM
    
    std::vector<std::string> policies = {"business_hours", "ip_whitelist"};
    bool allPoliciesPass = policyEngine->evaluateAll(policies, ctx3);
    EXPECT_TRUE(allPoliciesPass);
    
    // Test with one policy failing
    ctx3.ipAddress = "203.0.113.1";  // Not in whitelist
    bool onePolicyFails = policyEngine->evaluateAll(policies, ctx3);
    EXPECT_FALSE(onePolicyFails);
    
    // Step 5: Test policy exception handling (denies access) (Requirement 5.6)
    AuthorizationContext ctx4;
    ctx4.user = user;
    ctx4.permission = Permission("test.access");
    ctx4.timestamp = Poco::DateTime();
    
    // Policy that throws exception should deny access
    bool exceptionResult = policyEngine->evaluatePolicy("throws_exception", ctx4);
    EXPECT_FALSE(exceptionResult);  // Exception should result in denial
    
    // Step 6: Test policy composition with complex logic (Requirement 12.4)
    // Test OR logic: any policy passing grants access
    AuthorizationContext ctx5;
    ctx5.user = user;
    ctx5.permission = Permission("flexible.access");
    ctx5.ipAddress = "203.0.113.1";  // Not in whitelist
    ctx5.timestamp = Poco::DateTime();
    ctx5.timestamp.assign(2024, 1, 15, 10, 30, 0);  // Business hours
    
    std::vector<std::string> orPolicies = {"business_hours", "ip_whitelist"};
    bool anyPolicyPasses = policyEngine->evaluateAny(orPolicies, ctx5);
    EXPECT_TRUE(anyPolicyPasses);  // business_hours passes even though ip_whitelist fails
    
    // Test with all policies failing
    ctx5.timestamp.assign(2024, 1, 15, 20, 30, 0);  // 8:30 PM (outside business hours)
    bool allPoliciesFail = policyEngine->evaluateAny(orPolicies, ctx5);
    EXPECT_FALSE(allPoliciesFail);
    
    // Step 7: Verify policy context has access to required information (Requirement 12.3)
    user->setAttribute("department", "engineering");
    
    AuthorizationContext ctx6;
    ctx6.user = user;
    ctx6.permission = Permission("project.access");
    ctx6.resourceType = "projects";
    ctx6.resourceId = 5001;
    ctx6.resourceAttributes["department"] = "engineering";
    ctx6.ipAddress = "192.168.1.100";
    ctx6.userAgent = "Mozilla/5.0";
    ctx6.requestData["action"] = "view";
    ctx6.timestamp = Poco::DateTime();
    
    // Evaluate department policy
    bool sameDeptResult = policyEngine->evaluatePolicy("same_department", ctx6);
    EXPECT_TRUE(sameDeptResult);
    
    // Test with different department
    ctx6.resourceAttributes["department"] = "marketing";
    bool diffDeptResult = policyEngine->evaluatePolicy("same_department", ctx6);
    EXPECT_FALSE(diffDeptResult);
    
    // Verify all context fields are accessible
    EXPECT_NE(ctx6.user, nullptr);
    EXPECT_EQ(ctx6.permission.getName(), "project.access");
    EXPECT_TRUE(ctx6.resourceType.has_value());
    EXPECT_EQ(ctx6.resourceType.value(), "projects");
    EXPECT_TRUE(ctx6.resourceId.has_value());
    EXPECT_EQ(ctx6.resourceId.value(), 5001);
    EXPECT_FALSE(ctx6.resourceAttributes.empty());
    EXPECT_EQ(ctx6.ipAddress, "192.168.1.100");
    EXPECT_EQ(ctx6.userAgent, "Mozilla/5.0");
    EXPECT_FALSE(ctx6.requestData.empty());
}


/**
 * Integration Test 15.5: Authorization middleware flow
 * 
 * This test verifies the complete authorization middleware flow:
 * 1. Configure route with required permissions
 * 2. Verify middleware checks permissions before controller
 * 3. Verify unauthorized requests are rejected with 403
 * 4. Verify authorized requests proceed to controller
 * 5. Test multiple permissions with AND logic
 * 6. Test multiple permissions with OR logic
 * 7. Test ownership-based route protection
 * 8. Test unprotected routes allow all authenticated users
 * 
 * This integration test covers the interaction between:
 * - AuthorizationMiddleware (request interception and permission checking)
 * - AuthorizationEngine (permission evaluation)
 * - Request/Response (HTTP handling)
 * - RoutePermissions (permission configuration)
 * 
 * Requirements: 6.1, 6.2, 6.3, 6.4, 6.5, 7.1, 7.2, 7.3
 */
TEST_F(AuthorizationIntegrationTest, AuthorizationMiddlewareFlow) {
    // Create middleware
    auto middleware = std::make_shared<AuthorizationMiddleware>(authzEngine);
    
    // Create test user with permissions
    int userId = 500;
    auto user = createTestUser(userId, "middlewareuser");
    
    // Grant some permissions to user
    auto editorRole = permRepo->createRole("editor", "Editor");
    ASSERT_NE(editorRole, nullptr);
    permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.create"));
    permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.update"));
    permRepo->assignRoleToUser(userId, editorRole->getId());
    
    // Step 1: Configure route with required permissions (Requirement 7.1)
    RoutePermissions postCreatePerms;
    postCreatePerms.requiredPermissions = {"posts.create"};
    postCreatePerms.requireAll = true;
    
    middleware->setPermissions(postCreatePerms);
    
    // Step 2 & 4: Verify middleware checks permissions and authorized requests proceed (Requirements 6.1, 6.3)
    MockRequestResponse mrr1;
    mrr1.request->setAttribute("user", user);
    
    // Process request through middleware
    bool allowed = middleware->handleRequest(*mrr1.request, *mrr1.response);
    
    // Verify request was allowed (user has posts.create permission)
    EXPECT_TRUE(allowed);
    EXPECT_NE(mrr1.response->getStatus(), 403);
    
    // Step 3: Verify unauthorized requests are rejected with 403 (Requirement 6.2)
    RoutePermissions adminPerms;
    adminPerms.requiredPermissions = {"admin.access"};
    adminPerms.requireAll = true;
    
    middleware->setPermissions(adminPerms);
    
    MockRequestResponse mrr2;
    mrr2.request->setAttribute("user", user);
    
    bool denied = middleware->handleRequest(*mrr2.request, *mrr2.response);
    
    // Verify request was denied (user doesn't have admin.access)
    EXPECT_FALSE(denied);
    EXPECT_EQ(mrr2.response->getStatus(), 403);
    
    // Verify error response contains appropriate message
    std::string responseBody = mrr2.response->getBody();
    EXPECT_FALSE(responseBody.empty());
    EXPECT_NE(responseBody.find("permission"), std::string::npos);
    
    // Step 5: Test multiple permissions with AND logic (Requirement 6.4)
    RoutePermissions multipleAndPerms;
    multipleAndPerms.requiredPermissions = {"posts.create", "posts.update"};
    multipleAndPerms.requireAll = true;  // AND logic
    
    middleware->setPermissions(multipleAndPerms);
    
    MockRequestResponse mrr3;
    mrr3.request->setAttribute("user", user);
    
    bool andAllowed = middleware->handleRequest(*mrr3.request, *mrr3.response);
    
    // Verify request was allowed (user has both permissions)
    EXPECT_TRUE(andAllowed);
    
    // Test with user missing one permission
    multipleAndPerms.requiredPermissions = {"posts.create", "posts.delete"};
    middleware->setPermissions(multipleAndPerms);
    
    MockRequestResponse mrr4;
    mrr4.request->setAttribute("user", user);
    
    bool andDenied = middleware->handleRequest(*mrr4.request, *mrr4.response);
    
    // Verify request was denied (user doesn't have posts.delete)
    EXPECT_FALSE(andDenied);
    EXPECT_EQ(mrr4.response->getStatus(), 403);
    
    // Step 6: Test multiple permissions with OR logic (Requirement 6.5)
    RoutePermissions multipleOrPerms;
    multipleOrPerms.requiredPermissions = {"posts.delete", "posts.update"};
    multipleOrPerms.requireAll = false;  // OR logic
    
    middleware->setPermissions(multipleOrPerms);
    
    MockRequestResponse mrr5;
    mrr5.request->setAttribute("user", user);
    
    bool orAllowed = middleware->handleRequest(*mrr5.request, *mrr5.response);
    
    // Verify request was allowed (user has posts.update, even though missing posts.delete)
    EXPECT_TRUE(orAllowed);
    
    // Test with user having neither permission
    multipleOrPerms.requiredPermissions = {"posts.delete", "admin.access"};
    middleware->setPermissions(multipleOrPerms);
    
    MockRequestResponse mrr6;
    mrr6.request->setAttribute("user", user);
    
    bool orDenied = middleware->handleRequest(*mrr6.request, *mrr6.response);
    
    // Verify request was denied (user has neither permission)
    EXPECT_FALSE(orDenied);
    EXPECT_EQ(mrr6.response->getStatus(), 403);
    
    // Step 7: Test ownership-based route protection (Requirement 7.3)
    // Set up resource ownership
    std::string resourceType = "posts";
    int resourceId = 3001;
    permRepo->setResourceOwner(resourceType, resourceId, userId);
    
    RoutePermissions ownershipPerms;
    ownershipPerms.requiredPermissions = {"posts.update"};
    ownershipPerms.checkOwnership = true;
    ownershipPerms.ownershipResourceType = resourceType;
    ownershipPerms.ownershipResourceIdParam = "id";
    
    middleware->setPermissions(ownershipPerms);
    
    MockRequestResponse mrr7;
    mrr7.request->setAttribute("user", user);
    
    // Attach route parameters to request
    std::map<std::string, std::string> routeParams7;
    routeParams7["id"] = std::to_string(resourceId);
    mrr7.request->setAttribute("route_params", routeParams7);
    
    bool ownerAllowed = middleware->handleRequest(*mrr7.request, *mrr7.response);
    
    // Verify request was allowed (user is owner)
    EXPECT_TRUE(ownerAllowed);
    
    // Test with non-owner
    int otherUserId = 501;
    auto otherUser = createTestUser(otherUserId, "otheruser");
    
    MockRequestResponse mrr8;
    mrr8.request->setAttribute("user", otherUser);
    
    // Attach route parameters to request
    std::map<std::string, std::string> routeParams8;
    routeParams8["id"] = std::to_string(resourceId);
    mrr8.request->setAttribute("route_params", routeParams8);
    
    bool nonOwnerDenied = middleware->handleRequest(*mrr8.request, *mrr8.response);
    
    // Verify request was denied (user is not owner)
    EXPECT_FALSE(nonOwnerDenied);
    EXPECT_EQ(mrr8.response->getStatus(), 403);
    
    // Step 8: Test unprotected routes allow all authenticated users (Requirement 7.4)
    RoutePermissions noPerms;
    noPerms.requiredPermissions = {};  // No permissions required
    
    middleware->setPermissions(noPerms);
    
    MockRequestResponse mrr9;
    mrr9.request->setAttribute("user", otherUser);  // User with no special permissions
    
    bool unprotectedAllowed = middleware->handleRequest(*mrr9.request, *mrr9.response);
    
    // Verify request was allowed (no permissions required)
    EXPECT_TRUE(unprotectedAllowed);
}

/**
 * Integration Test 15.6: Authorization caching flow
 * 
 * This test verifies the complete authorization caching flow:
 * 1. Make an authorization decision and verify it's cached
 * 2. Make the same check again and verify cached decision is reused
 * 3. Change user permissions and verify cache is invalidated
 * 4. Change role permissions and verify user caches are invalidated
 * 5. Test cache expiration (TTL)
 * 6. Test caching disabled mode
 * 
 * This integration test covers the interaction between:
 * - AuthorizationCache (decision caching and invalidation)
 * - AuthorizationEngine (cache usage during authorization)
 * - PermissionRepository (triggering cache invalidation)
 * 
 * Requirements: 8.1, 8.2, 8.3, 8.4, 8.6
 */
TEST_F(AuthorizationIntegrationTest, AuthorizationCachingFlow) {
    int userId = 600;
    
    // Set up user with permissions
    auto role = permRepo->createRole("cachetest", "Cache test role");
    ASSERT_NE(role, nullptr);
    permRepo->addPermissionToRole(role->getId(), Permission("cache.test"));
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Step 1: Make an authorization decision and verify it's cached (Requirement 8.1)
    bool firstCheck = authzEngine->can(userId, "cache.test");
    EXPECT_TRUE(firstCheck);
    
    // Verify cache has entry
    size_t cacheSize = cache->size();
    EXPECT_GT(cacheSize, 0);
    
    // Step 2: Make the same check again and verify cached decision is reused (Requirement 8.2)
    size_t hitsBefore = cache->hitRate() * (cache->size() + 1);  // Approximate hits
    
    bool secondCheck = authzEngine->can(userId, "cache.test");
    EXPECT_TRUE(secondCheck);
    
    // Cache size should remain the same (reused existing entry)
    EXPECT_EQ(cache->size(), cacheSize);
    
    // Step 3: Change user permissions and verify cache is invalidated (Requirement 8.3)
    permRepo->grantPermissionToUser(userId, Permission("cache.new"));
    
    // Invalidate user cache
    cache->invalidateUser(userId);
    
    // Cache should be smaller or empty for this user
    // Make a new check to verify it's not using stale cache
    bool afterInvalidation = authzEngine->can(userId, "cache.new");
    EXPECT_TRUE(afterInvalidation);
    
    // Step 4: Change role permissions and verify user caches are invalidated (Requirement 8.4)
    // Add another user with the same role
    int userId2 = 601;
    permRepo->assignRoleToUser(userId2, role->getId());
    
    // Make checks for both users to populate cache
    authzEngine->can(userId, "cache.test");
    authzEngine->can(userId2, "cache.test");
    
    // Change role permissions
    permRepo->addPermissionToRole(role->getId(), Permission("cache.rolechange"));
    
    // Invalidate caches for all users with this role
    cache->invalidatePermission("cache.test");
    
    // Both users should get fresh authorization checks
    bool user1AfterRoleChange = authzEngine->can(userId, "cache.rolechange");
    bool user2AfterRoleChange = authzEngine->can(userId2, "cache.rolechange");
    
    EXPECT_TRUE(user1AfterRoleChange);
    EXPECT_TRUE(user2AfterRoleChange);
    
    // Step 5: Test cache expiration (TTL)
    // Create a cache with very short TTL for testing
    auto shortTtlCache = std::make_shared<AuthorizationCache>(1, 10000);  // 1 second TTL
    
    auto shortTtlEngine = std::make_shared<AuthorizationEngine>(
        permRepo, policyEngine, shortTtlCache, auditor
    );
    
    // Make a check to populate cache
    bool beforeExpiry = shortTtlEngine->can(userId, "cache.test");
    EXPECT_TRUE(beforeExpiry);
    
    size_t sizeBeforeExpiry = shortTtlCache->size();
    EXPECT_GT(sizeBeforeExpiry, 0);
    
    // Wait for TTL to expire
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // Remove expired entries
    shortTtlCache->removeExpired();
    
    // Cache should be smaller after expiration
    size_t sizeAfterExpiry = shortTtlCache->size();
    EXPECT_LT(sizeAfterExpiry, sizeBeforeExpiry);
    
    // Step 6: Test caching disabled mode (Requirement 8.6)
    // Create engine with null cache (caching disabled)
    auto noCacheEngine = std::make_shared<AuthorizationEngine>(
        permRepo, policyEngine, nullptr, auditor
    );
    
    // Make multiple checks - should work without caching
    bool check1 = noCacheEngine->can(userId, "cache.test");
    bool check2 = noCacheEngine->can(userId, "cache.test");
    bool check3 = noCacheEngine->can(userId, "cache.test");
    
    EXPECT_TRUE(check1);
    EXPECT_TRUE(check2);
    EXPECT_TRUE(check3);
    
    // All checks should evaluate fresh (no cache to verify, but should work correctly)
}

/**
 * Integration Test 15.7: Audit logging flow
 * 
 * This test verifies the complete audit logging flow:
 * 1. Make authorization decisions and verify they're logged
 * 2. Verify audit log contains complete information
 * 3. Test logging all decisions (grants and denials)
 * 4. Test logging denials only
 * 5. Query audit logs by user
 * 6. Query audit logs by permission
 * 7. Query audit logs by time range
 * 8. Test audit log filtering
 * 
 * This integration test covers the interaction between:
 * - AuthorizationAuditor (audit log management)
 * - AuthorizationEngine (triggering audit logging)
 * - DatabaseConnection (persistent audit storage)
 * 
 * Requirements: 10.1, 10.2, 10.3, 10.4, 10.5, 10.6
 */
TEST_F(AuthorizationIntegrationTest, AuditLoggingFlow) {
    int userId = 700;
    auto user = createTestUser(userId, "audituser");
    
    // Set up user with some permissions
    auto role = permRepo->createRole("auditor", "Auditor role");
    ASSERT_NE(role, nullptr);
    permRepo->addPermissionToRole(role->getId(), Permission("audit.read"));
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Step 1 & 2: Make authorization decisions and verify they're logged with complete info
    // (Requirements 10.1, 10.2, 10.3)
    
    // Create context for authorization
    AuthorizationContext ctx;
    ctx.user = user;
    ctx.permission = Permission("audit.read");
    ctx.ipAddress = "192.168.1.50";
    ctx.userAgent = "TestAgent/1.0";
    ctx.timestamp = Poco::DateTime();
    
    // Make authorization decision (should succeed)
    AuthorizationDecision decision1 = authzEngine->authorize(ctx);
    EXPECT_TRUE(decision1.granted);
    
    // Make another decision that should fail
    ctx.permission = Permission("audit.write");
    AuthorizationDecision decision2 = authzEngine->authorize(ctx);
    EXPECT_FALSE(decision2.granted);
    
    // Query audit log
    Poco::DateTime from;
    from -= Poco::Timespan(0, 0, 1, 0, 0);  // 1 minute ago
    Poco::DateTime to;
    to += Poco::Timespan(0, 0, 1, 0, 0);  // 1 minute from now
    
    auto auditEntries = auditor->findByUser(userId, from, to);
    
    // Verify audit entries exist
    EXPECT_GT(auditEntries.size(), 0);
    
    // Verify audit log contains complete information (Requirement 10.3)
    bool foundDenial = false;
    for (const auto& entry : auditEntries) {
        EXPECT_EQ(entry.userId, userId);
        EXPECT_EQ(entry.username, "audituser");
        EXPECT_FALSE(entry.permission.empty());
        EXPECT_FALSE(entry.reason.empty());
        EXPECT_EQ(entry.ipAddress, "192.168.1.50");
        EXPECT_EQ(entry.userAgent, "TestAgent/1.0");
        
        if (!entry.granted && entry.permission == "audit.write") {
            foundDenial = true;
        }
    }
    
    // By default, auditor logs denials only, so we should find the denial
    EXPECT_TRUE(foundDenial);
    
    // Step 3: Test logging all decisions (grants and denials) (Requirement 10.4)
    auto allLoggingAuditor = std::make_shared<AuthorizationAuditor>(db, true, true);  // log granted too
    
    auto allLoggingEngine = std::make_shared<AuthorizationEngine>(
        permRepo, policyEngine, cache, allLoggingAuditor
    );
    
    int userId2 = 701;
    auto user2 = createTestUser(userId2, "allloguser");
    permRepo->assignRoleToUser(userId2, role->getId());
    
    // Make both successful and failed checks
    AuthorizationContext ctx2;
    ctx2.user = user2;
    ctx2.permission = Permission("audit.read");
    ctx2.ipAddress = "192.168.1.51";
    ctx2.userAgent = "TestAgent/1.0";
    ctx2.timestamp = Poco::DateTime();
    
    AuthorizationDecision grantDecision = allLoggingEngine->authorize(ctx2);
    EXPECT_TRUE(grantDecision.granted);
    
    ctx2.permission = Permission("audit.delete");
    AuthorizationDecision denyDecision = allLoggingEngine->authorize(ctx2);
    EXPECT_FALSE(denyDecision.granted);
    
    // Query audit log for this user
    auto allEntries = allLoggingAuditor->findByUser(userId2, from, to);
    
    // Should have both granted and denied entries
    bool foundGrant = false;
    bool foundDeny = false;
    
    for (const auto& entry : allEntries) {
        if (entry.granted && entry.permission == "audit.read") {
            foundGrant = true;
        }
        if (!entry.granted && entry.permission == "audit.delete") {
            foundDeny = true;
        }
    }
    
    EXPECT_TRUE(foundGrant);
    EXPECT_TRUE(foundDeny);
    
    // Step 4: Test logging denials only (Requirement 10.5)
    // This is the default behavior we tested in Step 1-2
    // Verify the original auditor only logged denials
    auto originalEntries = auditor->findByUser(userId, from, to);
    
    for (const auto& entry : originalEntries) {
        // All entries should be denials (granted = false)
        EXPECT_FALSE(entry.granted);
    }
    
    // Step 5: Query audit logs by user (Requirement 10.6)
    auto userEntries = auditor->findByUser(userId, from, to);
    
    // All entries should be for the specified user
    for (const auto& entry : userEntries) {
        EXPECT_EQ(entry.userId, userId);
    }
    
    // Step 6: Query audit logs by permission (Requirement 10.6)
    auto permEntries = auditor->findByPermission("audit.write", from, to);
    
    // All entries should be for the specified permission
    for (const auto& entry : permEntries) {
        EXPECT_EQ(entry.permission, "audit.write");
    }
    
    // Step 7: Query audit logs by time range (Requirement 10.6)
    // Create a narrow time range
    Poco::DateTime narrowFrom;
    narrowFrom -= Poco::Timespan(0, 0, 0, 10, 0);  // 10 seconds ago
    Poco::DateTime narrowTo;
    narrowTo += Poco::Timespan(0, 0, 0, 10, 0);  // 10 seconds from now
    
    auto timeRangeEntries = auditor->findByUser(userId, narrowFrom, narrowTo);
    
    // All entries should be within the time range
    for (const auto& entry : timeRangeEntries) {
        EXPECT_GE(entry.timestamp, narrowFrom);
        EXPECT_LE(entry.timestamp, narrowTo);
    }
    
    // Step 8: Test audit log filtering - find only denials (Requirement 10.6)
    auto denialEntries = auditor->findDenials(from, to);
    
    // All entries should be denials
    for (const auto& entry : denialEntries) {
        EXPECT_FALSE(entry.granted);
    }
    
    // Verify we have some denial entries
    EXPECT_GT(denialEntries.size(), 0);
}
