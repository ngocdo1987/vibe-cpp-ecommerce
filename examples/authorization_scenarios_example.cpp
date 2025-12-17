/**
 * Authorization Scenarios Example
 * 
 * This example demonstrates comprehensive authorization scenarios including:
 * - RBAC (Role-Based Access Control) with roles and permissions
 * - Direct permission assignment to users
 * - Ownership-based authorization
 * - Policy-based authorization
 * - Manual authorization checks in controllers
 * 
 * Requirements: All authorization requirements
 */

#include "../src/AuthorizationEngine.h"
#include "../src/PermissionRepository.h"
#include "../src/PolicyEngine.h"
#include "../src/AuthorizationCache.h"
#include "../src/AuthorizationAuditor.h"
#include "../src/AuthorizationMiddleware.h"
#include "../src/Permission.h"
#include "../src/Role.h"
#include "../src/UserIdentity.h"
#include "../src/DatabaseConnection.h"
#include "../src/Logger.h"
#include <iostream>
#include <memory>
#include <iomanip>

using namespace PocoWebFramework;

// Helper function to print section headers
void printSection(const std::string& title) {
    std::cout << "\n" << std::string(70, '=') << "\n";
    std::cout << title << "\n";
    std::cout << std::string(70, '=') << "\n\n";
}

// Helper function to print results
void printResult(const std::string& description, bool result) {
    std::cout << "  " << std::left << std::setw(50) << description 
              << ": " << (result ? "✓ ALLOWED" : "✗ DENIED") << "\n";
}

/**
 * Scenario 1: RBAC with Roles and Permissions
 * 
 * Demonstrates:
 * - Creating roles with permissions
 * - Assigning roles to users
 * - Checking permissions through roles
 * - Multiple roles granting union of permissions
 */
void demonstrateRBAC(std::shared_ptr<AuthorizationEngine> authzEngine,
                     std::shared_ptr<PermissionRepository> permRepo) {
    printSection("Scenario 1: Role-Based Access Control (RBAC)");
    
    std::cout << "Setting up RBAC scenario...\n\n";
    
    // Create roles
    auto adminRole = permRepo->createRole("admin", "Administrator with full access");
    auto editorRole = permRepo->createRole("editor", "Content editor");
    auto viewerRole = permRepo->createRole("viewer", "Read-only access");
    
    std::cout << "Created roles:\n";
    std::cout << "  - admin: " << adminRole->getDescription() << "\n";
    std::cout << "  - editor: " << editorRole->getDescription() << "\n";
    std::cout << "  - viewer: " << viewerRole->getDescription() << "\n\n";
    
    // Assign permissions to roles
    permRepo->addPermissionToRole(adminRole->getId(), Permission("posts.create"));
    permRepo->addPermissionToRole(adminRole->getId(), Permission("posts.read"));
    permRepo->addPermissionToRole(adminRole->getId(), Permission("posts.update"));
    permRepo->addPermissionToRole(adminRole->getId(), Permission("posts.delete"));
    permRepo->addPermissionToRole(adminRole->getId(), Permission("users.manage"));
    
    permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.create"));
    permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.read"));
    permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.update"));
    
    permRepo->addPermissionToRole(viewerRole->getId(), Permission("posts.read"));
    
    std::cout << "Assigned permissions to roles:\n";
    std::cout << "  - admin: posts.*, users.manage\n";
    std::cout << "  - editor: posts.create, posts.read, posts.update\n";
    std::cout << "  - viewer: posts.read\n\n";
    
    // Create users and assign roles
    int adminUserId = 1;
    int editorUserId = 2;
    int viewerUserId = 3;
    int multiRoleUserId = 4;
    
    permRepo->assignRoleToUser(adminUserId, adminRole->getId());
    permRepo->assignRoleToUser(editorUserId, editorRole->getId());
    permRepo->assignRoleToUser(viewerUserId, viewerRole->getId());
    
    // Assign multiple roles to one user
    permRepo->assignRoleToUser(multiRoleUserId, editorRole->getId());
    permRepo->assignRoleToUser(multiRoleUserId, viewerRole->getId());
    
    std::cout << "Assigned roles to users:\n";
    std::cout << "  - User 1 (Alice): admin\n";
    std::cout << "  - User 2 (Bob): editor\n";
    std::cout << "  - User 3 (Charlie): viewer\n";
    std::cout << "  - User 4 (Diana): editor + viewer (multiple roles)\n\n";
    
    // Test permissions
    std::cout << "Testing permissions:\n\n";
    
    std::cout << "Admin (Alice) permissions:\n";
    printResult("Can create posts", authzEngine->can(adminUserId, "posts.create"));
    printResult("Can read posts", authzEngine->can(adminUserId, "posts.read"));
    printResult("Can update posts", authzEngine->can(adminUserId, "posts.update"));
    printResult("Can delete posts", authzEngine->can(adminUserId, "posts.delete"));
    printResult("Can manage users", authzEngine->can(adminUserId, "users.manage"));
    
    std::cout << "\nEditor (Bob) permissions:\n";
    printResult("Can create posts", authzEngine->can(editorUserId, "posts.create"));
    printResult("Can read posts", authzEngine->can(editorUserId, "posts.read"));
    printResult("Can update posts", authzEngine->can(editorUserId, "posts.update"));
    printResult("Can delete posts", authzEngine->can(editorUserId, "posts.delete"));
    printResult("Can manage users", authzEngine->can(editorUserId, "users.manage"));
    
    std::cout << "\nViewer (Charlie) permissions:\n";
    printResult("Can create posts", authzEngine->can(viewerUserId, "posts.create"));
    printResult("Can read posts", authzEngine->can(viewerUserId, "posts.read"));
    printResult("Can update posts", authzEngine->can(viewerUserId, "posts.update"));
    printResult("Can delete posts", authzEngine->can(viewerUserId, "posts.delete"));
    
    std::cout << "\nMulti-role user (Diana) permissions:\n";
    printResult("Can create posts (from editor)", authzEngine->can(multiRoleUserId, "posts.create"));
    printResult("Can read posts (from both)", authzEngine->can(multiRoleUserId, "posts.read"));
    printResult("Can update posts (from editor)", authzEngine->can(multiRoleUserId, "posts.update"));
    printResult("Can delete posts", authzEngine->can(multiRoleUserId, "posts.delete"));
}

/**
 * Scenario 2: Direct Permission Assignment
 * 
 * Demonstrates:
 * - Granting permissions directly to users
 * - Combined role-based and direct permissions
 * - Revoking direct permissions
 */
void demonstrateDirectPermissions(std::shared_ptr<AuthorizationEngine> authzEngine,
                                  std::shared_ptr<PermissionRepository> permRepo) {
    printSection("Scenario 2: Direct Permission Assignment");
    
    std::cout << "Setting up direct permissions scenario...\n\n";
    
    // User with viewer role
    int userId = 5;
    auto viewerRole = permRepo->findRoleByName("viewer");
    permRepo->assignRoleToUser(userId, viewerRole->getId());
    
    std::cout << "User 5 (Eve) has viewer role (posts.read only)\n\n";
    
    std::cout << "Initial permissions:\n";
    printResult("Can read posts (from role)", authzEngine->can(userId, "posts.read"));
    printResult("Can create posts", authzEngine->can(userId, "posts.create"));
    printResult("Can update posts", authzEngine->can(userId, "posts.update"));
    
    // Grant direct permission
    std::cout << "\nGranting direct permission: posts.create\n\n";
    permRepo->grantPermissionToUser(userId, Permission("posts.create"));
    
    std::cout << "After granting direct permission:\n";
    printResult("Can read posts (from role)", authzEngine->can(userId, "posts.read"));
    printResult("Can create posts (direct)", authzEngine->can(userId, "posts.create"));
    printResult("Can update posts", authzEngine->can(userId, "posts.update"));
    
    // Grant another direct permission
    std::cout << "\nGranting another direct permission: posts.update\n\n";
    permRepo->grantPermissionToUser(userId, Permission("posts.update"));
    
    std::cout << "After granting second direct permission:\n";
    printResult("Can read posts (from role)", authzEngine->can(userId, "posts.read"));
    printResult("Can create posts (direct)", authzEngine->can(userId, "posts.create"));
    printResult("Can update posts (direct)", authzEngine->can(userId, "posts.update"));
    printResult("Can delete posts", authzEngine->can(userId, "posts.delete"));
    
    // Revoke direct permission
    std::cout << "\nRevoking direct permission: posts.create\n\n";
    permRepo->revokePermissionFromUser(userId, Permission("posts.create"));
    
    std::cout << "After revoking direct permission:\n";
    printResult("Can read posts (from role)", authzEngine->can(userId, "posts.read"));
    printResult("Can create posts", authzEngine->can(userId, "posts.create"));
    printResult("Can update posts (direct)", authzEngine->can(userId, "posts.update"));
    
    std::cout << "\nNote: Role-based permissions remain unaffected by direct permission changes\n";
}

/**
 * Scenario 3: Ownership-Based Authorization
 * 
 * Demonstrates:
 * - Setting resource ownership
 * - Owner implicit permissions
 * - Non-owner permission denial
 * - Ownership transfer
 */
void demonstrateOwnershipBased(std::shared_ptr<AuthorizationEngine> authzEngine,
                                std::shared_ptr<PermissionRepository> permRepo) {
    printSection("Scenario 3: Ownership-Based Authorization");
    
    std::cout << "Setting up ownership-based authorization scenario...\n\n";
    
    int ownerId = 6;
    int nonOwnerId = 7;
    int postId = 101;
    
    std::cout << "User 6 (Frank) creates post #101\n";
    std::cout << "User 7 (Grace) is another user\n\n";
    
    // Set resource ownership
    permRepo->setResourceOwner("posts", postId, ownerId);
    
    std::cout << "Testing ownership-based permissions:\n\n";
    
    std::cout << "Owner (Frank) permissions on post #101:\n";
    printResult("Can read own post", authzEngine->can(ownerId, "posts.read", "posts", postId));
    printResult("Can update own post", authzEngine->can(ownerId, "posts.update", "posts", postId));
    printResult("Can delete own post", authzEngine->can(ownerId, "posts.delete", "posts", postId));
    
    std::cout << "\nNon-owner (Grace) permissions on post #101:\n";
    printResult("Can read other's post", authzEngine->can(nonOwnerId, "posts.read", "posts", postId));
    printResult("Can update other's post", authzEngine->can(nonOwnerId, "posts.update", "posts", postId));
    printResult("Can delete other's post", authzEngine->can(nonOwnerId, "posts.delete", "posts", postId));
    
    // Verify ownership
    std::cout << "\nVerifying ownership:\n";
    printResult("Frank owns post #101", authzEngine->owns(ownerId, "posts", postId));
    printResult("Grace owns post #101", authzEngine->owns(nonOwnerId, "posts", postId));
    
    // Transfer ownership
    std::cout << "\nTransferring ownership from Frank to Grace...\n\n";
    permRepo->setResourceOwner("posts", postId, nonOwnerId);
    
    std::cout << "After ownership transfer:\n\n";
    
    std::cout << "Frank (former owner) permissions:\n";
    printResult("Can update post #101", authzEngine->can(ownerId, "posts.update", "posts", postId));
    printResult("Owns post #101", authzEngine->owns(ownerId, "posts", postId));
    
    std::cout << "\nGrace (new owner) permissions:\n";
    printResult("Can update post #101", authzEngine->can(nonOwnerId, "posts.update", "posts", postId));
    printResult("Owns post #101", authzEngine->owns(nonOwnerId, "posts", postId));
}

/**
 * Scenario 4: Policy-Based Authorization
 * 
 * Demonstrates:
 * - Custom policy evaluation
 * - Policy composition (AND/OR logic)
 * - Context-aware authorization
 */
void demonstratePolicyBased(std::shared_ptr<AuthorizationEngine> authzEngine,
                            std::shared_ptr<PolicyEngine> policyEngine) {
    printSection("Scenario 4: Policy-Based Authorization");
    
    std::cout << "Setting up policy-based authorization scenario...\n\n";
    
    // Register custom policies
    policyEngine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
        int hour = ctx.timestamp.hour();
        return hour >= 9 && hour < 17;
    });
    
    policyEngine->registerPolicy("weekday_only", [](const AuthorizationContext& ctx) {
        int dayOfWeek = ctx.timestamp.dayOfWeek();
        return dayOfWeek >= 1 && dayOfWeek <= 5;
    });
    
    policyEngine->registerPolicy("ip_whitelist", [](const AuthorizationContext& ctx) {
        static const std::set<std::string> whitelist = {
            "127.0.0.1", "192.168.1.100", "10.0.0.1"
        };
        return whitelist.find(ctx.ipAddress) != whitelist.end();
    });
    
    policyEngine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
        auto userDept = ctx.requestData.find("user_department");
        auto resourceDept = ctx.resourceAttributes.find("department");
        if (userDept == ctx.requestData.end() || resourceDept == ctx.resourceAttributes.end()) {
            return false;
        }
        return userDept->second == resourceDept->second;
    });
    
    std::cout << "Registered policies:\n";
    std::cout << "  - business_hours: Allow only 9 AM - 5 PM\n";
    std::cout << "  - weekday_only: Allow only Monday-Friday\n";
    std::cout << "  - ip_whitelist: Allow only whitelisted IPs\n";
    std::cout << "  - own_department: Allow only same department\n\n";
    
    // Create test contexts
    auto user = std::make_shared<UserIdentity>(8, "henry", "henry@example.com");
    
    // Context 1: During business hours, weekday, whitelisted IP
    AuthorizationContext ctx1;
    ctx1.user = user;
    ctx1.permission = Permission("documents.read");
    ctx1.timestamp = Poco::DateTime(2024, 1, 15, 10, 0, 0); // Monday, 10 AM
    ctx1.ipAddress = "192.168.1.100";
    ctx1.requestData["user_department"] = "engineering";
    ctx1.resourceAttributes["department"] = "engineering";
    
    std::cout << "Context 1: Monday 10 AM, whitelisted IP, same department\n";
    printResult("business_hours policy", policyEngine->evaluatePolicy("business_hours", ctx1));
    printResult("weekday_only policy", policyEngine->evaluatePolicy("weekday_only", ctx1));
    printResult("ip_whitelist policy", policyEngine->evaluatePolicy("ip_whitelist", ctx1));
    printResult("own_department policy", policyEngine->evaluatePolicy("own_department", ctx1));
    
    // Test AND logic (all policies must pass)
    std::vector<std::string> allPolicies = {"business_hours", "weekday_only", "ip_whitelist", "own_department"};
    printResult("ALL policies (AND logic)", policyEngine->evaluateAll(allPolicies, ctx1));
    
    // Context 2: Outside business hours
    AuthorizationContext ctx2 = ctx1;
    ctx2.timestamp = Poco::DateTime(2024, 1, 15, 20, 0, 0); // Monday, 8 PM
    
    std::cout << "\nContext 2: Monday 8 PM (outside business hours)\n";
    printResult("business_hours policy", policyEngine->evaluatePolicy("business_hours", ctx2));
    printResult("ALL policies (AND logic)", policyEngine->evaluateAll(allPolicies, ctx2));
    
    // Context 3: Weekend
    AuthorizationContext ctx3 = ctx1;
    ctx3.timestamp = Poco::DateTime(2024, 1, 13, 10, 0, 0); // Saturday, 10 AM
    
    std::cout << "\nContext 3: Saturday 10 AM (weekend)\n";
    printResult("weekday_only policy", policyEngine->evaluatePolicy("weekday_only", ctx3));
    printResult("ALL policies (AND logic)", policyEngine->evaluateAll(allPolicies, ctx3));
    
    // Context 4: Non-whitelisted IP
    AuthorizationContext ctx4 = ctx1;
    ctx4.ipAddress = "203.0.113.1";
    
    std::cout << "\nContext 4: Non-whitelisted IP\n";
    printResult("ip_whitelist policy", policyEngine->evaluatePolicy("ip_whitelist", ctx4));
    printResult("ALL policies (AND logic)", policyEngine->evaluateAll(allPolicies, ctx4));
    
    // Context 5: Different department
    AuthorizationContext ctx5 = ctx1;
    ctx5.requestData["user_department"] = "marketing";
    
    std::cout << "\nContext 5: Different department\n";
    printResult("own_department policy", policyEngine->evaluatePolicy("own_department", ctx5));
    printResult("ALL policies (AND logic)", policyEngine->evaluateAll(allPolicies, ctx5));
    
    // Test OR logic (any policy can pass)
    std::vector<std::string> somePolicies = {"business_hours", "weekday_only"};
    
    std::cout << "\nTesting OR logic (business_hours OR weekday_only):\n";
    std::cout << "Context: Saturday 8 PM (both fail)\n";
    AuthorizationContext ctx6;
    ctx6.user = user;
    ctx6.timestamp = Poco::DateTime(2024, 1, 13, 20, 0, 0); // Saturday, 8 PM
    printResult("ANY policies (OR logic)", policyEngine->evaluateAny(somePolicies, ctx6));
    
    std::cout << "\nContext: Saturday 10 AM (weekday fails, business_hours passes)\n";
    AuthorizationContext ctx7;
    ctx7.user = user;
    ctx7.timestamp = Poco::DateTime(2024, 1, 13, 10, 0, 0); // Saturday, 10 AM
    printResult("ANY policies (OR logic)", policyEngine->evaluateAny(somePolicies, ctx7));
}

/**
 * Scenario 5: Manual Authorization Checks in Controllers
 * 
 * Demonstrates:
 * - Manual permission checks
 * - Multiple permission checks (canAny, canAll)
 * - Authorization with resource context
 * - Handling authorization failures
 */
void demonstrateManualChecks(std::shared_ptr<AuthorizationEngine> authzEngine,
                             std::shared_ptr<PermissionRepository> permRepo) {
    printSection("Scenario 5: Manual Authorization Checks in Controllers");
    
    std::cout << "Simulating controller authorization checks...\n\n";
    
    // Setup: Create users with different permissions
    int adminId = 9;
    int editorId = 10;
    int viewerId = 11;
    
    auto adminRole = permRepo->findRoleByName("admin");
    auto editorRole = permRepo->findRoleByName("editor");
    auto viewerRole = permRepo->findRoleByName("viewer");
    
    permRepo->assignRoleToUser(adminId, adminRole->getId());
    permRepo->assignRoleToUser(editorId, editorRole->getId());
    permRepo->assignRoleToUser(viewerId, viewerRole->getId());
    
    std::cout << "Users:\n";
    std::cout << "  - User 9 (Admin): Full access\n";
    std::cout << "  - User 10 (Editor): Create, read, update posts\n";
    std::cout << "  - User 11 (Viewer): Read-only\n\n";
    
    // Scenario 5.1: Simple permission check
    std::cout << "--- Controller Action: Create Post ---\n";
    std::cout << "Checking if user can create posts...\n\n";
    
    auto checkCreatePost = [&](int userId, const std::string& userName) {
        std::cout << userName << " attempts to create post:\n";
        if (authzEngine->can(userId, "posts.create")) {
            std::cout << "  ✓ Authorization passed - Creating post...\n";
        } else {
            std::cout << "  ✗ Authorization failed - 403 Forbidden\n";
        }
    };
    
    checkCreatePost(adminId, "Admin");
    checkCreatePost(editorId, "Editor");
    checkCreatePost(viewerId, "Viewer");
    
    // Scenario 5.2: Multiple permission check (OR logic)
    std::cout << "\n--- Controller Action: Moderate Content ---\n";
    std::cout << "Checking if user has moderator OR admin access...\n\n";
    
    // Grant moderator permission to editor
    permRepo->grantPermissionToUser(editorId, Permission("content.moderate"));
    
    auto checkModerate = [&](int userId, const std::string& userName) {
        std::cout << userName << " attempts to moderate:\n";
        std::vector<std::string> requiredPerms = {"content.moderate", "users.manage"};
        if (authzEngine->canAny(userId, requiredPerms)) {
            std::cout << "  ✓ Authorization passed - User has moderator or admin access\n";
        } else {
            std::cout << "  ✗ Authorization failed - Requires moderator or admin role\n";
        }
    };
    
    checkModerate(adminId, "Admin");
    checkModerate(editorId, "Editor");
    checkModerate(viewerId, "Viewer");
    
    // Scenario 5.3: Multiple permission check (AND logic)
    std::cout << "\n--- Controller Action: Publish and Feature Post ---\n";
    std::cout << "Checking if user has BOTH publish AND feature permissions...\n\n";
    
    // Grant permissions
    permRepo->grantPermissionToUser(adminId, Permission("posts.publish"));
    permRepo->grantPermissionToUser(adminId, Permission("posts.feature"));
    permRepo->grantPermissionToUser(editorId, Permission("posts.publish"));
    
    auto checkPublishAndFeature = [&](int userId, const std::string& userName) {
        std::cout << userName << " attempts to publish and feature:\n";
        std::vector<std::string> requiredPerms = {"posts.publish", "posts.feature"};
        if (authzEngine->canAll(userId, requiredPerms)) {
            std::cout << "  ✓ Authorization passed - User has both permissions\n";
        } else {
            std::cout << "  ✗ Authorization failed - Requires both publish and feature permissions\n";
        }
    };
    
    checkPublishAndFeature(adminId, "Admin");
    checkPublishAndFeature(editorId, "Editor");
    checkPublishAndFeature(viewerId, "Viewer");
    
    // Scenario 5.4: Resource-specific check with ownership
    std::cout << "\n--- Controller Action: Update Post #202 ---\n";
    std::cout << "Checking ownership-based authorization...\n\n";
    
    int postId = 202;
    permRepo->setResourceOwner("posts", postId, editorId);
    
    auto checkUpdatePost = [&](int userId, const std::string& userName) {
        std::cout << userName << " attempts to update post #202:\n";
        
        // Check if user owns the post OR has admin privileges
        bool isOwner = authzEngine->owns(userId, "posts", postId);
        bool hasAdminAccess = authzEngine->can(userId, "users.manage");
        
        if (isOwner) {
            std::cout << "  ✓ Authorization passed - User owns the post\n";
        } else if (hasAdminAccess) {
            std::cout << "  ✓ Authorization passed - User has admin access\n";
        } else {
            std::cout << "  ✗ Authorization failed - Not the owner and no admin access\n";
        }
    };
    
    checkUpdatePost(adminId, "Admin");
    checkUpdatePost(editorId, "Editor (owner)");
    checkUpdatePost(viewerId, "Viewer");
    
    // Scenario 5.5: Policy-based check
    std::cout << "\n--- Controller Action: Financial Transaction ---\n";
    std::cout << "Checking policy-based authorization (business hours + IP whitelist)...\n\n";
    
    auto user = std::make_shared<UserIdentity>(adminId, "admin", "admin@example.com");
    
    AuthorizationContext ctx;
    ctx.user = user;
    ctx.permission = Permission("finance.transaction");
    ctx.timestamp = Poco::DateTime(2024, 1, 15, 14, 0, 0); // Monday, 2 PM
    ctx.ipAddress = "192.168.1.100";
    
    std::cout << "Admin attempts financial transaction:\n";
    std::cout << "  Time: Monday 2 PM\n";
    std::cout << "  IP: 192.168.1.100\n";
    
    auto decision = authzEngine->authorize(ctx);
    if (decision.granted) {
        std::cout << "  ✓ Authorization passed - " << decision.reason << "\n";
    } else {
        std::cout << "  ✗ Authorization failed - " << decision.reason << "\n";
    }
}

/**
 * Scenario 6: Complete Integration Example
 * 
 * Demonstrates a realistic application flow combining all authorization types
 */
void demonstrateCompleteIntegration(std::shared_ptr<AuthorizationEngine> authzEngine,
                                    std::shared_ptr<PermissionRepository> permRepo,
                                    std::shared_ptr<PolicyEngine> policyEngine) {
    printSection("Scenario 6: Complete Integration Example");
    
    std::cout << "Simulating a complete blog application authorization flow...\n\n";
    
    // Setup users
    int authorId = 12;
    int reviewerId = 13;
    int guestId = 14;
    
    // Create custom roles
    auto authorRole = permRepo->createRole("author", "Blog post author");
    auto reviewerRole = permRepo->createRole("reviewer", "Content reviewer");
    
    permRepo->addPermissionToRole(authorRole->getId(), Permission("posts.create"));
    permRepo->addPermissionToRole(authorRole->getId(), Permission("posts.read"));
    permRepo->addPermissionToRole(reviewerRole->getId(), Permission("posts.read"));
    permRepo->addPermissionToRole(reviewerRole->getId(), Permission("posts.review"));
    
    permRepo->assignRoleToUser(authorId, authorRole->getId());
    permRepo->assignRoleToUser(reviewerId, reviewerRole->getId());
    
    std::cout << "Application setup:\n";
    std::cout << "  - User 12 (Author): Can create and read posts\n";
    std::cout << "  - User 13 (Reviewer): Can read and review posts\n";
    std::cout << "  - User 14 (Guest): No permissions\n\n";
    
    // Flow 1: Author creates a post
    std::cout << "=== Flow 1: Author Creates Post ===\n\n";
    
    std::cout << "1. Author attempts to create post:\n";
    if (authzEngine->can(authorId, "posts.create")) {
        std::cout << "   ✓ Authorized - Creating post #301\n";
        int postId = 301;
        permRepo->setResourceOwner("posts", postId, authorId);
        std::cout << "   ✓ Post created and ownership recorded\n";
    } else {
        std::cout << "   ✗ Not authorized\n";
    }
    
    // Flow 2: Author updates their own post
    std::cout << "\n=== Flow 2: Author Updates Own Post ===\n\n";
    
    int postId = 301;
    std::cout << "1. Author attempts to update post #301:\n";
    if (authzEngine->owns(authorId, "posts", postId)) {
        std::cout << "   ✓ Authorized - Author owns the post\n";
        std::cout << "   ✓ Post updated\n";
    } else {
        std::cout << "   ✗ Not authorized - Not the owner\n";
    }
    
    // Flow 3: Reviewer reviews the post
    std::cout << "\n=== Flow 3: Reviewer Reviews Post ===\n\n";
    
    std::cout << "1. Reviewer attempts to review post #301:\n";
    if (authzEngine->can(reviewerId, "posts.review")) {
        std::cout << "   ✓ Authorized - Reviewer has review permission\n";
        std::cout << "   ✓ Review submitted\n";
    } else {
        std::cout << "   ✗ Not authorized\n";
    }
    
    std::cout << "\n2. Reviewer attempts to update post #301:\n";
    bool canUpdate = authzEngine->owns(reviewerId, "posts", postId) ||
                     authzEngine->can(reviewerId, "posts.update");
    if (canUpdate) {
        std::cout << "   ✓ Authorized\n";
    } else {
        std::cout << "   ✗ Not authorized - Not the owner and no update permission\n";
    }
    
    // Flow 4: Guest attempts access
    std::cout << "\n=== Flow 4: Guest Attempts Access ===\n\n";
    
    std::cout << "1. Guest attempts to read post #301:\n";
    if (authzEngine->can(guestId, "posts.read")) {
        std::cout << "   ✓ Authorized\n";
    } else {
        std::cout << "   ✗ Not authorized - No read permission\n";
    }
    
    std::cout << "\n2. Guest attempts to create post:\n";
    if (authzEngine->can(guestId, "posts.create")) {
        std::cout << "   ✓ Authorized\n";
    } else {
        std::cout << "   ✗ Not authorized - No create permission\n";
    }
    
    // Flow 5: Special permission grant
    std::cout << "\n=== Flow 5: Special Permission Grant ===\n\n";
    
    std::cout << "1. Granting guest direct read permission:\n";
    permRepo->grantPermissionToUser(guestId, Permission("posts.read"));
    std::cout << "   ✓ Direct permission granted\n";
    
    std::cout << "\n2. Guest attempts to read post #301 again:\n";
    if (authzEngine->can(guestId, "posts.read")) {
        std::cout << "   ✓ Authorized - Has direct permission\n";
        std::cout << "   ✓ Post displayed\n";
    } else {
        std::cout << "   ✗ Not authorized\n";
    }
    
    // Flow 6: Policy-based restriction
    std::cout << "\n=== Flow 6: Policy-Based Restriction ===\n\n";
    
    std::cout << "1. Applying business hours policy to sensitive operations:\n";
    
    auto user = std::make_shared<UserIdentity>(authorId, "author", "author@example.com");
    
    // During business hours
    AuthorizationContext ctx1;
    ctx1.user = user;
    ctx1.permission = Permission("posts.publish");
    ctx1.timestamp = Poco::DateTime(2024, 1, 15, 10, 0, 0); // Monday, 10 AM
    
    std::cout << "\n   Attempt 1: Monday 10 AM\n";
    if (policyEngine->evaluatePolicy("business_hours", ctx1)) {
        std::cout << "   ✓ Policy passed - Within business hours\n";
        std::cout << "   ✓ Post published\n";
    } else {
        std::cout << "   ✗ Policy failed - Outside business hours\n";
    }
    
    // Outside business hours
    AuthorizationContext ctx2 = ctx1;
    ctx2.timestamp = Poco::DateTime(2024, 1, 15, 22, 0, 0); // Monday, 10 PM
    
    std::cout << "\n   Attempt 2: Monday 10 PM\n";
    if (policyEngine->evaluatePolicy("business_hours", ctx2)) {
        std::cout << "   ✓ Policy passed\n";
    } else {
        std::cout << "   ✗ Policy failed - Outside business hours (9 AM - 5 PM)\n";
        std::cout << "   ✗ Publish operation denied\n";
    }
    
    std::cout << "\n=== Integration Example Complete ===\n";
}

/**
 * Main function - Run all scenarios
 */
int main() {
    try {
        std::cout << "\n";
        std::cout << "╔════════════════════════════════════════════════════════════════════╗\n";
        std::cout << "║     Authorization Scenarios - Comprehensive Examples              ║\n";
        std::cout << "╚════════════════════════════════════════════════════════════════════╝\n";
        
        // Initialize components
        auto logger = std::make_shared<Logger>("logs/authorization.log");
        auto db = std::make_shared<DatabaseConnection>("authorization_scenarios.db");
        
        // Initialize authorization system
        auto permRepo = std::make_shared<PermissionRepository>(db);
        auto policyEngine = std::make_shared<PolicyEngine>(logger);
        auto cache = std::make_shared<AuthorizationCache>(300, 10000);
        auto auditor = std::make_shared<AuthorizationAuditor>(db, true, false);
        auto authzEngine = std::make_shared<AuthorizationEngine>(
            permRepo, policyEngine, cache, auditor
        );
        
        // Run scenarios
        demonstrateRBAC(authzEngine, permRepo);
        demonstrateDirectPermissions(authzEngine, permRepo);
        demonstrateOwnershipBased(authzEngine, permRepo);
        demonstratePolicyBased(authzEngine, policyEngine);
        demonstrateManualChecks(authzEngine, permRepo);
        demonstrateCompleteIntegration(authzEngine, permRepo, policyEngine);
        
        std::cout << "\n";
        std::cout << "╔════════════════════════════════════════════════════════════════════╗\n";
        std::cout << "║     All Scenarios Completed Successfully                          ║\n";
        std::cout << "╚════════════════════════════════════════════════════════════════════╝\n";
        std::cout << "\n";
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
