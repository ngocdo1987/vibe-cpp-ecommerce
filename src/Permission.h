#ifndef PERMISSION_H
#define PERMISSION_H

#include <string>
#include <utility>

/**
 * Represents a specific permission in the authorization system.
 * 
 * Permissions follow a resource.action naming convention (e.g., "posts.create").
 * Supports wildcard permissions (e.g., "posts.*" matches "posts.create", "posts.update").
 */
class Permission {
public:
    /**
     * Construct a permission with a name and optional description.
     * 
     * @param name The permission name (e.g., "posts.create")
     * @param description Optional description of what this permission allows
     */
    Permission(const std::string& name, const std::string& description = "");
    
    /**
     * Get the permission name.
     * 
     * @return The permission name
     */
    std::string getName() const;
    
    /**
     * Get the permission description.
     * 
     * @return The permission description
     */
    std::string getDescription() const;
    
    /**
     * Check if this permission matches another permission.
     * Supports wildcard matching where "posts.*" matches "posts.create".
     * 
     * @param other The permission to match against
     * @return true if this permission matches the other
     */
    bool matches(const Permission& other) const;
    
    /**
     * Parse the permission string into resource and action components.
     * For "posts.create", returns {"posts", "create"}.
     * 
     * @return A pair of (resource, action)
     */
    std::pair<std::string, std::string> parse() const;
    
    /**
     * Check if this permission is a wildcard permission.
     * A wildcard permission ends with ".*" (e.g., "posts.*").
     * 
     * @return true if this is a wildcard permission
     */
    bool isWildcard() const;
    
    /**
     * Equality operator for comparing permissions.
     * 
     * @param other The permission to compare with
     * @return true if permissions have the same name
     */
    bool operator==(const Permission& other) const;
    
private:
    std::string _name;
    std::string _description;
};

#endif // PERMISSION_H
