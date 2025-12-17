#ifndef AUTHCONFIG_H
#define AUTHCONFIG_H

#include <string>
#include <memory>
#include "ConfigLoader.h"

namespace PocoWebFramework {

/**
 * AuthConfig - Configuration structure for the authentication system
 * 
 * Loads authentication settings from ConfigLoader and provides secure defaults
 * for all configuration values. Validates configuration correctness on load.
 */
struct AuthConfig {
    // Session settings
    std::string sessionKeyName = "user_id";
    
    // Cookie settings
    std::string rememberMeCookieName = "remember_me";
    int rememberMeLifetime = 2592000; // 30 days in seconds
    bool rememberMeSecure = true;
    bool rememberMeHttpOnly = true;
    
    // Password settings
    std::string passwordAlgorithm = "bcrypt";
    int passwordCost = 12;
    
    // Route settings
    std::string loginRoute = "/login";
    std::string logoutRoute = "/logout";
    std::string postLoginRedirect = "/dashboard";
    std::string postLogoutRedirect = "/";
    
    // Rate limiting
    int maxLoginAttempts = 5;
    std::string backoffStrategy = "exponential";
    int rateLimitResetTimeout = 900; // 15 minutes in seconds
    
    // Account locking
    int softLockDuration = 1800; // 30 minutes in seconds
    
    /**
     * Load authentication configuration from ConfigLoader
     * 
     * Reads configuration from the "authentication" section of the config file.
     * Falls back to secure defaults for any missing values.
     * 
     * @param config ConfigLoader instance containing application configuration
     * @return AuthConfig structure with loaded or default values
     */
    static AuthConfig load(const ConfigLoader& config);
    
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

#endif // AUTHCONFIG_H
