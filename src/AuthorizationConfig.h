#ifndef AUTHORIZATIONCONFIG_H
#define AUTHORIZATIONCONFIG_H

#include <string>
#include <vector>
#include <memory>
#include "ConfigLoader.h"

namespace PocoWebFramework {

/**
 * AuthorizationConfig - Configuration structure for the authorization system
 * 
 * Loads authorization settings from ConfigLoader and provides secure defaults
 * for all configuration values. Validates configuration correctness on load.
 */
struct AuthorizationConfig {
    // Cache settings
    bool cacheEnabled = true;
    int cacheTTL = 300;  // 5 minutes in seconds
    size_t cacheMaxSize = 10000;
    
    // Audit settings
    bool auditEnabled = true;
    bool auditLogGranted = false;  // Only log denials by default
    int auditRetentionDays = 90;
    
    // Permission settings
    std::string permissionSeparator = ".";
    std::vector<std::string> defaultPermissions;  // For all authenticated users
    
    // Error message settings
    bool verboseErrors = false;  // Show detailed errors in development
    
    /**
     * Load authorization configuration from ConfigLoader
     * 
     * Reads configuration from the "authorization" section of the config file.
     * Falls back to secure defaults for any missing values.
     * 
     * @param config ConfigLoader instance containing application configuration
     * @return AuthorizationConfig structure with loaded or default values
     */
    static AuthorizationConfig load(const ConfigLoader& config);
    
    /**
     * Validate configuration correctness
     * 
     * Checks that all configuration values are within acceptable ranges
     * and that required settings are properly configured.
     * 
     * @throws std::invalid_argument if configuration is invalid
     */
    void validate() const;
};

} // namespace PocoWebFramework

#endif // AUTHORIZATIONCONFIG_H
