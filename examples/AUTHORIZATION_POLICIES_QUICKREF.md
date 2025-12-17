# Authorization Policies Quick Reference

Quick reference for creating and using custom authorization policies.

## Policy Function Signature

```cpp
bool policyFunction(const AuthorizationContext& context);
```

## Available Context Data

```cpp
struct AuthorizationContext {
    std::shared_ptr<UserIdentity> user;           // Authenticated user
    Permission permission;                         // Permission being checked
    std::optional<std::string> resourceType;      // Resource type (e.g., "posts")
    std::optional<int> resourceId;                // Resource ID
    std::map<std::string, std::string> resourceAttributes;  // Resource metadata
    std::string ipAddress;                        // Client IP
    std::string userAgent;                        // User agent string
    std::map<std::string, std::string> requestData;  // Additional request data
    Poco::DateTime timestamp;                     // Request timestamp
};
```

## Example Policies

### Business Hours (9 AM - 5 PM)
```cpp
bool businessHoursPolicy(const AuthorizationContext& ctx) {
    int hour = ctx.timestamp.hour();
    return hour >= 9 && hour < 17;
}
```

### Same Department
```cpp
bool ownDepartmentPolicy(const AuthorizationContext& ctx) {
    auto userDept = ctx.requestData.find("user_department");
    auto resourceDept = ctx.resourceAttributes.find("department");
    if (userDept == ctx.requestData.end() || resourceDept == ctx.resourceAttributes.end()) {
        return false;
    }
    return userDept->second == resourceDept->second;
}
```

### IP Whitelist
```cpp
bool ipWhitelistPolicy(const AuthorizationContext& ctx) {
    static const std::set<std::string> whitelist = {"127.0.0.1", "192.168.1.0/24"};
    return whitelist.find(ctx.ipAddress) != whitelist.end();
}
```

### Weekdays Only
```cpp
bool weekdayOnlyPolicy(const AuthorizationContext& ctx) {
    int dayOfWeek = ctx.timestamp.dayOfWeek();
    return dayOfWeek >= 1 && dayOfWeek <= 5;  // Monday-Friday
}
```

### Active User
```cpp
bool userStatusPolicy(const AuthorizationContext& ctx) {
    if (!ctx.user) return false;
    return ctx.user->isActive() && !ctx.user->isLocked() && !ctx.user->isDisabled();
}
```

### Inline Lambda
```cpp
policyEngine.registerPolicy("admin_only", [](const AuthorizationContext& ctx) {
    auto role = ctx.requestData.find("user_role");
    return role != ctx.requestData.end() && role->second == "admin";
});
```

## Registration

```cpp
PolicyEngine engine;
engine.registerPolicy("business_hours", businessHoursPolicy);
```

## Evaluation

### Single Policy
```cpp
bool allowed = engine.evaluatePolicy("business_hours", context);
```

### Multiple Policies (AND)
```cpp
std::vector<std::string> policies = {"business_hours", "own_department"};
bool allowed = engine.evaluateAll(policies, context);  // All must pass
```

### Multiple Policies (OR)
```cpp
std::vector<std::string> policies = {"admin_only", "own_department"};
bool allowed = engine.evaluateAny(policies, context);  // Any must pass
```

## Route Integration

```cpp
RoutePermissions perms;
perms.requiredPermissions = {"documents.read"};
perms.policies = {"business_hours", "own_department"};

router->addRoute("GET", "/api/documents/:id", "DocumentController", "show")
      ->setMiddleware(authzMiddleware)
      ->setPermissions(perms);
```

## Management

```cpp
// Check if policy exists
if (engine.hasPolicy("business_hours")) { /* ... */ }

// Remove policy
engine.removePolicy("business_hours");

// Replace policy (register with same name)
engine.registerPolicy("business_hours", newPolicy);
```

## Exception Handling

Policies that throw exceptions are automatically caught and denied:

```cpp
engine.registerPolicy("risky", [](const AuthorizationContext& ctx) {
    throw std::runtime_error("Error");  // Caught by engine, returns false
});
```

## Best Practices

1. **Keep policies simple** - One condition per policy
2. **Use composition** - Combine simple policies with AND/OR
3. **Handle missing data** - Check if data exists before using
4. **Use configuration** - Don't hardcode values
5. **Document behavior** - Add clear comments
6. **Test thoroughly** - Write unit tests for each policy

## Common Patterns

### Time-Based
- Business hours
- Weekdays only
- Date ranges
- Expiration dates

### Attribute-Based
- Department matching
- Role checking
- Status verification
- Category filtering

### Network-Based
- IP whitelisting
- Geographic restrictions
- Network ranges

### Business Rules
- Approval workflows
- Hierarchies
- Quotas
- Rate limits

## See Also

- [Full Guide](AUTHORIZATION_POLICIES.md)
- [Example Code](authorization_policies_example.cpp)
- [PolicyEngine API](../src/PolicyEngine.h)
