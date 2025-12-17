#include "PermissionRepository.h"
#include <stdexcept>
#include <algorithm>
#include <set>

PermissionRepository::PermissionRepository(std::shared_ptr<DatabaseConnection> db)
    : _db(db) {
}

// ========== Role Management ==========

std::shared_ptr<Role> PermissionRepository::createRole(const std::string& name, 
                                                       const std::string& description) {
    try {
        // Check if role with this name already exists
        auto existing = findRoleByName(name);
        if (existing) {
            throw std::runtime_error("Role with name '" + name + "' already exists");
        }
        
        // Insert the new role
        std::string sql = "INSERT INTO roles (name, description) VALUES (?, ?)";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(name);
        params.push_back(description);
        
        _db->execute(sql, params);
        
        // Retrieve the created role
        return findRoleByName(name);
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to create role: " + std::string(e.what()));
    }
}

std::shared_ptr<Role> PermissionRepository::findRoleById(int id) {
    try {
        std::string sql = "SELECT id, name, description FROM roles WHERE id = ?";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(id);
        
        auto results = _db->query(sql, params);
        
        if (results.empty()) {
            return nullptr;
        }
        
        auto role = constructRoleFromRow(results[0]);
        
        // Load permissions for this role
        auto permissions = getRolePermissions(id);
        for (const auto& perm : permissions) {
            role->addPermission(perm);
        }
        
        return role;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to find role by ID: " + std::string(e.what()));
    }
}

std::shared_ptr<Role> PermissionRepository::findRoleByName(const std::string& name) {
    try {
        std::string sql = "SELECT id, name, description FROM roles WHERE name = ?";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(name);
        
        auto results = _db->query(sql, params);
        
        if (results.empty()) {
            return nullptr;
        }
        
        auto role = constructRoleFromRow(results[0]);
        
        // Load permissions for this role
        int roleId = role->getId();
        auto permissions = getRolePermissions(roleId);
        for (const auto& perm : permissions) {
            role->addPermission(perm);
        }
        
        return role;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to find role by name: " + std::string(e.what()));
    }
}

std::vector<std::shared_ptr<Role>> PermissionRepository::getAllRoles() {
    try {
        std::string sql = "SELECT id, name, description FROM roles ORDER BY name";
        auto results = _db->query(sql);
        
        std::vector<std::shared_ptr<Role>> roles;
        
        for (const auto& row : results) {
            auto role = constructRoleFromRow(row);
            
            // Load permissions for this role
            int roleId = role->getId();
            auto permissions = getRolePermissions(roleId);
            for (const auto& perm : permissions) {
                role->addPermission(perm);
            }
            
            roles.push_back(role);
        }
        
        return roles;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get all roles: " + std::string(e.what()));
    }
}

bool PermissionRepository::deleteRole(int roleId) {
    try {
        // Check if role exists
        auto role = findRoleById(roleId);
        if (!role) {
            return false;
        }
        
        // Delete the role (CASCADE will handle role_permissions and user_roles)
        std::string sql = "DELETE FROM roles WHERE id = ?";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(roleId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to delete role: " + std::string(e.what()));
    }
}

// ========== Permission Management ==========

bool PermissionRepository::addPermissionToRole(int roleId, const Permission& permission) {
    try {
        // Get or create the permission ID
        int permissionId = getOrCreatePermissionId(permission);
        
        // Check if association already exists
        std::string checkSql = "SELECT 1 FROM role_permissions WHERE role_id = ? AND permission_id = ?";
        std::vector<Poco::Dynamic::Var> checkParams;
        checkParams.push_back(roleId);
        checkParams.push_back(permissionId);
        
        auto existing = _db->query(checkSql, checkParams);
        if (!existing.empty()) {
            // Association already exists
            return true;
        }
        
        // Insert the association
        std::string sql = "INSERT INTO role_permissions (role_id, permission_id) VALUES (?, ?)";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(roleId);
        params.push_back(permissionId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to add permission to role: " + std::string(e.what()));
    }
}

bool PermissionRepository::removePermissionFromRole(int roleId, const Permission& permission) {
    try {
        // Find the permission ID
        std::string findPermSql = "SELECT id FROM permissions WHERE name = ?";
        std::vector<Poco::Dynamic::Var> findParams;
        findParams.push_back(permission.getName());
        
        auto permResults = _db->query(findPermSql, findParams);
        if (permResults.empty()) {
            // Permission doesn't exist, nothing to remove
            return false;
        }
        
        int permissionId = permResults[0]["id"].convert<int>();
        
        // Delete the association
        std::string sql = "DELETE FROM role_permissions WHERE role_id = ? AND permission_id = ?";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(roleId);
        params.push_back(permissionId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to remove permission from role: " + std::string(e.what()));
    }
}

std::vector<Permission> PermissionRepository::getRolePermissions(int roleId) {
    try {
        std::string sql = 
            "SELECT p.name, p.description "
            "FROM permissions p "
            "INNER JOIN role_permissions rp ON p.id = rp.permission_id "
            "WHERE rp.role_id = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(roleId);
        
        auto results = _db->query(sql, params);
        
        std::vector<Permission> permissions;
        for (const auto& row : results) {
            std::string name = row.at("name").convert<std::string>();
            std::string description = row.at("description").isEmpty() ? 
                "" : row.at("description").convert<std::string>();
            permissions.push_back(Permission(name, description));
        }
        
        return permissions;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get role permissions: " + std::string(e.what()));
    }
}

// ========== User-Role Assignments ==========

bool PermissionRepository::assignRoleToUser(int userId, int roleId) {
    try {
        // Check if assignment already exists
        std::string checkSql = "SELECT 1 FROM user_roles WHERE user_id = ? AND role_id = ?";
        std::vector<Poco::Dynamic::Var> checkParams;
        checkParams.push_back(userId);
        checkParams.push_back(roleId);
        
        auto existing = _db->query(checkSql, checkParams);
        if (!existing.empty()) {
            // Assignment already exists
            return true;
        }
        
        // Insert the assignment
        std::string sql = "INSERT INTO user_roles (user_id, role_id) VALUES (?, ?)";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(userId);
        params.push_back(roleId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to assign role to user: " + std::string(e.what()));
    }
}

bool PermissionRepository::removeRoleFromUser(int userId, int roleId) {
    try {
        std::string sql = "DELETE FROM user_roles WHERE user_id = ? AND role_id = ?";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(userId);
        params.push_back(roleId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to remove role from user: " + std::string(e.what()));
    }
}

std::vector<std::shared_ptr<Role>> PermissionRepository::getUserRoles(int userId) {
    try {
        // Optimized: Load roles and their permissions in a single query
        std::string sql = 
            "SELECT r.id, r.name, r.description, p.name as perm_name, p.description as perm_desc "
            "FROM roles r "
            "INNER JOIN user_roles ur ON r.id = ur.role_id "
            "LEFT JOIN role_permissions rp ON r.id = rp.role_id "
            "LEFT JOIN permissions p ON rp.permission_id = p.id "
            "WHERE ur.user_id = ? "
            "ORDER BY r.id";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(userId);
        
        auto results = _db->query(sql, params);
        
        std::vector<std::shared_ptr<Role>> roles;
        std::shared_ptr<Role> currentRole = nullptr;
        int currentRoleId = -1;
        
        for (const auto& row : results) {
            int roleId = row.at("id").convert<int>();
            
            // Create new role if we've moved to a different role
            if (roleId != currentRoleId) {
                if (currentRole) {
                    roles.push_back(currentRole);
                }
                currentRole = constructRoleFromRow(row);
                currentRoleId = roleId;
            }
            
            // Add permission to current role if it exists
            if (!row.at("perm_name").isEmpty()) {
                std::string permName = row.at("perm_name").convert<std::string>();
                std::string permDesc = row.at("perm_desc").isEmpty() ? 
                    "" : row.at("perm_desc").convert<std::string>();
                currentRole->addPermission(Permission(permName, permDesc));
            }
        }
        
        // Add the last role
        if (currentRole) {
            roles.push_back(currentRole);
        }
        
        return roles;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get user roles: " + std::string(e.what()));
    }
}

// ========== Direct User Permissions ==========

bool PermissionRepository::grantPermissionToUser(int userId, const Permission& permission) {
    try {
        // Get or create the permission ID
        int permissionId = getOrCreatePermissionId(permission);
        
        // Check if assignment already exists
        std::string checkSql = "SELECT 1 FROM user_permissions WHERE user_id = ? AND permission_id = ?";
        std::vector<Poco::Dynamic::Var> checkParams;
        checkParams.push_back(userId);
        checkParams.push_back(permissionId);
        
        auto existing = _db->query(checkSql, checkParams);
        if (!existing.empty()) {
            // Assignment already exists
            return true;
        }
        
        // Insert the assignment
        std::string sql = "INSERT INTO user_permissions (user_id, permission_id) VALUES (?, ?)";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(userId);
        params.push_back(permissionId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to grant permission to user: " + std::string(e.what()));
    }
}

bool PermissionRepository::revokePermissionFromUser(int userId, const Permission& permission) {
    try {
        // Find the permission ID
        std::string findPermSql = "SELECT id FROM permissions WHERE name = ?";
        std::vector<Poco::Dynamic::Var> findParams;
        findParams.push_back(permission.getName());
        
        auto permResults = _db->query(findPermSql, findParams);
        if (permResults.empty()) {
            // Permission doesn't exist, nothing to revoke
            return false;
        }
        
        int permissionId = permResults[0]["id"].convert<int>();
        
        // Delete the assignment
        std::string sql = "DELETE FROM user_permissions WHERE user_id = ? AND permission_id = ?";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(userId);
        params.push_back(permissionId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to revoke permission from user: " + std::string(e.what()));
    }
}

std::vector<Permission> PermissionRepository::getUserDirectPermissions(int userId) {
    try {
        std::string sql = 
            "SELECT p.name, p.description "
            "FROM permissions p "
            "INNER JOIN user_permissions up ON p.id = up.permission_id "
            "WHERE up.user_id = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(userId);
        
        auto results = _db->query(sql, params);
        
        std::vector<Permission> permissions;
        for (const auto& row : results) {
            std::string name = row.at("name").convert<std::string>();
            std::string description = row.at("description").isEmpty() ? 
                "" : row.at("description").convert<std::string>();
            permissions.push_back(Permission(name, description));
        }
        
        return permissions;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get user direct permissions: " + std::string(e.what()));
    }
}

// ========== Combined Permissions ==========

std::vector<Permission> PermissionRepository::getAllUserPermissions(int userId) {
    try {
        // Optimized: Use UNION to combine role and direct permissions in a single query
        std::string sql = 
            "SELECT DISTINCT p.name, p.description "
            "FROM permissions p "
            "WHERE p.id IN ( "
            "    SELECT rp.permission_id "
            "    FROM role_permissions rp "
            "    INNER JOIN user_roles ur ON rp.role_id = ur.role_id "
            "    WHERE ur.user_id = ? "
            "    UNION "
            "    SELECT up.permission_id "
            "    FROM user_permissions up "
            "    WHERE up.user_id = ? "
            ")";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(userId);
        params.push_back(userId);
        
        auto results = _db->query(sql, params);
        
        std::vector<Permission> permissions;
        permissions.reserve(results.size());  // Pre-allocate for efficiency
        
        for (const auto& row : results) {
            std::string name = row.at("name").convert<std::string>();
            std::string description = row.at("description").isEmpty() ? 
                "" : row.at("description").convert<std::string>();
            permissions.push_back(Permission(name, description));
        }
        
        return permissions;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get all user permissions: " + std::string(e.what()));
    }
}

std::map<int, std::vector<Permission>> PermissionRepository::batchGetUserPermissions(
    const std::vector<int>& userIds) {
    
    std::map<int, std::vector<Permission>> result;
    
    if (userIds.empty()) {
        return result;
    }
    
    try {
        // Build IN clause for user IDs
        std::string userIdList;
        for (size_t i = 0; i < userIds.size(); i++) {
            if (i > 0) userIdList += ",";
            userIdList += std::to_string(userIds[i]);
        }
        
        // Batch query to get all permissions for all users at once
        std::string sql = 
            "SELECT ur.user_id, p.name, p.description "
            "FROM permissions p "
            "INNER JOIN role_permissions rp ON p.id = rp.permission_id "
            "INNER JOIN user_roles ur ON rp.role_id = ur.role_id "
            "WHERE ur.user_id IN (" + userIdList + ") "
            "UNION "
            "SELECT up.user_id, p.name, p.description "
            "FROM permissions p "
            "INNER JOIN user_permissions up ON p.id = up.permission_id "
            "WHERE up.user_id IN (" + userIdList + ") "
            "ORDER BY user_id, name";
        
        auto results = _db->query(sql);
        
        // Group permissions by user ID
        for (const auto& row : results) {
            int userId = row.at("user_id").convert<int>();
            std::string name = row.at("name").convert<std::string>();
            std::string description = row.at("description").isEmpty() ? 
                "" : row.at("description").convert<std::string>();
            
            result[userId].push_back(Permission(name, description));
        }
        
        // Ensure all requested users have an entry (even if empty)
        for (int userId : userIds) {
            if (result.find(userId) == result.end()) {
                result[userId] = std::vector<Permission>();
            }
        }
        
        return result;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to batch get user permissions: " + std::string(e.what()));
    }
}

// ========== Resource Ownership ==========

bool PermissionRepository::setResourceOwner(const std::string& resourceType, 
                                           int resourceId, 
                                           int userId) {
    try {
        // Use INSERT OR REPLACE to handle both insert and update
        std::string sql = 
            "INSERT OR REPLACE INTO resource_ownership (resource_type, resource_id, owner_id) "
            "VALUES (?, ?, ?)";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(resourceType);
        params.push_back(resourceId);
        params.push_back(userId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to set resource owner: " + std::string(e.what()));
    }
}

std::optional<int> PermissionRepository::getResourceOwner(const std::string& resourceType, 
                                                         int resourceId) {
    try {
        std::string sql = 
            "SELECT owner_id FROM resource_ownership "
            "WHERE resource_type = ? AND resource_id = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(resourceType);
        params.push_back(resourceId);
        
        auto results = _db->query(sql, params);
        
        if (results.empty()) {
            return std::nullopt;
        }
        
        return results[0]["owner_id"].convert<int>();
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get resource owner: " + std::string(e.what()));
    }
}

// ========== Private Helper Methods ==========

int PermissionRepository::getOrCreatePermissionId(const Permission& permission) {
    try {
        // Try to find existing permission
        std::string findSql = "SELECT id FROM permissions WHERE name = ?";
        std::vector<Poco::Dynamic::Var> findParams;
        findParams.push_back(permission.getName());
        
        auto results = _db->query(findSql, findParams);
        
        if (!results.empty()) {
            return results[0]["id"].convert<int>();
        }
        
        // Permission doesn't exist, create it
        std::string insertSql = "INSERT INTO permissions (name, description) VALUES (?, ?)";
        std::vector<Poco::Dynamic::Var> insertParams;
        insertParams.push_back(permission.getName());
        insertParams.push_back(permission.getDescription());
        
        _db->execute(insertSql, insertParams);
        
        // Retrieve the created permission ID
        results = _db->query(findSql, findParams);
        if (results.empty()) {
            throw std::runtime_error("Failed to retrieve created permission ID");
        }
        
        return results[0]["id"].convert<int>();
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get or create permission ID: " + std::string(e.what()));
    }
}

std::shared_ptr<Role> PermissionRepository::constructRoleFromRow(
    const std::map<std::string, Poco::Dynamic::Var>& row) {
    
    int id = row.at("id").convert<int>();
    std::string name = row.at("name").convert<std::string>();
    std::string description = row.at("description").isEmpty() ? 
        "" : row.at("description").convert<std::string>();
    
    return std::make_shared<Role>(id, name, description);
}
