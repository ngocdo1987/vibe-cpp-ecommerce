#include "AuthorizationConfig.h"
#include <stdexcept>
#include <Poco/JSON/Array.h>

namespace PocoWebFramework {

AuthorizationConfig AuthorizationConfig::load(const ConfigLoader& config) {
    AuthorizationConfig authzConfig;
    
    // Load cache settings
    authzConfig.cacheEnabled = config.get<bool>(
        "authorization.cache.enabled",
        authzConfig.cacheEnabled
    );
    authzConfig.cacheTTL = config.get<int>(
        "authorization.cache.ttl",
        authzConfig.cacheTTL
    );
    authzConfig.cacheMaxSize = config.get<int>(
        "authorization.cache.max_size",
        static_cast<int>(authzConfig.cacheMaxSize)
    );
    
    // Load audit settings
    authzConfig.auditEnabled = config.get<bool>(
        "authorization.audit.enabled",
        authzConfig.auditEnabled
    );
    authzConfig.auditLogGranted = config.get<bool>(
        "authorization.audit.log_granted",
        authzConfig.auditLogGranted
    );
    authzConfig.auditRetentionDays = config.get<int>(
        "authorization.audit.retention_days",
        authzConfig.auditRetentionDays
    );
    
    // Load permission settings
    authzConfig.permissionSeparator = config.get<std::string>(
        "authorization.permissions.separator",
        authzConfig.permissionSeparator
    );
    
    // Load default permissions (array of strings)
    // Note: ConfigLoader returns arrays as strings, so we need to handle this carefully
    // For now, we'll try to get it as a string and parse, or leave empty
    try {
        // Attempt to get as string first (comma-separated)
        std::string defaultPermsStr = config.get<std::string>(
            "authorization.permissions.default_permissions",
            ""
        );
        
        if (!defaultPermsStr.empty()) {
            // Parse comma-separated permissions
            size_t start = 0;
            size_t end = defaultPermsStr.find(',');
            
            while (end != std::string::npos) {
                std::string perm = defaultPermsStr.substr(start, end - start);
                // Trim whitespace
                perm.erase(0, perm.find_first_not_of(" \t\n\r"));
                perm.erase(perm.find_last_not_of(" \t\n\r") + 1);
                if (!perm.empty()) {
                    authzConfig.defaultPermissions.push_back(perm);
                }
                start = end + 1;
                end = defaultPermsStr.find(',', start);
            }
            
            // Add last permission
            std::string perm = defaultPermsStr.substr(start);
            perm.erase(0, perm.find_first_not_of(" \t\n\r"));
            perm.erase(perm.find_last_not_of(" \t\n\r") + 1);
            if (!perm.empty()) {
                authzConfig.defaultPermissions.push_back(perm);
            }
        }
    } catch (...) {
        // If parsing fails, leave defaultPermissions empty
    }
    
    // Load error settings
    authzConfig.verboseErrors = config.get<bool>(
        "authorization.errors.verbose",
        authzConfig.verboseErrors
    );
    
    // Validate the loaded configuration
    authzConfig.validate();
    
    return authzConfig;
}

void AuthorizationConfig::validate() const {
    // Validate cache settings
    if (cacheTTL < 0) {
        throw std::invalid_argument("Cache TTL cannot be negative");
    }
    if (cacheTTL > 86400) { // 24 hours
        throw std::invalid_argument("Cache TTL cannot exceed 24 hours (86400 seconds)");
    }
    if (cacheMaxSize == 0) {
        throw std::invalid_argument("Cache max size must be greater than 0");
    }
    if (cacheMaxSize > 1000000) { // 1 million entries
        throw std::invalid_argument("Cache max size cannot exceed 1,000,000 entries");
    }
    
    // Validate audit settings
    if (auditRetentionDays < 0) {
        throw std::invalid_argument("Audit retention days cannot be negative");
    }
    if (auditRetentionDays > 3650) { // 10 years
        throw std::invalid_argument("Audit retention days cannot exceed 10 years (3650 days)");
    }
    
    // Validate permission settings
    if (permissionSeparator.empty()) {
        throw std::invalid_argument("Permission separator cannot be empty");
    }
    if (permissionSeparator.length() > 1) {
        throw std::invalid_argument("Permission separator must be a single character");
    }
    
    // Validate default permissions format
    for (const auto& perm : defaultPermissions) {
        if (perm.empty()) {
            throw std::invalid_argument("Default permissions cannot contain empty strings");
        }
        if (perm.find(permissionSeparator) == std::string::npos) {
            throw std::invalid_argument(
                "Default permission '" + perm + "' must contain separator '" + 
                permissionSeparator + "' (format: resource" + permissionSeparator + "action)"
            );
        }
    }
}

} // namespace PocoWebFramework
