# AuthorizationConfig Quick Reference

## Loading Configuration

```cpp
#include "AuthorizationConfig.h"
#include "ConfigLoader.h"

ConfigLoader::instance().load("config/app.yaml");
auto config = AuthorizationConfig::load(ConfigLoader::instance());
```

## Configuration Structure

```yaml
authorization:
  cache:
    enabled: true          # bool
    ttl: 300              # int (seconds, 0-86400)
    max_size: 10000       # size_t (1-1000000)
  audit:
    enabled: true         # bool
    log_granted: false    # bool
    retention_days: 90    # int (0-3650)
  permissions:
    separator: "."        # string (single char)
    default_permissions: "profile.read, profile.update"  # comma-separated
  errors:
    verbose: false        # bool
```

## Default Values

| Setting | Default | Range/Options |
|---------|---------|---------------|
| `cacheEnabled` | `true` | `true`/`false` |
| `cacheTTL` | `300` | 0-86400 seconds |
| `cacheMaxSize` | `10000` | 1-1000000 entries |
| `auditEnabled` | `true` | `true`/`false` |
| `auditLogGranted` | `false` | `true`/`false` |
| `auditRetentionDays` | `90` | 0-3650 days |
| `permissionSeparator` | `"."` | Single character |
| `defaultPermissions` | `[]` | Array of strings |
| `verboseErrors` | `false` | `true`/`false` |

## Common Configurations

### Development
```yaml
authorization:
  cache:
    ttl: 60
  audit:
    log_granted: true
  errors:
    verbose: true
```

### Production
```yaml
authorization:
  cache:
    ttl: 300
    max_size: 50000
  audit:
    log_granted: false
    retention_days: 365
  errors:
    verbose: false
```

### High Security
```yaml
authorization:
  cache:
    enabled: false
  audit:
    log_granted: true
    retention_days: 2555
```

## Validation Errors

| Error | Cause |
|-------|-------|
| `"Cache TTL cannot be negative"` | `ttl < 0` |
| `"Cache TTL cannot exceed 24 hours"` | `ttl > 86400` |
| `"Cache max size must be greater than 0"` | `max_size == 0` |
| `"Cache max size cannot exceed 1,000,000"` | `max_size > 1000000` |
| `"Audit retention days cannot be negative"` | `retention_days < 0` |
| `"Audit retention days cannot exceed 10 years"` | `retention_days > 3650` |
| `"Permission separator cannot be empty"` | `separator == ""` |
| `"Permission separator must be a single character"` | `separator.length() > 1` |
| `"Default permission 'X' must contain separator"` | Invalid format |

## Usage with Services

```cpp
// Register cache with config
container.registerService<AuthorizationCache>("cache", [config]() {
    return std::make_shared<AuthorizationCache>(
        config.cacheTTL,
        config.cacheMaxSize
    );
});

// Register auditor with config
container.registerService<AuthorizationAuditor>("auditor", [&, config]() {
    return std::make_shared<AuthorizationAuditor>(
        container.resolve<DatabaseConnection>("db"),
        config.auditEnabled,
        config.auditLogGranted
    );
});
```

## Accessing Configuration Values

```cpp
// Cache settings
if (config.cacheEnabled) {
    cache->put(key, decision, config.cacheTTL);
}

// Audit settings
if (config.auditEnabled && (config.auditLogGranted || !decision.granted)) {
    auditor->log(context, decision);
}

// Permission settings
std::string perm = "posts" + config.permissionSeparator + "create";

// Error settings
if (config.verboseErrors) {
    response["details"] = getDetailedError();
}
```
