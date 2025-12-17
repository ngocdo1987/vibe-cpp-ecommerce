# Authorization Policies Guide

This guide demonstrates how to create and use custom authorization policies in the Poco Web Framework.

## Overview

Custom policies allow you to implement business-specific authorization logic beyond simple permission checking. Policies are functions that evaluate an `AuthorizationContext` and return a boolean indicating whether access should be granted.

**Requirements**: 5.1, 12.1, 12.2, 12.3

## Policy Basics

### What is a Policy?

A policy is a function with the following signature:

```cpp
bool policyFunction(const AuthorizationContext& context);
```

The policy receives complete context about the authorization request:
- **User identity**: Who is making the request
- **Permission**: What action is being requested
- **Resource information**: What resource is being accessed (optional)
- **Request context**: IP address, user agent, additional request data
- **Timestamp**: When the authorization check occurred

### Policy Evaluator Type

```cpp
using PolicyEvaluator = std::function<bool(const AuthorizationContext&)>;
```

## Example Policies

### 1. Business Hours Policy

Restricts access to business hours only (9 AM to 5 PM).

```cpp
bool businessHoursPolicy(const AuthorizationContext& ctx) {
    int hour = ctx.timestamp.hour();
    return hour >= 9 && hour < 17;
}
```

**Use Cases**:
- Restrict financial transactions to business hours
- Limit administrative operations to working hours
- Enforce maintenance windows

**Registration**:
```cpp
policyEngine.registerPolicy("business_hours", businessHoursPolicy);
```

### 2. Own Department Policy

Allows access only if the user is in the same department as the resource.

```cpp
bool ownDepartmentPolicy(const AuthorizationContext& ctx) {
    auto userDeptIt = ctx.requestData.find("user_department");
    if (userDeptIt == ctx.requestData.end()) {
        return false;
    }
    
    auto resourceDeptIt = ctx.resourceAttributes.find("department");
    if (resourceDeptIt == ctx.resourceAttributes.end()) {
        return false;
    }
    
    return userDeptIt->second == resourceDeptIt->second;
}
```

**Use Cases**:
- Department-specific document access
- Team-based resource isolation
- Organizational hierarchy enforcement

**Registration**:
```cpp
policyEngine.registerPolicy("own_department", ownDepartmentPolicy);
```

### 3. IP Whitelist Policy

Restricts access to requests from whitelisted IP addresses.

```cpp
bool ipWhitelistPolicy(const AuthorizationContext& ctx) {
    static const std::set<std::string> whitelist = {
        "127.0.0.1",
        "192.168.1.0/24",
        "10.0.0.0/8"
    };
    
    std::string clientIp = ctx.ipAddress;
    
    if (clientIp.empty()) {
        return false;
    }
    
    // Check if IP is in whitelist
    return whitelist.find(clientIp) != whitelist.end();
}
```

**Use Cases**:
- Restrict admin access to office network
- Limit API access to known partners
- Enforce geographic restrictions
- Compliance with data residency requirements

**Registration**:
```cpp
policyEngine.registerPolicy("ip_whitelist", ipWhitelistPolicy);
```

### 4. Weekday Only Policy

Restricts access to weekdays only (Monday-Friday).

```cpp
bool weekdayOnlyPolicy(const AuthorizationContext& ctx) {
    int dayOfWeek = ctx.timestamp.dayOfWeek();
    // Poco::DateTime: 0 = Sunday, 1 = Monday, ..., 6 = Saturday
    return dayOfWeek >= 1 && dayOfWeek <= 5;
}
```

**Use Cases**:
- Restrict batch operations to weekdays
- Limit certain features to business days
- Enforce weekend maintenance windows

### 5. User Status Policy

Checks if the user account is in good standing.

```cpp
bool userStatusPolicy(const AuthorizationContext& ctx) {
    if (!ctx.user) {
        return false;
    }
    
    return ctx.user->isActive() && 
           !ctx.user->isLocked() && 
           !ctx.user->isDisabled();
}
```

**Use Cases**:
- Ensure only active accounts can access sensitive operations
- Block locked or disabled accounts from certain actions
- Enforce account status requirements

### 6. Inline Lambda Policies

You can also register policies as inline lambdas:

```cpp
policyEngine.registerPolicy("admin_only", [](const AuthorizationContext& ctx) {
    auto roleIt = ctx.requestData.find("user_role");
    return roleIt != ctx.requestData.end() && roleIt->second == "admin";
});
```

## Policy Registration

### Basic Registration

```cpp
PolicyEngine policyEngine;

// Register a policy
policyEngine.registerPolicy("business_hours", businessHoursPolicy);
```

### Registration in Application Bootstrap

```cpp
void Application::bootstrap() {
    auto& container = getServiceContainer();
    
    container.registerService<PolicyEngine>("policyEngine", []() {
        auto engine = std::make_shared<PolicyEngine>();
        
        // Register all custom policies
        engine->registerPolicy("business_hours", businessHoursPolicy);
        engine->registerPolicy("own_department", ownDepartmentPolicy);
        engine->registerPolicy("ip_whitelist", ipWhitelistPolicy);
        engine->registerPolicy("weekday_only", weekdayOnlyPolicy);
        engine->registerPolicy("user_status", userStatusPolicy);
        
        return engine;
    });
}
```

## Policy Evaluation

### Evaluate Single Policy

```cpp
AuthorizationContext context;
// ... populate context ...

bool allowed = policyEngine.evaluatePolicy("business_hours", context);
```

### Policy Composition - AND Logic

All policies must pass for access to be granted:

```cpp
std::vector<std::string> policies = {
    "business_hours",
    "own_department",
    "user_status"
};

bool allowed = policyEngine.evaluateAll(policies, context);
```

### Policy Composition - OR Logic

At least one policy must pass for access to be granted:

```cpp
std::vector<std::string> policies = {
    "admin_only",
    "own_department"
};

bool allowed = policyEngine.evaluateAny(policies, context);
```

## Using Policies with Routes

### Route Configuration with Policies

```cpp
RoutePermissions perms;
perms.requiredPermissions = {"documents.read"};
perms.policies = {"business_hours", "own_department"};

router->addRoute("GET", "/api/documents/:id", "DocumentController", "show")
      ->setMiddleware(authzMiddleware)
      ->setPermissions(perms);
```

### Multiple Policies Example

```cpp
// Financial transactions: require permission + business hours + IP whitelist
RoutePermissions financialPerms;
financialPerms.requiredPermissions = {"finance.transaction"};
financialPerms.policies = {"business_hours", "ip_whitelist"};

router->addRoute("POST", "/api/transactions", "FinanceController", "create")
      ->setMiddleware(authzMiddleware)
      ->setPermissions(financialPerms);
```

## Policy Management

### Check if Policy Exists

```cpp
if (policyEngine.hasPolicy("business_hours")) {
    // Policy exists
}
```

### Remove a Policy

```cpp
policyEngine.removePolicy("business_hours");
```

### Replace a Policy

Simply register a new policy with the same name:

```cpp
// This will replace the existing "business_hours" policy
policyEngine.registerPolicy("business_hours", newBusinessHoursPolicy);
```

## Exception Handling

Policies should be defensive and handle errors gracefully. The PolicyEngine automatically catches exceptions thrown by policies:

```cpp
policyEngine.registerPolicy("risky_policy", [](const AuthorizationContext& ctx) {
    try {
        // Risky operation
        return someComplexCheck(ctx);
    } catch (const std::exception& e) {
        // Let the PolicyEngine handle it
        throw;
    }
});

// If the policy throws an exception:
// 1. The exception is caught by PolicyEngine
// 2. The error is logged
// 3. Access is denied (returns false)
bool result = policyEngine.evaluatePolicy("risky_policy", context);
// result will be false if an exception was thrown
```

## Best Practices

### 1. Keep Policies Simple

Each policy should check one specific condition:

```cpp
// Good: Single responsibility
bool businessHoursPolicy(const AuthorizationContext& ctx) {
    int hour = ctx.timestamp.hour();
    return hour >= 9 && hour < 17;
}

// Bad: Multiple responsibilities
bool complexPolicy(const AuthorizationContext& ctx) {
    // Checks time, department, IP, and user status
    // This should be split into multiple policies
}
```

### 2. Use Policy Composition

Combine simple policies using AND/OR logic:

```cpp
// Instead of one complex policy, use composition
std::vector<std::string> policies = {
    "business_hours",
    "own_department",
    "ip_whitelist"
};
bool allowed = policyEngine.evaluateAll(policies, context);
```

### 3. Handle Missing Data Gracefully

Always check if required data is available:

```cpp
bool ownDepartmentPolicy(const AuthorizationContext& ctx) {
    // Check if data exists before using it
    auto userDeptIt = ctx.requestData.find("user_department");
    if (userDeptIt == ctx.requestData.end()) {
        return false;  // Deny if data is missing
    }
    
    // ... rest of policy logic
}
```

### 4. Use Configuration for Policy Parameters

Don't hardcode values in policies:

```cpp
// Bad: Hardcoded values
bool ipWhitelistPolicy(const AuthorizationContext& ctx) {
    return ctx.ipAddress == "192.168.1.100";
}

// Good: Load from configuration
bool ipWhitelistPolicy(const AuthorizationContext& ctx) {
    static const auto whitelist = loadWhitelistFromConfig();
    return whitelist.find(ctx.ipAddress) != whitelist.end();
}
```

### 5. Document Policy Behavior

Add clear comments explaining what the policy checks:

```cpp
/**
 * Business Hours Policy
 * 
 * Restricts access to business hours (9 AM to 5 PM).
 * 
 * Returns:
 *   - true: Current time is between 9 AM and 5 PM
 *   - false: Current time is outside business hours
 * 
 * Use cases:
 *   - Financial transactions
 *   - Administrative operations
 *   - Maintenance windows
 */
bool businessHoursPolicy(const AuthorizationContext& ctx) {
    int hour = ctx.timestamp.hour();
    return hour >= 9 && hour < 17;
}
```

### 6. Test Policies Thoroughly

Write unit tests for each policy:

```cpp
TEST(PolicyTest, BusinessHoursAllowsDuringBusinessHours) {
    AuthorizationContext ctx;
    ctx.timestamp = createDateTime(2024, 1, 15, 10, 0, 0);  // 10 AM
    
    bool result = businessHoursPolicy(ctx);
    
    EXPECT_TRUE(result);
}

TEST(PolicyTest, BusinessHoursDeniesOutsideBusinessHours) {
    AuthorizationContext ctx;
    ctx.timestamp = createDateTime(2024, 1, 15, 20, 0, 0);  // 8 PM
    
    bool result = businessHoursPolicy(ctx);
    
    EXPECT_FALSE(result);
}
```

## Advanced Patterns

### Dynamic Policy Loading

Load policies from configuration or database:

```cpp
void loadPoliciesFromConfig(PolicyEngine& engine, const Config& config) {
    auto policyConfigs = config.getPolicies();
    
    for (const auto& policyConfig : policyConfigs) {
        std::string name = policyConfig.name;
        std::string type = policyConfig.type;
        
        if (type == "business_hours") {
            int startHour = policyConfig.getInt("start_hour");
            int endHour = policyConfig.getInt("end_hour");
            
            engine.registerPolicy(name, [startHour, endHour](const AuthorizationContext& ctx) {
                int hour = ctx.timestamp.hour();
                return hour >= startHour && hour < endHour;
            });
        }
        // ... other policy types
    }
}
```

### Stateful Policies

Policies can maintain state (use with caution):

```cpp
class RateLimitPolicy {
private:
    std::map<int, int> requestCounts;
    int maxRequests;
    
public:
    RateLimitPolicy(int max) : maxRequests(max) {}
    
    bool evaluate(const AuthorizationContext& ctx) {
        int userId = ctx.user->getId();
        requestCounts[userId]++;
        
        return requestCounts[userId] <= maxRequests;
    }
};

// Register stateful policy
auto rateLimitPolicy = std::make_shared<RateLimitPolicy>(100);
policyEngine.registerPolicy("rate_limit", [rateLimitPolicy](const AuthorizationContext& ctx) {
    return rateLimitPolicy->evaluate(ctx);
});
```

### Policy Chains

Create policy chains for complex workflows:

```cpp
class PolicyChain {
private:
    std::vector<PolicyEvaluator> policies;
    
public:
    void addPolicy(PolicyEvaluator policy) {
        policies.push_back(policy);
    }
    
    bool evaluate(const AuthorizationContext& ctx) {
        for (const auto& policy : policies) {
            if (!policy(ctx)) {
                return false;
            }
        }
        return true;
    }
};
```

## Running the Example

To run the authorization policies example:

```bash
# Build the example
cd build
cmake ..
make authorization_policies_example

# Run the example
./examples/authorization_policies_example
```

## See Also

- [Authorization Setup Guide](AUTHORIZATION_SETUP.md)
- [Authorization API Documentation](AUTHORIZATION_API.md)
- [Authorization Best Practices](AUTHORIZATION_BEST_PRACTICES.md)
- [PolicyEngine API Reference](../src/PolicyEngine.h)
- [AuthorizationContext Reference](../src/AuthorizationContext.h)
