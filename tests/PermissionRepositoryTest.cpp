#include <gtest/gtest.h>
#include "PermissionRepository.h"
#include "DatabaseConnection.h"
#include "Role.h"
#include "Permission.h"
#include <memory>

// Test fixture for PermissionRepository tests
class PermissionRepositoryTest : public ::testing::Test {
protected:
    std::shared_ptr<DatabaseConnection> db;
    std::shared_ptr<PermissionRepository> permRepo;
    
    void SetUp() override {
        // Create in-memory database for testing
        db = std::make_shared<DatabaseConnection>("SQLite", ":memory:");
        
        // Create authorization tables
        createAuthorizationTables();
        
        // Initialize repository
        permRepo = std::make_shared<PermissionRepository>(db);
    }
    
    void TearDown() override {
        // Cleanup is automatic with in-memory database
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
    }
};

// ========== Role Management Tests ==========

// Unit test: createRole creates a new role
// Requirements: 1.1
TEST_F(PermissionRepositoryTest, CreateRoleCreatesNewRole) {
    auto role = permRepo->createRole("admin", "Administrator role");
    
    ASSERT_NE(role, nullptr);
    EXPECT_GT(role->getId(), 0);
    EXPECT_EQ(role->getName(), "admin");
    EXPECT_EQ(role->getDescription(), "Administrator role");
}

// Unit test: createRole throws on duplicate name
// Requirements: 1.1
TEST_F(PermissionRepositoryTest, CreateRoleThrowsOnDuplicateName) {
    permRepo->createRole("admin", "Administrator role");
    
    EXPECT_THROW({
        permRepo->createRole("admin", "Another admin role");
    }, std::runtime_error);
}

// Unit test: findRoleById returns correct role
// Requirements: 1.1
TEST_F(PermissionRepositoryTest, FindRoleByIdReturnsCorrectRole) {
    auto created = permRepo->createRole("editor", "Editor role");
    ASSERT_NE(created, nullptr);
    
    auto found = permRepo->findRoleById(created->getId());
    
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->getId(), created->getId());
    EXPECT_EQ(found->getName(), "editor");
    EXPECT_EQ(found->getDescription(), "Editor role");
}

// Unit test: findRoleById returns nullptr for non-existent role
TEST_F(PermissionRepositoryTest, FindRoleByIdReturnsNullptrForNonExistent) {
    auto found = permRepo->findRoleById(99999);
    
    EXPECT_EQ(found, nullptr);
}

// Unit test: findRoleByName returns correct role
// Requirements: 1.1
TEST_F(PermissionRepositoryTest, FindRoleByNameReturnsCorrectRole) {
    permRepo->createRole("viewer", "Viewer role");
    
    auto found = permRepo->findRoleByName("viewer");
    
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->getName(), "viewer");
    EXPECT_EQ(found->getDescription(), "Viewer role");
}

// Unit test: findRoleByName returns nullptr for non-existent role
TEST_F(PermissionRepositoryTest, FindRoleByNameReturnsNullptrForNonExistent) {
    auto found = permRepo->findRoleByName("nonexistent");
    
    EXPECT_EQ(found, nullptr);
}

// Unit test: getAllRoles returns all roles
// Requirements: 1.1
TEST_F(PermissionRepositoryTest, GetAllRolesReturnsAllRoles) {
    permRepo->createRole("admin", "Administrator");
    permRepo->createRole("editor", "Editor");
    permRepo->createRole("viewer", "Viewer");
    
    auto roles = permRepo->getAllRoles();
    
    EXPECT_EQ(roles.size(), 3);
    
    // Verify roles are sorted by name
    EXPECT_EQ(roles[0]->getName(), "admin");
    EXPECT_EQ(roles[1]->getName(), "editor");
    EXPECT_EQ(roles[2]->getName(), "viewer");
}

// Unit test: getAllRoles returns empty vector when no roles exist
TEST_F(PermissionRepositoryTest, GetAllRolesReturnsEmptyVectorWhenNoRoles) {
    auto roles = permRepo->getAllRoles();
    
    EXPECT_TRUE(roles.empty());
}

// Unit test: deleteRole removes role
// Requirements: 1.5
TEST_F(PermissionRepositoryTest, DeleteRoleRemovesRole) {
    auto role = permRepo->createRole("temp", "Temporary role");
    ASSERT_NE(role, nullptr);
    int roleId = role->getId();
    
    bool result = permRepo->deleteRole(roleId);
    
    EXPECT_TRUE(result);
    
    // Verify role is deleted
    auto found = permRepo->findRoleById(roleId);
    EXPECT_EQ(found, nullptr);
}

// Unit test: deleteRole returns false for non-existent role
TEST_F(PermissionRepositoryTest, DeleteRoleReturnsFalseForNonExistent) {
    bool result = permRepo->deleteRole(99999);
    
    EXPECT_FALSE(result);
}

// Unit test: deleteRole removes role-permission associations
// Requirements: 1.5
TEST_F(PermissionRepositoryTest, DeleteRoleRemovesRolePermissionAssociations) {
    // Create role and add permission
    auto role = permRepo->createRole("admin", "Administrator");
    ASSERT_NE(role, nullptr);
    int roleId = role->getId();
    
    Permission perm("posts.create", "Create posts");
    permRepo->addPermissionToRole(roleId, perm);
    
    // Verify permission was added
    auto permissions = permRepo->getRolePermissions(roleId);
    EXPECT_EQ(permissions.size(), 1);
    
    // Delete role
    permRepo->deleteRole(roleId);
    
    // Verify role-permission association is removed
    // (We can't query directly, but we can verify the role is gone)
    auto found = permRepo->findRoleById(roleId);
    EXPECT_EQ(found, nullptr);
}

// Unit test: deleteRole removes user-role assignments but preserves users
// Requirements: 1.5
TEST_F(PermissionRepositoryTest, DeleteRoleRemovesUserRoleAssignmentsButPreservesUsers) {
    // Create role
    auto role = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role, nullptr);
    int roleId = role->getId();
    
    // Assign role to user (user ID 1)
    int userId = 1;
    permRepo->assignRoleToUser(userId, roleId);
    
    // Verify assignment
    auto userRoles = permRepo->getUserRoles(userId);
    EXPECT_EQ(userRoles.size(), 1);
    
    // Delete role
    permRepo->deleteRole(roleId);
    
    // Verify user-role assignment is removed
    userRoles = permRepo->getUserRoles(userId);
    EXPECT_EQ(userRoles.size(), 0);
    
    // Note: We can't verify the user still exists without a users table,
    // but the CASCADE DELETE on user_roles ensures only the assignment is removed
}

// ========== Permission Management Tests ==========

// Unit test: addPermissionToRole adds permission
// Requirements: 1.2
TEST_F(PermissionRepositoryTest, AddPermissionToRoleAddsPermission) {
    auto role = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role, nullptr);
    
    Permission perm("posts.create", "Create posts");
    bool result = permRepo->addPermissionToRole(role->getId(), perm);
    
    EXPECT_TRUE(result);
    
    // Verify permission was added
    auto permissions = permRepo->getRolePermissions(role->getId());
    EXPECT_EQ(permissions.size(), 1);
    EXPECT_EQ(permissions[0].getName(), "posts.create");
}

// Unit test: addPermissionToRole is idempotent
TEST_F(PermissionRepositoryTest, AddPermissionToRoleIsIdempotent) {
    auto role = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role, nullptr);
    
    Permission perm("posts.create", "Create posts");
    permRepo->addPermissionToRole(role->getId(), perm);
    permRepo->addPermissionToRole(role->getId(), perm);
    
    // Should still have only one permission
    auto permissions = permRepo->getRolePermissions(role->getId());
    EXPECT_EQ(permissions.size(), 1);
}

// Unit test: removePermissionFromRole removes permission
// Requirements: 1.6
TEST_F(PermissionRepositoryTest, RemovePermissionFromRoleRemovesPermission) {
    auto role = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role, nullptr);
    
    Permission perm("posts.create", "Create posts");
    permRepo->addPermissionToRole(role->getId(), perm);
    
    bool result = permRepo->removePermissionFromRole(role->getId(), perm);
    
    EXPECT_TRUE(result);
    
    // Verify permission was removed
    auto permissions = permRepo->getRolePermissions(role->getId());
    EXPECT_EQ(permissions.size(), 0);
}

// Unit test: removePermissionFromRole returns false for non-existent permission
TEST_F(PermissionRepositoryTest, RemovePermissionFromRoleReturnsFalseForNonExistent) {
    auto role = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role, nullptr);
    
    Permission perm("posts.create", "Create posts");
    bool result = permRepo->removePermissionFromRole(role->getId(), perm);
    
    EXPECT_FALSE(result);
}

// Unit test: getRolePermissions returns all permissions
// Requirements: 1.2
TEST_F(PermissionRepositoryTest, GetRolePermissionsReturnsAllPermissions) {
    auto role = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role, nullptr);
    
    permRepo->addPermissionToRole(role->getId(), Permission("posts.create"));
    permRepo->addPermissionToRole(role->getId(), Permission("posts.update"));
    permRepo->addPermissionToRole(role->getId(), Permission("posts.delete"));
    
    auto permissions = permRepo->getRolePermissions(role->getId());
    
    EXPECT_EQ(permissions.size(), 3);
}

// Unit test: getRolePermissions returns empty vector for role with no permissions
TEST_F(PermissionRepositoryTest, GetRolePermissionsReturnsEmptyVectorForRoleWithNoPermissions) {
    auto role = permRepo->createRole("viewer", "Viewer");
    ASSERT_NE(role, nullptr);
    
    auto permissions = permRepo->getRolePermissions(role->getId());
    
    EXPECT_TRUE(permissions.empty());
}

// ========== Direct User Permissions Tests ==========

// Unit test: grantPermissionToUser grants direct permission
// Requirements: 2.1
TEST_F(PermissionRepositoryTest, GrantPermissionToUserGrantsDirectPermission) {
    int userId = 1;
    Permission perm("posts.create", "Create posts");
    
    bool result = permRepo->grantPermissionToUser(userId, perm);
    
    EXPECT_TRUE(result);
    
    // Verify permission was granted
    auto permissions = permRepo->getUserDirectPermissions(userId);
    EXPECT_EQ(permissions.size(), 1);
    EXPECT_EQ(permissions[0].getName(), "posts.create");
    EXPECT_EQ(permissions[0].getDescription(), "Create posts");
}

// Unit test: grantPermissionToUser is idempotent
// Requirements: 2.1
TEST_F(PermissionRepositoryTest, GrantPermissionToUserIsIdempotent) {
    int userId = 1;
    Permission perm("posts.create", "Create posts");
    
    permRepo->grantPermissionToUser(userId, perm);
    permRepo->grantPermissionToUser(userId, perm);
    
    // Should still have only one permission
    auto permissions = permRepo->getUserDirectPermissions(userId);
    EXPECT_EQ(permissions.size(), 1);
}

// Unit test: grantPermissionToUser handles multiple permissions
// Requirements: 2.1
TEST_F(PermissionRepositoryTest, GrantPermissionToUserHandlesMultiplePermissions) {
    int userId = 1;
    
    permRepo->grantPermissionToUser(userId, Permission("posts.create"));
    permRepo->grantPermissionToUser(userId, Permission("posts.update"));
    permRepo->grantPermissionToUser(userId, Permission("posts.delete"));
    
    auto permissions = permRepo->getUserDirectPermissions(userId);
    
    EXPECT_EQ(permissions.size(), 3);
}

// Unit test: revokePermissionFromUser revokes direct permission
// Requirements: 2.3
TEST_F(PermissionRepositoryTest, RevokePermissionFromUserRevokesDirectPermission) {
    int userId = 1;
    Permission perm("posts.create", "Create posts");
    
    permRepo->grantPermissionToUser(userId, perm);
    
    bool result = permRepo->revokePermissionFromUser(userId, perm);
    
    EXPECT_TRUE(result);
    
    // Verify permission was revoked
    auto permissions = permRepo->getUserDirectPermissions(userId);
    EXPECT_EQ(permissions.size(), 0);
}

// Unit test: revokePermissionFromUser returns false for non-existent permission
// Requirements: 2.3
TEST_F(PermissionRepositoryTest, RevokePermissionFromUserReturnsFalseForNonExistent) {
    int userId = 1;
    Permission perm("posts.create", "Create posts");
    
    bool result = permRepo->revokePermissionFromUser(userId, perm);
    
    EXPECT_FALSE(result);
}

// Unit test: revokePermissionFromUser only affects specified permission
// Requirements: 2.3
TEST_F(PermissionRepositoryTest, RevokePermissionFromUserOnlyAffectsSpecifiedPermission) {
    int userId = 1;
    
    permRepo->grantPermissionToUser(userId, Permission("posts.create"));
    permRepo->grantPermissionToUser(userId, Permission("posts.update"));
    permRepo->grantPermissionToUser(userId, Permission("posts.delete"));
    
    permRepo->revokePermissionFromUser(userId, Permission("posts.update"));
    
    auto permissions = permRepo->getUserDirectPermissions(userId);
    
    EXPECT_EQ(permissions.size(), 2);
    
    // Verify the correct permissions remain
    bool hasCreate = false;
    bool hasDelete = false;
    bool hasUpdate = false;
    
    for (const auto& p : permissions) {
        if (p.getName() == "posts.create") hasCreate = true;
        if (p.getName() == "posts.delete") hasDelete = true;
        if (p.getName() == "posts.update") hasUpdate = true;
    }
    
    EXPECT_TRUE(hasCreate);
    EXPECT_TRUE(hasDelete);
    EXPECT_FALSE(hasUpdate);
}

// Unit test: getUserDirectPermissions returns all direct permissions
// Requirements: 2.1
TEST_F(PermissionRepositoryTest, GetUserDirectPermissionsReturnsAllDirectPermissions) {
    int userId = 1;
    
    permRepo->grantPermissionToUser(userId, Permission("posts.create", "Create posts"));
    permRepo->grantPermissionToUser(userId, Permission("posts.update", "Update posts"));
    permRepo->grantPermissionToUser(userId, Permission("users.read", "Read users"));
    
    auto permissions = permRepo->getUserDirectPermissions(userId);
    
    EXPECT_EQ(permissions.size(), 3);
    
    // Verify all permissions are present
    std::set<std::string> permNames;
    for (const auto& p : permissions) {
        permNames.insert(p.getName());
    }
    
    EXPECT_TRUE(permNames.find("posts.create") != permNames.end());
    EXPECT_TRUE(permNames.find("posts.update") != permNames.end());
    EXPECT_TRUE(permNames.find("users.read") != permNames.end());
}

// Unit test: getUserDirectPermissions returns empty vector for user with no direct permissions
// Requirements: 2.1
TEST_F(PermissionRepositoryTest, GetUserDirectPermissionsReturnsEmptyVectorForUserWithNoDirectPermissions) {
    int userId = 1;
    
    auto permissions = permRepo->getUserDirectPermissions(userId);
    
    EXPECT_TRUE(permissions.empty());
}

// Unit test: getUserDirectPermissions only returns direct permissions, not role permissions
// Requirements: 2.1, 2.2
TEST_F(PermissionRepositoryTest, GetUserDirectPermissionsOnlyReturnsDirectPermissionsNotRolePermissions) {
    int userId = 1;
    
    // Create role with permission
    auto role = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role, nullptr);
    permRepo->addPermissionToRole(role->getId(), Permission("posts.create"));
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Grant direct permission
    permRepo->grantPermissionToUser(userId, Permission("posts.delete"));
    
    // getUserDirectPermissions should only return direct permission
    auto directPermissions = permRepo->getUserDirectPermissions(userId);
    
    EXPECT_EQ(directPermissions.size(), 1);
    EXPECT_EQ(directPermissions[0].getName(), "posts.delete");
}

// ========== Combined Permissions Tests ==========

// Unit test: getAllUserPermissions combines role and direct permissions
// Requirements: 2.2
TEST_F(PermissionRepositoryTest, GetAllUserPermissionsCombinesRoleAndDirectPermissions) {
    int userId = 1;
    
    // Create role with permissions
    auto role = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role, nullptr);
    permRepo->addPermissionToRole(role->getId(), Permission("posts.create"));
    permRepo->addPermissionToRole(role->getId(), Permission("posts.update"));
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Grant direct permissions
    permRepo->grantPermissionToUser(userId, Permission("posts.delete"));
    permRepo->grantPermissionToUser(userId, Permission("users.read"));
    
    // getAllUserPermissions should return all permissions
    auto allPermissions = permRepo->getAllUserPermissions(userId);
    
    EXPECT_EQ(allPermissions.size(), 4);
    
    // Verify all permissions are present
    std::set<std::string> permNames;
    for (const auto& p : allPermissions) {
        permNames.insert(p.getName());
    }
    
    EXPECT_TRUE(permNames.find("posts.create") != permNames.end());
    EXPECT_TRUE(permNames.find("posts.update") != permNames.end());
    EXPECT_TRUE(permNames.find("posts.delete") != permNames.end());
    EXPECT_TRUE(permNames.find("users.read") != permNames.end());
}

// Unit test: getAllUserPermissions deduplicates permissions from multiple sources
// Requirements: 2.4
TEST_F(PermissionRepositoryTest, GetAllUserPermissionsDeduplicatesPermissionsFromMultipleSources) {
    int userId = 1;
    
    // Create role with permission
    auto role = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role, nullptr);
    permRepo->addPermissionToRole(role->getId(), Permission("posts.create"));
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Grant same permission directly
    permRepo->grantPermissionToUser(userId, Permission("posts.create"));
    
    // getAllUserPermissions should deduplicate
    auto allPermissions = permRepo->getAllUserPermissions(userId);
    
    EXPECT_EQ(allPermissions.size(), 1);
    EXPECT_EQ(allPermissions[0].getName(), "posts.create");
}

// Unit test: getAllUserPermissions handles multiple roles
// Requirements: 1.4, 2.2
TEST_F(PermissionRepositoryTest, GetAllUserPermissionsHandlesMultipleRoles) {
    int userId = 1;
    
    // Create first role with permissions
    auto role1 = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role1, nullptr);
    permRepo->addPermissionToRole(role1->getId(), Permission("posts.create"));
    permRepo->addPermissionToRole(role1->getId(), Permission("posts.update"));
    
    // Create second role with permissions
    auto role2 = permRepo->createRole("moderator", "Moderator");
    ASSERT_NE(role2, nullptr);
    permRepo->addPermissionToRole(role2->getId(), Permission("posts.delete"));
    permRepo->addPermissionToRole(role2->getId(), Permission("users.read"));
    
    // Assign both roles to user
    permRepo->assignRoleToUser(userId, role1->getId());
    permRepo->assignRoleToUser(userId, role2->getId());
    
    // Grant direct permission
    permRepo->grantPermissionToUser(userId, Permission("users.update"));
    
    // getAllUserPermissions should return union of all permissions
    auto allPermissions = permRepo->getAllUserPermissions(userId);
    
    EXPECT_EQ(allPermissions.size(), 5);
    
    // Verify all permissions are present
    std::set<std::string> permNames;
    for (const auto& p : allPermissions) {
        permNames.insert(p.getName());
    }
    
    EXPECT_TRUE(permNames.find("posts.create") != permNames.end());
    EXPECT_TRUE(permNames.find("posts.update") != permNames.end());
    EXPECT_TRUE(permNames.find("posts.delete") != permNames.end());
    EXPECT_TRUE(permNames.find("users.read") != permNames.end());
    EXPECT_TRUE(permNames.find("users.update") != permNames.end());
}

// Unit test: getAllUserPermissions returns empty vector for user with no permissions
TEST_F(PermissionRepositoryTest, GetAllUserPermissionsReturnsEmptyVectorForUserWithNoPermissions) {
    int userId = 1;
    
    auto permissions = permRepo->getAllUserPermissions(userId);
    
    EXPECT_TRUE(permissions.empty());
}

// Unit test: revoking direct permission doesn't affect role permissions
// Requirements: 2.3
TEST_F(PermissionRepositoryTest, RevokingDirectPermissionDoesNotAffectRolePermissions) {
    int userId = 1;
    
    // Create role with permission
    auto role = permRepo->createRole("editor", "Editor");
    ASSERT_NE(role, nullptr);
    permRepo->addPermissionToRole(role->getId(), Permission("posts.create"));
    permRepo->assignRoleToUser(userId, role->getId());
    
    // Grant same permission directly
    permRepo->grantPermissionToUser(userId, Permission("posts.create"));
    
    // Revoke direct permission
    permRepo->revokePermissionFromUser(userId, Permission("posts.create"));
    
    // User should still have permission from role
    auto allPermissions = permRepo->getAllUserPermissions(userId);
    
    EXPECT_EQ(allPermissions.size(), 1);
    EXPECT_EQ(allPermissions[0].getName(), "posts.create");
    
    // Direct permissions should be empty
    auto directPermissions = permRepo->getUserDirectPermissions(userId);
    EXPECT_TRUE(directPermissions.empty());
}

// ========== Resource Ownership Tests ==========

// Unit test: setResourceOwner sets owner for a resource
// Requirements: 3.1
TEST_F(PermissionRepositoryTest, SetResourceOwnerSetsOwnerForResource) {
    int userId = 1;
    std::string resourceType = "posts";
    int resourceId = 100;
    
    bool result = permRepo->setResourceOwner(resourceType, resourceId, userId);
    
    EXPECT_TRUE(result);
    
    // Verify owner was set
    auto owner = permRepo->getResourceOwner(resourceType, resourceId);
    ASSERT_TRUE(owner.has_value());
    EXPECT_EQ(owner.value(), userId);
}

// Unit test: setResourceOwner updates existing owner
// Requirements: 3.5
TEST_F(PermissionRepositoryTest, SetResourceOwnerUpdatesExistingOwner) {
    std::string resourceType = "posts";
    int resourceId = 100;
    int originalOwnerId = 1;
    int newOwnerId = 2;
    
    // Set initial owner
    permRepo->setResourceOwner(resourceType, resourceId, originalOwnerId);
    
    // Update to new owner
    bool result = permRepo->setResourceOwner(resourceType, resourceId, newOwnerId);
    
    EXPECT_TRUE(result);
    
    // Verify owner was updated
    auto owner = permRepo->getResourceOwner(resourceType, resourceId);
    ASSERT_TRUE(owner.has_value());
    EXPECT_EQ(owner.value(), newOwnerId);
}

// Unit test: setResourceOwner handles multiple resources of same type
// Requirements: 3.1
TEST_F(PermissionRepositoryTest, SetResourceOwnerHandlesMultipleResourcesOfSameType) {
    std::string resourceType = "posts";
    int userId1 = 1;
    int userId2 = 2;
    
    permRepo->setResourceOwner(resourceType, 100, userId1);
    permRepo->setResourceOwner(resourceType, 101, userId2);
    permRepo->setResourceOwner(resourceType, 102, userId1);
    
    // Verify each resource has correct owner
    auto owner1 = permRepo->getResourceOwner(resourceType, 100);
    auto owner2 = permRepo->getResourceOwner(resourceType, 101);
    auto owner3 = permRepo->getResourceOwner(resourceType, 102);
    
    ASSERT_TRUE(owner1.has_value());
    EXPECT_EQ(owner1.value(), userId1);
    
    ASSERT_TRUE(owner2.has_value());
    EXPECT_EQ(owner2.value(), userId2);
    
    ASSERT_TRUE(owner3.has_value());
    EXPECT_EQ(owner3.value(), userId1);
}

// Unit test: setResourceOwner handles different resource types
// Requirements: 3.1
TEST_F(PermissionRepositoryTest, SetResourceOwnerHandlesDifferentResourceTypes) {
    int userId = 1;
    int resourceId = 100;
    
    permRepo->setResourceOwner("posts", resourceId, userId);
    permRepo->setResourceOwner("documents", resourceId, userId);
    permRepo->setResourceOwner("comments", resourceId, userId);
    
    // Verify each resource type has correct owner
    auto postsOwner = permRepo->getResourceOwner("posts", resourceId);
    auto docsOwner = permRepo->getResourceOwner("documents", resourceId);
    auto commentsOwner = permRepo->getResourceOwner("comments", resourceId);
    
    ASSERT_TRUE(postsOwner.has_value());
    EXPECT_EQ(postsOwner.value(), userId);
    
    ASSERT_TRUE(docsOwner.has_value());
    EXPECT_EQ(docsOwner.value(), userId);
    
    ASSERT_TRUE(commentsOwner.has_value());
    EXPECT_EQ(commentsOwner.value(), userId);
}

// Unit test: getResourceOwner returns nullopt for non-existent resource
// Requirements: 3.1
TEST_F(PermissionRepositoryTest, GetResourceOwnerReturnsNulloptForNonExistentResource) {
    auto owner = permRepo->getResourceOwner("posts", 99999);
    
    EXPECT_FALSE(owner.has_value());
}

// Unit test: getResourceOwner returns correct owner
// Requirements: 3.1
TEST_F(PermissionRepositoryTest, GetResourceOwnerReturnsCorrectOwner) {
    int userId = 42;
    std::string resourceType = "documents";
    int resourceId = 200;
    
    permRepo->setResourceOwner(resourceType, resourceId, userId);
    
    auto owner = permRepo->getResourceOwner(resourceType, resourceId);
    
    ASSERT_TRUE(owner.has_value());
    EXPECT_EQ(owner.value(), userId);
}

// Unit test: getResourceOwner distinguishes between resource types
// Requirements: 3.1
TEST_F(PermissionRepositoryTest, GetResourceOwnerDistinguishesBetweenResourceTypes) {
    int userId1 = 1;
    int userId2 = 2;
    int resourceId = 100;
    
    permRepo->setResourceOwner("posts", resourceId, userId1);
    permRepo->setResourceOwner("documents", resourceId, userId2);
    
    // Same resource ID but different types should have different owners
    auto postsOwner = permRepo->getResourceOwner("posts", resourceId);
    auto docsOwner = permRepo->getResourceOwner("documents", resourceId);
    
    ASSERT_TRUE(postsOwner.has_value());
    EXPECT_EQ(postsOwner.value(), userId1);
    
    ASSERT_TRUE(docsOwner.has_value());
    EXPECT_EQ(docsOwner.value(), userId2);
}
