#include "Role.h"
#include <algorithm>

Role::Role(int id, const std::string& name, const std::string& description)
    : _id(id), _name(name), _description(description) {
}

int Role::getId() const {
    return _id;
}

std::string Role::getName() const {
    return _name;
}

std::string Role::getDescription() const {
    return _description;
}

void Role::addPermission(const Permission& permission) {
    // Check if permission already exists to avoid duplicates
    if (!hasPermission(permission)) {
        _permissions.push_back(permission);
    }
}

void Role::removePermission(const Permission& permission) {
    // Remove the permission if it exists
    _permissions.erase(
        std::remove_if(_permissions.begin(), _permissions.end(),
            [&permission](const Permission& p) {
                return p == permission;
            }),
        _permissions.end()
    );
}

bool Role::hasPermission(const Permission& permission) const {
    // Check if any permission in the role matches the given permission
    // This supports wildcard matching through Permission::matches()
    return std::any_of(_permissions.begin(), _permissions.end(),
        [&permission](const Permission& p) {
            return p.matches(permission);
        });
}

std::vector<Permission> Role::getPermissions() const {
    return _permissions;
}
