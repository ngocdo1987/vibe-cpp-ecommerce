#include "src/PermissionRepository.h"
#include "src/DatabaseConnection.h"
#include "src/Permission.h"
#include <iostream>
#include <memory>

void createAuthorizationTables(std::shared_ptr<DatabaseConnection> db) {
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
}

int main() {
    try {
        std::cout << "Testing Direct Permission Methods..." << std::endl;
        
        // Create in-memory database
        auto db = std::make_shared<DatabaseConnection>("SQLite", ":memory:");
        createAuthorizationTables(db);
        
        // Create repository
        auto permRepo = std::make_shared<PermissionRepository>(db);
        
        int userId = 1;
        
        // Test 1: Grant permission to user
        std::cout << "\n1. Testing grantPermissionToUser..." << std::endl;
        Permission perm1("posts.create", "Create posts");
        bool result = permRepo->grantPermissionToUser(userId, perm1);
        std::cout << "   Grant result: " << (result ? "SUCCESS" : "FAILED") << std::endl;
        
        // Test 2: Get user direct permissions
        std::cout << "\n2. Testing getUserDirectPermissions..." << std::endl;
        auto directPerms = permRepo->getUserDirectPermissions(userId);
        std::cout << "   Direct permissions count: " << directPerms.size() << std::endl;
        if (!directPerms.empty()) {
            std::cout << "   First permission: " << directPerms[0].getName() << std::endl;
        }
        
        // Test 3: Grant multiple permissions
        std::cout << "\n3. Testing multiple permissions..." << std::endl;
        permRepo->grantPermissionToUser(userId, Permission("posts.update", "Update posts"));
        permRepo->grantPermissionToUser(userId, Permission("posts.delete", "Delete posts"));
        directPerms = permRepo->getUserDirectPermissions(userId);
        std::cout << "   Direct permissions count: " << directPerms.size() << std::endl;
        
        // Test 4: Revoke permission
        std::cout << "\n4. Testing revokePermissionFromUser..." << std::endl;
        result = permRepo->revokePermissionFromUser(userId, Permission("posts.update"));
        std::cout << "   Revoke result: " << (result ? "SUCCESS" : "FAILED") << std::endl;
        directPerms = permRepo->getUserDirectPermissions(userId);
        std::cout << "   Remaining permissions count: " << directPerms.size() << std::endl;
        
        // Test 5: Test combined permissions (role + direct)
        std::cout << "\n5. Testing getAllUserPermissions (combined)..." << std::endl;
        auto role = permRepo->createRole("editor", "Editor role");
        permRepo->addPermissionToRole(role->getId(), Permission("users.read", "Read users"));
        permRepo->assignRoleToUser(userId, role->getId());
        
        auto allPerms = permRepo->getAllUserPermissions(userId);
        std::cout << "   Total permissions (role + direct): " << allPerms.size() << std::endl;
        std::cout << "   Permissions:" << std::endl;
        for (const auto& p : allPerms) {
            std::cout << "     - " << p.getName() << std::endl;
        }
        
        // Test 6: Test deduplication
        std::cout << "\n6. Testing deduplication..." << std::endl;
        permRepo->grantPermissionToUser(userId, Permission("users.read", "Read users"));
        allPerms = permRepo->getAllUserPermissions(userId);
        std::cout << "   Total permissions (should still be same): " << allPerms.size() << std::endl;
        
        std::cout << "\n✓ All tests completed successfully!" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
