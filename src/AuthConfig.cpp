#include "AuthConfig.h"
#include <stdexcept>

namespace PocoWebFramework {

AuthConfig AuthConfig::load(const ConfigLoader& config) {
    AuthConfig authConfig;
    
    // Load session settings
    authConfig.sessionKeyName = config.get<std::string>(
        "authentication.session.key_name", 
        authConfig.sessionKeyName
    );
    
    // Load cookie settings
    authConfig.rememberMeCookieName = config.get<std::string>(
        "authentication.cookie.remember_me_name",
        authConfig.rememberMeCookieName
    );
    authConfig.rememberMeLifetime = config.get<int>(
        "authentication.cookie.remember_me_lifetime",
        authConfig.rememberMeLifetime
    );
    authConfig.rememberMeSecure = config.get<bool>(
        "authentication.cookie.secure",
        authConfig.rememberMeSecure
    );
    authConfig.rememberMeHttpOnly = config.get<bool>(
        "authentication.cookie.http_only",
        authConfig.rememberMeHttpOnly
    );
    
    // Load password settings
    authConfig.passwordAlgorithm = config.get<std::string>(
        "authentication.password.algorithm",
        authConfig.passwordAlgorithm
    );
    authConfig.passwordCost = config.get<int>(
        "authentication.password.cost",
        authConfig.passwordCost
    );
    
    // Load route settings
    authConfig.loginRoute = config.get<std::string>(
        "authentication.routes.login",
        authConfig.loginRoute
    );
    authConfig.logoutRoute = config.get<std::string>(
        "authentication.routes.logout",
        authConfig.logoutRoute
    );
    authConfig.postLoginRedirect = config.get<std::string>(
        "authentication.routes.post_login_redirect",
        authConfig.postLoginRedirect
    );
    authConfig.postLogoutRedirect = config.get<std::string>(
        "authentication.routes.post_logout_redirect",
        authConfig.postLogoutRedirect
    );
    
    // Load rate limiting settings
    authConfig.maxLoginAttempts = config.get<int>(
        "authentication.rate_limiting.max_attempts",
        authConfig.maxLoginAttempts
    );
    authConfig.backoffStrategy = config.get<std::string>(
        "authentication.rate_limiting.backoff_strategy",
        authConfig.backoffStrategy
    );
    authConfig.rateLimitResetTimeout = config.get<int>(
        "authentication.rate_limiting.reset_timeout",
        authConfig.rateLimitResetTimeout
    );
    
    // Load account settings
    authConfig.softLockDuration = config.get<int>(
        "authentication.account.soft_lock_duration",
        authConfig.softLockDuration
    );
    
    // Validate the loaded configuration
    authConfig.validate();
    
    return authConfig;
}

void AuthConfig::validate() const {
    // Validate session settings
    if (sessionKeyName.empty()) {
        throw std::invalid_argument("Session key name cannot be empty");
    }
    
    // Validate cookie settings
    if (rememberMeCookieName.empty()) {
        throw std::invalid_argument("Remember-me cookie name cannot be empty");
    }
    if (rememberMeLifetime <= 0) {
        throw std::invalid_argument("Remember-me lifetime must be positive");
    }
    if (rememberMeLifetime > 31536000) { // 1 year
        throw std::invalid_argument("Remember-me lifetime cannot exceed 1 year (31536000 seconds)");
    }
    
    // Validate password settings
    if (passwordAlgorithm != "bcrypt" && passwordAlgorithm != "argon2") {
        throw std::invalid_argument("Password algorithm must be 'bcrypt' or 'argon2'");
    }
    if (passwordCost < 4 || passwordCost > 31) {
        throw std::invalid_argument("Password cost must be between 4 and 31");
    }
    
    // Validate route settings
    if (loginRoute.empty()) {
        throw std::invalid_argument("Login route cannot be empty");
    }
    if (logoutRoute.empty()) {
        throw std::invalid_argument("Logout route cannot be empty");
    }
    if (postLoginRedirect.empty()) {
        throw std::invalid_argument("Post-login redirect cannot be empty");
    }
    if (postLogoutRedirect.empty()) {
        throw std::invalid_argument("Post-logout redirect cannot be empty");
    }
    
    // Validate rate limiting settings
    if (maxLoginAttempts <= 0) {
        throw std::invalid_argument("Max login attempts must be positive");
    }
    if (maxLoginAttempts > 100) {
        throw std::invalid_argument("Max login attempts cannot exceed 100");
    }
    if (backoffStrategy != "linear" && backoffStrategy != "exponential") {
        throw std::invalid_argument("Backoff strategy must be 'linear' or 'exponential'");
    }
    if (rateLimitResetTimeout <= 0) {
        throw std::invalid_argument("Rate limit reset timeout must be positive");
    }
    if (rateLimitResetTimeout > 86400) { // 24 hours
        throw std::invalid_argument("Rate limit reset timeout cannot exceed 24 hours (86400 seconds)");
    }
    
    // Validate account settings
    if (softLockDuration <= 0) {
        throw std::invalid_argument("Soft lock duration must be positive");
    }
    if (softLockDuration > 86400) { // 24 hours
        throw std::invalid_argument("Soft lock duration cannot exceed 24 hours (86400 seconds)");
    }
}

} // namespace PocoWebFramework
