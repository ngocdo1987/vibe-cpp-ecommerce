#include "Permission.h"
#include <algorithm>

Permission::Permission(const std::string& name, const std::string& description)
    : _name(name), _description(description) {
}

std::string Permission::getName() const {
    return _name;
}

std::string Permission::getDescription() const {
    return _description;
}

bool Permission::matches(const Permission& other) const {
    // If this permission is a wildcard, check if it matches the other
    if (isWildcard()) {
        // Extract the resource part (everything before ".*")
        auto parsed = parse();
        auto otherParsed = other.parse();
        
        // Wildcard matches if the resource parts are the same
        return parsed.first == otherParsed.first;
    }
    
    // If the other permission is a wildcard, check if it matches this
    if (other.isWildcard()) {
        auto parsed = parse();
        auto otherParsed = other.parse();
        
        // Wildcard matches if the resource parts are the same
        return parsed.first == otherParsed.first;
    }
    
    // Otherwise, exact match required
    return _name == other._name;
}

std::pair<std::string, std::string> Permission::parse() const {
    // Find the last dot separator
    size_t dotPos = _name.find_last_of('.');
    
    if (dotPos == std::string::npos) {
        // No dot found, treat entire string as resource with empty action
        return {_name, ""};
    }
    
    // Split into resource and action
    std::string resource = _name.substr(0, dotPos);
    std::string action = _name.substr(dotPos + 1);
    
    return {resource, action};
}

bool Permission::isWildcard() const {
    // A wildcard permission ends with ".*"
    return _name.length() >= 2 && 
           _name.substr(_name.length() - 2) == ".*";
}

bool Permission::operator==(const Permission& other) const {
    return _name == other._name;
}
