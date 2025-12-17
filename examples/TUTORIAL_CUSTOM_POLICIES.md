# Tutorial: Custom Policy Development

This tutorial teaches you how to create custom authorization policies for complex business rules that go beyond simple permission checks. You'll learn to implement time-based, attribute-based, and network-based policies.

## What You'll Learn

- How to create and register custom policies
- How to access authorization context in policies
- How to combine multiple policies
- How to test policies
- Common policy patterns and best practices

## Prerequisites

- Completed the [Basic RBAC Tutorial](TUTORIAL_BASIC_RBAC.md)
- Understanding of authorization concepts
- Familiarity with C++ lambda functions

## What Are Policies?

Policies are functions that evaluate authorization context and return true (allow) or false (deny). They enable you to implement complex business rules like:

- "Only allow access during business hours"
- "Users can only access resources in their department"
- "Require VPN connection for sensitive operations"
- "Limit access based on user attributes"

## Step 1: Understanding Policy Structure

A policy is a function with this signature:

```cpp
bool policyFunction(const AuthorizationContext& context)
```

The `AuthorizationContext` contains:
- `user`: The authenticated user
- `permission`: The permission being checked
- `resourceType`: Type of resource (optional)
- `resourceId`: ID of resource (optional)
- `resourceAttributes`: Additional resource properties
- `ipAddress`: Client IP address
- `userAgent`: User agent string
- `requestData`: Additional request context
- `timestamp`: When the check occurred


## Step 2: Create Your First Policy

Let's create a simple business hours policy.

### Register a Business Hours Policy

```cpp
#include "PolicyEngine.h"
#include <Poco/DateTime.h>

void setupPolicies() {
    auto policyEngine = container.resolve<PolicyEngine>("policyEngine");
    
    // Business hours policy: Monday-Friday, 9 AM - 5 PM
    policyEngine->registerPolicy("business_hours", 
        [](const AuthorizationContext& ctx) {
            auto now = ctx.timestamp;
            int hour = now.hour();
            int dayOfWeek = now.dayOfWeek();
            
            // Monday = 1, Friday = 5
            bool isWeekday = (dayOfWeek >= 1 && dayOfWeek <= 5);
            bool isBusinessHours = (hour >= 9 && hour < 17);
            
            return isWeekday && isBusinessHours;
        }
    );
}
```

### Use the Policy in a Route

```cpp
void Application::setupRoutes() {
    // Require business hours for financial operations
    RoutePermissions financialPerms;
    financialPerms.requiredPermissions = {"finance.transaction"};
    financialPerms.policies = {"business_hours"};
    
    router.addRoute("POST", "/finance/transaction", "FinanceController", "transaction")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(financialPerms);
}
```

### Use the Policy in a Controller

```cpp
void FinanceController::transaction() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    
    // Create authorization context
    AuthorizationContext ctx;
    ctx.user = user;
    ctx.permission = Permission("finance.transaction");
    ctx.timestamp = Poco::DateTime();
    
    // Check if policy allows access
    if (!authzEngine->satisfiesPolicy("business_hours", ctx)) {
        _response->setStatus(403);
        _response->json({
            {"success", false},
            {"error", "Financial transactions are only allowed during business hours (Mon-Fri, 9 AM - 5 PM)"}
        });
        return;
    }
    
    // Process transaction...
}
```


## Step 3: Department-Based Policy

Create a policy that restricts access based on user department.

### Register Department Policy

```cpp
void setupPolicies() {
    auto policyEngine = container.resolve<PolicyEngine>("policyEngine");
    
    // Department policy: Users can only access resources in their department
    policyEngine->registerPolicy("same_department",
        [](const AuthorizationContext& ctx) {
            // Get user's department from user attributes
            auto userDept = ctx.user->getAttribute("department");
            
            // Get resource's department from resource attributes
            auto it = ctx.resourceAttributes.find("department");
            if (it == ctx.resourceAttributes.end()) {
                // No department restriction on resource
                return true;
            }
            
            std::string resourceDept = it->second;
            
            // Allow if departments match
            return userDept == resourceDept;
        }
    );
}
```

### Use Department Policy

```cpp
void DocumentController::view() {
    auto user = AuthenticationMiddleware::getUser(*_request);
    auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
    int docId = std::stoi(_request->getRouteParam("id"));
    
    // Get document from database
    auto doc = getDocument(docId);
    
    // Create context with resource attributes
    AuthorizationContext ctx;
    ctx.user = user;
    ctx.permission = Permission("documents.read");
    ctx.resourceType = "documents";
    ctx.resourceId = docId;
    ctx.resourceAttributes["department"] = doc["department"];
    
    // Check permission and policy
    auto decision = authzEngine->authorize(ctx);
    if (!decision.granted) {
        _response->setStatus(403);
        _response->json({
            {"success", false},
            {"error", "You can only access documents from your department"}
        });
        return;
    }
    
    // Return document...
}
```


## Step 4: IP Whitelist Policy

Create a policy that restricts access based on IP address.

### Register IP Whitelist Policy

```cpp
void setupPolicies() {
    auto policyEngine = container.resolve<PolicyEngine>("policyEngine");
    
    // IP whitelist for admin operations
    std::vector<std::string> allowedIPs = {
        "192.168.1.0/24",  // Office network
        "10.0.0.0/8",      // VPN network
        "203.0.113.0/24"   // Remote office
    };
    
    policyEngine->registerPolicy("ip_whitelist",
        [allowedIPs](const AuthorizationContext& ctx) {
            std::string clientIP = ctx.ipAddress;
            
            // Check if IP is in whitelist
            for (const auto& allowedIP : allowedIPs) {
                if (ipMatchesNetwork(clientIP, allowedIP)) {
                    return true;
                }
            }
            
            return false;
        }
    );
}

// Helper function to check IP against CIDR notation
bool ipMatchesNetwork(const std::string& ip, const std::string& network) {
    // Parse CIDR notation (e.g., "192.168.1.0/24")
    size_t slashPos = network.find('/');
    if (slashPos == std::string::npos) {
        // Exact match
        return ip == network;
    }
    
    std::string networkIP = network.substr(0, slashPos);
    int prefixLen = std::stoi(network.substr(slashPos + 1));
    
    // Convert IPs to binary and compare prefix bits
    // (Implementation details omitted for brevity)
    return ipPrefixMatches(ip, networkIP, prefixLen);
}
```

### Protect Admin Routes with IP Whitelist

```cpp
void Application::setupRoutes() {
    // Admin operations require IP whitelist
    RoutePermissions adminPerms;
    adminPerms.requiredPermissions = {"admin.access"};
    adminPerms.policies = {"ip_whitelist"};
    
    router.addRoute("GET", "/admin/users", "AdminController", "listUsers")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(adminPerms);
}
```


## Step 5: Combining Multiple Policies

You can combine policies with AND or OR logic.

### AND Logic (All Policies Must Pass)

```cpp
void Application::setupRoutes() {
    // High-security operation requires ALL policies
    RoutePermissions securePerms;
    securePerms.requiredPermissions = {"admin.delete_all"};
    securePerms.policies = {
        "business_hours",
        "ip_whitelist",
        "verified_email"
    };
    // By default, all policies must pass (AND logic)
    
    router.addRoute("DELETE", "/admin/purge", "AdminController", "purgeData")
          ->setMiddleware(authMW)
          ->setMiddleware(authzMW)
          ->setPermissions(securePerms);
}
```

### OR Logic (Any Policy Can Pass)

```cpp
void setupPolicies() {
    auto policyEngine = container.resolve<PolicyEngine>("policyEngine");
    
    // Composite policy: Allow if ANY condition is met
    policyEngine->registerPolicy("emergency_access",
        [policyEngine](const AuthorizationContext& ctx) {
            // Allow if user is admin OR it's business hours OR from office IP
            return policyEngine->evaluateAny({
                "is_admin",
                "business_hours",
                "office_ip"
            }, ctx);
        }
    );
}
```

## Step 6: Testing Policies

Create tests to verify your policies work correctly.

### test_policies.cpp

```cpp
#include "PolicyEngine.h"
#include "AuthorizationContext.h"
#include <iostream>
#include <cassert>

void testBusinessHoursPolicy() {
    PolicyEngine engine;
    
    // Register policy
    engine.registerPolicy("business_hours",
        [](const AuthorizationContext& ctx) {
            int hour = ctx.timestamp.hour();
            int dayOfWeek = ctx.timestamp.dayOfWeek();
            bool isWeekday = (dayOfWeek >= 1 && dayOfWeek <= 5);
            bool isBusinessHours = (hour >= 9 && hour < 17);
            return isWeekday && isBusinessHours;
        }
    );
    
    // Test during business hours (Wednesday, 2 PM)
    AuthorizationContext ctx1;
    ctx1.timestamp = Poco::DateTime(2024, 1, 10, 14, 0, 0);  // Wednesday
    assert(engine.evaluatePolicy("business_hours", ctx1) == true);
    std::cout << "✓ Business hours test passed" << std::endl;
    
    // Test outside business hours (Wednesday, 8 PM)
    AuthorizationContext ctx2;
    ctx2.timestamp = Poco::DateTime(2024, 1, 10, 20, 0, 0);
    assert(engine.evaluatePolicy("business_hours", ctx2) == false);
    std::cout << "✓ After hours test passed" << std::endl;
    
    // Test weekend (Saturday, 2 PM)
    AuthorizationContext ctx3;
    ctx3.timestamp = Poco::DateTime(2024, 1, 13, 14, 0, 0);  // Saturday
    assert(engine.evaluatePolicy("business_hours", ctx3) == false);
    std::cout << "✓ Weekend test passed" << std::endl;
}

int main() {
    std::cout << "Testing custom policies..." << std::endl << std::endl;
    
    testBusinessHoursPolicy();
    
    std::cout << std::endl << "All policy tests passed!" << std::endl;
    return 0;
}
```


## Step 7: Policy Best Practices

### 1. Keep Policies Simple and Focused

```cpp
// GOOD: Single responsibility
policyEngine->registerPolicy("is_verified",
    [](const AuthorizationContext& ctx) {
        return ctx.user->getAttribute("verified") == "true";
    }
);

// BAD: Too many responsibilities
policyEngine->registerPolicy("complex_check",
    [](const AuthorizationContext& ctx) {
        return ctx.user->getAttribute("verified") == "true" &&
               ctx.timestamp.hour() >= 9 &&
               ctx.ipAddress.find("192.168") == 0 &&
               ctx.user->getAttribute("department") == "admin";
    }
);
```

### 2. Handle Missing Data Gracefully

```cpp
policyEngine->registerPolicy("department_check",
    [](const AuthorizationContext& ctx) {
        // Check if attribute exists
        auto dept = ctx.user->getAttribute("department");
        if (dept.empty()) {
            // Decide: deny by default or allow?
            return false;  // Deny if department not set
        }
        
        return dept == "engineering";
    }
);
```

### 3. Make Policies Testable

```cpp
// Extract policy logic into testable function
bool isBusinessHours(const Poco::DateTime& dt) {
    int hour = dt.hour();
    int dayOfWeek = dt.dayOfWeek();
    bool isWeekday = (dayOfWeek >= 1 && dayOfWeek <= 5);
    bool isBusinessHours = (hour >= 9 && hour < 17);
    return isWeekday && isBusinessHours;
}

// Register policy using testable function
policyEngine->registerPolicy("business_hours",
    [](const AuthorizationContext& ctx) {
        return isBusinessHours(ctx.timestamp);
    }
);

// Easy to test
assert(isBusinessHours(Poco::DateTime(2024, 1, 10, 14, 0, 0)) == true);
```

## Summary

Congratulations! You've learned how to create custom authorization policies. Here's what you accomplished:

1. ✅ Created time-based policies (business hours)
2. ✅ Implemented attribute-based policies (department, verification)
3. ✅ Built network-based policies (IP whitelist)
4. ✅ Combined multiple policies with AND/OR logic
5. ✅ Tested policies thoroughly
6. ✅ Learned best practices for policy development

## Key Takeaways

- **Policies are powerful**: They enable complex business rules beyond simple permissions
- **Keep them simple**: Each policy should have a single, clear purpose
- **Test thoroughly**: Policies control access, so test all edge cases
- **Handle errors gracefully**: Missing data should have predictable behavior
- **Use composition**: Combine simple policies to create complex rules

## Common Policy Patterns

1. **Time-based**: Business hours, expiration dates, time windows
2. **Attribute-based**: User attributes, resource properties, relationships
3. **Network-based**: IP whitelists, geolocation, VPN requirements
4. **Rate limiting**: Request throttling, quota management
5. **Contextual**: Request headers, user agent, referrer
6. **Composite**: Combining multiple policies with logic operators

## Troubleshooting

### Policy Always Returns False

1. Add logging to see what values are being checked
2. Verify attribute names match exactly (case-sensitive)
3. Check that context is populated correctly
4. Test policy in isolation with known inputs

### Policy Not Being Evaluated

1. Verify policy is registered with correct name
2. Check that route/controller references correct policy name
3. Ensure authorization middleware is applied
4. Check for exceptions in policy code

## Next Steps

- **Authorization Best Practices** - Learn advanced patterns and optimization
- **Authorization Scenarios** - See real-world examples and use cases

## See Also

- [Tutorial: Basic RBAC](TUTORIAL_BASIC_RBAC.md)
- [Tutorial: Ownership-Based Authorization](TUTORIAL_OWNERSHIP_AUTHORIZATION.md)
- [Authorization Setup Guide](AUTHORIZATION_SETUP.md)
- [Authorization API Documentation](AUTHORIZATION_API.md)
- [Authorization Best Practices](AUTHORIZATION_BEST_PRACTICES.md)
- [Authorization Scenarios](AUTHORIZATION_SCENARIOS.md)
