#ifndef PERMISSIONREPOSITORY_H
#define PERMISSIONREPOSITORY_H

#include "DatabaseConnection.h"
#include "Role.h"
#include "Permission.h"
#include <memory>
#include <string>
#include <vector>
#include <optional>

/**
 * PermissionRepository class
 * 
 * Manages persistence and retrieval of permissions, roles, and their associations.
 * Provides methods for:
 * - Role management (create, find, delete)
 * - Permission-role associations
 * - User-role assignments
 * - Direct user permissions
 * - Resource ownership tracking
 * 
 * This repository is the central data access layer for the authorization system.
 */
class PermissionRepository {
public:
    /**
     * Constructor
     * 
     * @param db Shared pointer to DatabaseConnection for database operations
     */
    explicit PermissionRepository(std::shared_ptr<DatabaseConnection> db);
    
    // ========== Role Management ==========
    
    /**
     * Create a new role with the given name and description
     * 
     * @param name Unique role name (e.g., "admin", "editor")
     * @param description Optional description of the role
     * @return Shared pointer to the created Role, or nullptr if creation failed
     * @throws std::runtime_error if role name already exists
     */
    std::shared_ptr<Role> createRole(const std::string& name, const std::string& description = "");
    
    /**
     * Find a role by its unique ID
     * 
     * @param id Role's unique identifier
     * @return Shared pointer to Role if found, nullptr otherwise
     */
    std::shared_ptr<Role> findRoleById(int id);
    
    /**
     * Find a role by its unique name
     * 
     * @param name Role name
     * @return Shared pointer to Role if found, nullptr otherwise
     */
    std::shared_ptr<Role> findRoleByName(const std::string& name);
    
    /**
     * Get all roles in the system
     * 
     * @return Vector of all roles
     */
    std::vector<std::shared_ptr<Role>> getAllRoles();
    
    /**
     * Delete a role by its ID
     * 
     * This removes the role and all its associations (role-permissions, user-roles)
     * but preserves the users themselves.
     * 
     * @param roleId Role's unique identifier
     * @return true if role was deleted successfully, false if role not found
     */
    bool deleteRole(int roleId);
    
    // ========== Permission Management ==========
    
    /**
     * Add a permission to a role
     * 
     * @param roleId Role's unique identifier
     * @param permission Permission to add
     * @return true if permission was added successfully, false otherwise
     */
    bool addPermissionToRole(int roleId, const Permission& permission);
    
    /**
     * Remove a permission from a role
     * 
     * @param roleId Role's unique identifier
     * @param permission Permission to remove
     * @return true if permission was removed successfully, false otherwise
     */
    bool removePermissionFromRole(int roleId, const Permission& permission);
    
    /**
     * Get all permissions associated with a role
     * 
     * @param roleId Role's unique identifier
     * @return Vector of permissions for the role
     */
    std::vector<Permission> getRolePermissions(int roleId);
    
    // ========== User-Role Assignments ==========
    
    /**
     * Assign a role to a user
     * 
     * @param userId User's unique identifier
     * @param roleId Role's unique identifier
     * @return true if role was assigned successfully, false otherwise
     */
    bool assignRoleToUser(int userId, int roleId);
    
    /**
     * Remove a role from a user
     * 
     * @param userId User's unique identifier
     * @param roleId Role's unique identifier
     * @return true if role was removed successfully, false otherwise
     */
    bool removeRoleFromUser(int userId, int roleId);
    
    /**
     * Get all roles assigned to a user
     * 
     * @param userId User's unique identifier
     * @return Vector of roles assigned to the user
     */
    std::vector<std::shared_ptr<Role>> getUserRoles(int userId);
    
    // ========== Direct User Permissions ==========
    
    /**
     * Grant a permission directly to a user (bypassing roles)
     * 
     * @param userId User's unique identifier
     * @param permission Permission to grant
     * @return true if permission was granted successfully, false otherwise
     */
    bool grantPermissionToUser(int userId, const Permission& permission);
    
    /**
     * Revoke a direct permission from a user
     * 
     * @param userId User's unique identifier
     * @param permission Permission to revoke
     * @return true if permission was revoked successfully, false otherwise
     */
    bool revokePermissionFromUser(int userId, const Permission& permission);
    
    /**
     * Get all direct permissions assigned to a user
     * 
     * @param userId User's unique identifier
     * @return Vector of direct permissions
     */
    std::vector<Permission> getUserDirectPermissions(int userId);
    
    // ========== Combined Permissions ==========
    
    /**
     * Get all permissions for a user (both role-based and direct)
     * 
     * This combines permissions from all assigned roles and direct permissions.
     * Duplicates are removed.
     * 
     * @param userId User's unique identifier
     * @return Vector of all user permissions
     */
    std::vector<Permission> getAllUserPermissions(int userId);
    
    /**
     * Batch load permissions for multiple users
     * 
     * This is optimized for loading permissions for multiple users at once,
     * reducing the number of database queries.
     * 
     * @param userIds Vector of user IDs to load permissions for
     * @return Map of user ID to their permissions
     */
    std::map<int, std::vector<Permission>> batchGetUserPermissions(const std::vector<int>& userIds);
    
    // ========== Resource Ownership ==========
    
    /**
     * Set the owner of a resource
     * 
     * @param resourceType Type of resource (e.g., "posts", "documents")
     * @param resourceId Resource's unique identifier
     * @param userId Owner's user ID
     * @return true if ownership was set successfully, false otherwise
     */
    bool setResourceOwner(const std::string& resourceType, int resourceId, int userId);
    
    /**
     * Get the owner of a resource
     * 
     * @param resourceType Type of resource
     * @param resourceId Resource's unique identifier
     * @return Optional containing owner's user ID if found, empty optional otherwise
     */
    std::optional<int> getResourceOwner(const std::string& resourceType, int resourceId);
    
private:
    /**
     * Helper method to get or create a permission ID by name
     * 
     * @param permission Permission object
     * @return Permission ID
     */
    int getOrCreatePermissionId(const Permission& permission);
    
    /**
     * Helper method to construct a Role from a database row
     * 
     * @param row Database row as a map of column names to values
     * @return Shared pointer to Role
     */
    std::shared_ptr<Role> constructRoleFromRow(
        const std::map<std::string, Poco::Dynamic::Var>& row);
    
    std::shared_ptr<DatabaseConnection> _db;
};

#endif // PERMISSIONREPOSITORY_H
