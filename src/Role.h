#ifndef ROLE_H
#define ROLE_H

#include "Permission.h"
#include <string>
#include <vector>
#include <memory>

/**
 * Represents a role in the authorization system.
 * 
 * A role is a named collection of permissions that can be assigned to users.
 * Roles enable efficient permission management through Role-Based Access Control (RBAC).
 */
class Role {
public:
    /**
     * Construct a role with an ID, name, and optional description.
     * 
     * @param id The unique identifier for this role
     * @param name The role name (e.g., "admin", "editor", "viewer")
     * @param description Optional description of what this role represents
     */
    Role(int id, const std::string& name, const std::string& description = "");
    
    /**
     * Get the role ID.
     * 
     * @return The role ID
     */
    int getId() const;
    
    /**
     * Get the role name.
     * 
     * @return The role name
     */
    std::string getName() const;
    
    /**
     * Get the role description.
     * 
     * @return The role description
     */
    std::string getDescription() const;
    
    /**
     * Add a permission to this role.
     * 
     * @param permission The permission to add
     */
    void addPermission(const Permission& permission);
    
    /**
     * Remove a permission from this role.
     * 
     * @param permission The permission to remove
     */
    void removePermission(const Permission& permission);
    
    /**
     * Check if this role has a specific permission.
     * Supports wildcard matching.
     * 
     * @param permission The permission to check
     * @return true if the role has the permission
     */
    bool hasPermission(const Permission& permission) const;
    
    /**
     * Get all permissions associated with this role.
     * 
     * @return A vector of all permissions
     */
    std::vector<Permission> getPermissions() const;
    
private:
    int _id;
    std::string _name;
    std::string _description;
    std::vector<Permission> _permissions;
};

#endif // ROLE_H
