# AuthorizationConfig Usage Guide

## Overview

`AuthorizationConfig` is a configuration structure that manages all settings for the authorization system in the Poco Web Framework. It provides secure defaults and validates all configuration values to ensure system security and stability.

## Configuration Structure

The authorization configuration is organized into four main sections:

### 1. Cache Settings

Controls the authorization decision cache for improved performance:

```yaml
authorization:
  cache:
    enabled: true      # Enable/disable caching
    ttl: 300          # Cache time-to-live in seconds (default: 5 minutes)
    max_size: 10000   # Maximum number of cached decisions (default: 10,000)
```

**Validation Rules:**
- `ttl`: Must be between 0 and 86400 seconds (24 hours)
- `max_size`: Must be between 1 and 1,000,000 entries

### 2. Audit Settings

Controls authorization audit logging for security monitoring and compliance:

```yaml
authorization:
  audit:
    enabled: true          # Enable/disable audit logging
    log_granted: false     # Log successful authorizations (default: false, only denials)
    retention_days: 90     # Audit log retention period in days
```

**Validation Rules:**
- `retention_days`: Must be between 0 and 3650 days (10 years)

### 3. Permission Settings

Controls permission format and default permissions:

```yaml
authorization:
  permissions:
    separator: "."                                    # Permission separator character
    default_permissions: "profile.read, profile.update"  # Comma-separated list
```

**Validation Rules:**
- `separator`: Must be a single character
- `default_permissions`: Each permission must contain the separator (format: `resource.action`)

### 4. Error Settings

Controls error message verbosity:

```yaml
authorization:
  errors:
    verbose: false     # Show detailed errors (set to true in development)
```

## Loading Configuration

### Basic Usage

```cpp
#include "AuthorizationConfig.h"
#include "ConfigLoader.h"

// Load application configuration
ConfigLoader::instance().load("config/app.yaml");

// Load authorization configuration
auto authzConfig = AuthorizationConfig::load(ConfigLoader::instance());

// Use configuration values
if (authzConfig.cacheEnabled) {
    std::cout << "Cache enabled with TTL: " << authzConfig.cacheTTL << "s\n";
}
```

### With Service Container

```cpp
void Application::bootstrap() {
    auto& container = getServiceContainer();
    
    // Load configuration
    ConfigLoader::instance().load("config/app.yaml");
    auto authzConfig = AuthorizationConfig::load(ConfigLoader::instance());
    
    // Register authorization cache with config values
    container.registerService<AuthorizationCache>("authorizationCache", [authzConfig]() {
        return std::make_shared<AuthorizationCache>(
            authzConfig.cacheTTL,
            authzConfig.cacheMaxSize
        );
    });
    
    // Register authorization auditor with config values
    container.registerService<AuthorizationAuditor>("authorizationAuditor", 
        [&, authzConfig]() {
        return std::make_shared<AuthorizationAuditor>(
            container.resolve<DatabaseConnection>("database"),
            authzConfig.auditEnabled,
            authzConfig.auditLogGranted
        );
    });
}
```

## Configuration Examples

### Development Configuration

```yaml
authorization:
  cache:
    enabled: true
    ttl: 60           # Shorter TTL for development
    max_size: 1000
  audit:
    enabled: true
    log_granted: true  # Log everything in development
    retention_days: 30
  permissions:
    separator: "."
    default_permissions: "profile.read, profile.update, debug.access"
  errors:
    verbose: true      # Detailed errors for debugging
```

### Production Configuration

```yaml
authorization:
  cache:
    enabled: true
    ttl: 300          # 5 minutes
    max_size: 50000   # Larger cache for production
  audit:
    enabled: true
    log_granted: false  # Only log denials for security
    retention_days: 365 # 1 year retention for compliance
  permissions:
    separator: "."
    default_permissions: "profile.read, profile.update"
  errors:
    verbose: false     # Hide details in production
```

### High-Security Configuration

```yaml
authorization:
  cache:
    enabled: false     # Disable caching for maximum security
    ttl: 0
    max_size: 1
  audit:
    enabled: true
    log_granted: true  # Log all authorization decisions
    retention_days: 2555  # 7 years for compliance
  permissions:
    separator: "."
    default_permissions: ""  # No default permissions
  errors:
    verbose: false
```

## Validation

The configuration is automatically validated when loaded. Invalid configurations will throw `std::invalid_argument` with a descriptive error message:

```cpp
try {
    auto config = AuthorizationConfig::load(ConfigLoader::instance());
} catch (const std::invalid_argument& e) {
    std::cerr << "Invalid authorization configuration: " << e.what() << "\n";
    // Handle error (use defaults, exit, etc.)
}
```

### Common Validation Errors

1. **Negative cache TTL**: `"Cache TTL cannot be negative"`
2. **Excessive cache TTL**: `"Cache TTL cannot exceed 24 hours (86400 seconds)"`
3. **Zero cache size**: `"Cache max size must be greater than 0"`
4. **Empty separator**: `"Permission separator cannot be empty"`
5. **Multi-character separator**: `"Permission separator must be a single character"`
6. **Invalid permission format**: `"Default permission 'X' must contain separator '.' (format: resource.action)"`

## Default Values

If configuration values are not provided, the following secure defaults are used:

```cpp
cacheEnabled = true
cacheTTL = 300                    // 5 minutes
cacheMaxSize = 10000
auditEnabled = true
auditLogGranted = false           // Only log denials
auditRetentionDays = 90
permissionSeparator = "."
defaultPermissions = []           // Empty
verboseErrors = false
```

## Best Practices

### 1. Environment-Specific Configuration

Use different configurations for different environments:

```cpp
std::string env = std::getenv("APP_ENV") ?: "production";
ConfigLoader::instance().load("config/app.yaml", env);
```

### 2. Cache Configuration

- **Development**: Short TTL (60s), small cache (1000)
- **Production**: Longer TTL (300s), larger cache (10000+)
- **High-security**: Disable caching entirely

### 3. Audit Configuration

- **Development**: Log everything (`log_granted: true`)
- **Production**: Log denials only (`log_granted: false`)
- **Compliance**: Long retention (365+ days)

### 4. Error Configuration

- **Development**: Verbose errors (`verbose: true`)
- **Production**: Hide details (`verbose: false`)

### 5. Default Permissions

Only grant default permissions that are truly universal:

```yaml
# Good: Universal read-only permissions
default_permissions: "profile.read, dashboard.view"

# Bad: Granting write permissions by default
default_permissions: "posts.create, users.delete"  # Too permissive!
```

## Integration with Authorization System

The configuration is used throughout the authorization system:

```cpp
// In AuthorizationEngine
if (config.cacheEnabled) {
    // Check cache first
    auto cached = cache->get(cacheKey);
    if (cached) return *cached;
}

// In AuthorizationAuditor
if (config.auditEnabled) {
    if (config.auditLogGranted || !decision.granted) {
        auditor->log(context, decision);
    }
}

// In error responses
if (config.verboseErrors) {
    // Include detailed permission information
    response["details"] = {
        {"required_permission", permission},
        {"user_permissions", userPermissions}
    };
}
```

## Testing Configuration

For unit tests, create temporary configuration files:

```cpp
TEST(AuthorizationConfigTest, CustomSettings) {
    // Create test config
    std::ofstream file("test_config.yaml");
    file << "authorization:\n"
         << "  cache:\n"
         << "    enabled: false\n";
    file.close();
    
    // Load and test
    ConfigLoader::instance().load("test_config.yaml");
    auto config = AuthorizationConfig::load(ConfigLoader::instance());
    
    EXPECT_FALSE(config.cacheEnabled);
    
    // Cleanup
    std::filesystem::remove("test_config.yaml");
    ConfigLoader::instance().clear();
}
```

## See Also

- `AuthConfig` - Authentication system configuration
- `ConfigLoader` - Configuration file loader
- `AuthorizationCache` - Authorization decision cache
- `AuthorizationAuditor` - Authorization audit logger
