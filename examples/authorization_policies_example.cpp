/**
 * Authorization Policies Example
 * 
 * This example demonstrates how to create and use custom authorization policies
 * in the Poco Web Framework authorization system.
 * 
 * Custom policies allow you to implement business-specific authorization logic
 * beyond simple permission checking. Policies can evaluate:
 * - Time-based restrictions (business hours, expiration dates)
 * - Attribute-based access control (department, location, role attributes)
 * - Network-based restrictions (IP whitelisting, geo-fencing)
 * - Complex business rules (approval workflows, hierarchies)
 * 
 * Requirements: 5.1, 12.1, 12.2, 12.3
 */

#include "../src/PolicyEngine.h"
#include "../src/AuthorizationContext.h"
#include "../src/UserIdentity.h"
#include "../src/Permission.h"
#include "../src/Logger.h"
#include <Poco/DateTime.h>
#include <Poco/Net/IPAddress.h>
#include <iostream>
#include <memory>
#include <vector>
#include <set>

using namespace PocoWebFramework;

/**
 * Example 1: Business Hours Policy
 * 
 * This policy restricts access to business hours only (9 AM to 5 PM).
 * Useful for limiting certain operations to working hours.
 * 
 * Use cases:
 * - Restrict financial transactions to business hours
 * - Limit administrative operations to working hours
 * - Enforce maintenance windows
 */
bool businessHoursPolicy(const AuthorizationContext& ctx) {
    // Get current hour from the context timestamp
    int hour = ctx.timestamp.hour();
    
    // Allow access only between 9 AM and 5 PM
    return hour >= 9 && hour < 17;
}

/**
 * Example 2: Own Department Policy
 * 
 * This policy allows access only if the user is in the same department
 * as the resource being accessed.
 * 
 * Use cases:
 * - Department-specific document access
 * - Team-based resource isolation
 * - Organizational hierarchy enforcement
 * 
 * Note: This example assumes department information is stored in
 * resourceAttributes. In a real application, you might query this
 * from a database or user service.
 */
bool ownDepartmentPolicy(const AuthorizationContext& ctx) {
    // For this example, we'll assume department is stored in requestData
    // In a real application, you would query the user's department from
    // the database or user service
    
    // Get user's department from request data (would typically come from user profile)
    auto userDeptIt = ctx.requestData.find("user_department");
    if (userDeptIt == ctx.requestData.end()) {
        // If user department is not available, deny access
        return false;
    }
    std::string userDepartment = userDeptIt->second;
    
    // Get resource's department from resource attributes
    auto resourceDeptIt = ctx.resourceAttributes.find("department");
    if (resourceDeptIt == ctx.resourceAttributes.end()) {
        // If resource has no department, deny access
        return false;
    }
    std::string resourceDepartment = resourceDeptIt->second;
    
    // Allow access only if departments match
    return userDepartment == resourceDepartment;
}

/**
 * Example 3: IP Whitelist Policy
 * 
 * This policy restricts access to requests from whitelisted IP addresses.
 * 
 * Use cases:
 * - Restrict admin access to office network
 * - Limit API access to known partners
 * - Enforce geographic restrictions
 * - Compliance with data residency requirements
 */
bool ipWhitelistPolicy(const AuthorizationContext& ctx) {
    // Define whitelisted IP addresses
    // In a real application, this would be loaded from configuration
    static const std::set<std::string> whitelist = {
        "127.0.0.1",        // Localhost
        "192.168.1.0/24",   // Local network (simplified - real implementation would use CIDR)
        "10.0.0.0/8",       // Private network
        "203.0.113.0/24"    // Example public network
    };
    
    // Get the client IP address from context
    std::string clientIp = ctx.ipAddress;
    
    if (clientIp.empty()) {
        // If IP is not available, deny access
        return false;
    }
    
    // Simple exact match check
    // In a real implementation, you would use proper CIDR matching
    if (whitelist.find(clientIp) != whitelist.end()) {
        return true;
    }
    
    // Check if IP matches any CIDR range (simplified)
    // For production, use a proper IP/CIDR matching library
    for (const auto& allowed : whitelist) {
        if (allowed.find('/') != std::string::npos) {
            // This is a CIDR range - simplified check
            // Extract network prefix
            std::string prefix = allowed.substr(0, allowed.find('/'));
            if (clientIp.find(prefix.substr(0, prefix.rfind('.'))) == 0) {
                return true;
            }
        }
    }
    
    return false;
}

/**
 * Example 4: Weekday Only Policy
 * 
 * This policy restricts access to weekdays only (Monday-Friday).
 */
bool weekdayOnlyPolicy(const AuthorizationContext& ctx) {
    int dayOfWeek = ctx.timestamp.dayOfWeek();
    // Poco::DateTime: 0 = Sunday, 1 = Monday, ..., 6 = Saturday
    return dayOfWeek >= 1 && dayOfWeek <= 5;
}

/**
 * Example 5: Resource Age Policy
 * 
 * This policy allows access only if the resource is newer than a certain age.
 * Useful for enforcing retention policies or limiting access to old data.
 */
bool resourceAgePolicy(const AuthorizationContext& ctx) {
    // Get resource creation date from attributes
    auto createdAtIt = ctx.resourceAttributes.find("created_at");
    if (createdAtIt == ctx.resourceAttributes.end()) {
        // If creation date is not available, deny access
        return false;
    }
    
    // Parse the creation date (assuming ISO 8601 format)
    // In a real application, you would use proper date parsing
    // For this example, we'll do a simple check
    
    // Allow access only to resources created in the last 90 days
    // This is a simplified example - real implementation would parse dates properly
    return true; // Simplified for example
}

/**
 * Example 6: User Status Policy
 * 
 * This policy checks if the user account is in good standing.
 */
bool userStatusPolicy(const AuthorizationContext& ctx) {
    if (!ctx.user) {
        return false;
    }
    
    // Check if user is active and not locked or disabled
    return ctx.user->isActive() && 
           !ctx.user->isLocked() && 
           !ctx.user->isDisabled();
}

/**
 * Demonstration of policy registration and usage
 */
void demonstratePolicyUsage() {
    std::cout << "=== Authorization Policies Example ===" << std::endl << std::endl;
    
    // Create a logger for policy evaluation
    auto logger = std::make_shared<Logger>("logs/authorization.log");
    
    // Create a policy engine
    PolicyEngine policyEngine(logger);
    
    std::cout << "1. Registering custom policies..." << std::endl;
    
    // Register the business hours policy
    policyEngine.registerPolicy("business_hours", businessHoursPolicy);
    std::cout << "   - Registered 'business_hours' policy" << std::endl;
    
    // Register the own department policy
    policyEngine.registerPolicy("own_department", ownDepartmentPolicy);
    std::cout << "   - Registered 'own_department' policy" << std::endl;
    
    // Register the IP whitelist policy
    policyEngine.registerPolicy("ip_whitelist", ipWhitelistPolicy);
    std::cout << "   - Registered 'ip_whitelist' policy" << std::endl;
    
    // Register the weekday only policy
    policyEngine.registerPolicy("weekday_only", weekdayOnlyPolicy);
    std::cout << "   - Registered 'weekday_only' policy" << std::endl;
    
    // Register the resource age policy
    policyEngine.registerPolicy("resource_age", resourceAgePolicy);
    std::cout << "   - Registered 'resource_age' policy" << std::endl;
    
    // Register the user status policy
    policyEngine.registerPolicy("user_status", userStatusPolicy);
    std::cout << "   - Registered 'user_status' policy" << std::endl;
    
    // Register a lambda policy inline
    policyEngine.registerPolicy("admin_only", [](const AuthorizationContext& ctx) {
        // Check if user has admin role in request data
        auto roleIt = ctx.requestData.find("user_role");
        return roleIt != ctx.requestData.end() && roleIt->second == "admin";
    });
    std::cout << "   - Registered 'admin_only' policy (inline lambda)" << std::endl;
    
    std::cout << std::endl;
    
    // Create a sample authorization context
    std::cout << "2. Creating sample authorization context..." << std::endl;
    
    auto user = std::make_shared<UserIdentity>(1, "john.doe", "john@example.com");
    user->setActive(true);
    
    AuthorizationContext context;
    context.user = user;
    context.permission = Permission("documents.read");
    context.resourceType = "documents";
    context.resourceId = 123;
    context.resourceAttributes["department"] = "engineering";
    context.resourceAttributes["created_at"] = "2024-01-15";
    context.ipAddress = "192.168.1.100";
    context.userAgent = "Mozilla/5.0";
    context.requestData["user_department"] = "engineering";
    context.requestData["user_role"] = "developer";
    context.timestamp = Poco::DateTime();
    
    std::cout << "   - User: " << user->getUsername() << " (ID: " << user->getId() << ")" << std::endl;
    std::cout << "   - Permission: " << context.permission.getName() << std::endl;
    std::cout << "   - Resource: " << context.resourceType.value() << " #" << context.resourceId.value() << std::endl;
    std::cout << "   - IP Address: " << context.ipAddress << std::endl;
    std::cout << std::endl;
    
    // Evaluate individual policies
    std::cout << "3. Evaluating individual policies..." << std::endl;
    
    bool businessHoursResult = policyEngine.evaluatePolicy("business_hours", context);
    std::cout << "   - business_hours: " << (businessHoursResult ? "ALLOWED" : "DENIED") << std::endl;
    
    bool ownDepartmentResult = policyEngine.evaluatePolicy("own_department", context);
    std::cout << "   - own_department: " << (ownDepartmentResult ? "ALLOWED" : "DENIED") << std::endl;
    
    bool ipWhitelistResult = policyEngine.evaluatePolicy("ip_whitelist", context);
    std::cout << "   - ip_whitelist: " << (ipWhitelistResult ? "ALLOWED" : "DENIED") << std::endl;
    
    bool weekdayOnlyResult = policyEngine.evaluatePolicy("weekday_only", context);
    std::cout << "   - weekday_only: " << (weekdayOnlyResult ? "ALLOWED" : "DENIED") << std::endl;
    
    bool userStatusResult = policyEngine.evaluatePolicy("user_status", context);
    std::cout << "   - user_status: " << (userStatusResult ? "ALLOWED" : "DENIED") << std::endl;
    
    std::cout << std::endl;
    
    // Demonstrate policy composition with AND logic
    std::cout << "4. Demonstrating policy composition (AND logic)..." << std::endl;
    std::cout << "   Checking if user satisfies ALL of: business_hours, own_department, user_status" << std::endl;
    
    std::vector<std::string> andPolicies = {"business_hours", "own_department", "user_status"};
    bool andResult = policyEngine.evaluateAll(andPolicies, context);
    std::cout << "   Result: " << (andResult ? "ALLOWED (all policies passed)" : "DENIED (at least one policy failed)") << std::endl;
    std::cout << std::endl;
    
    // Demonstrate policy composition with OR logic
    std::cout << "5. Demonstrating policy composition (OR logic)..." << std::endl;
    std::cout << "   Checking if user satisfies ANY of: admin_only, own_department" << std::endl;
    
    std::vector<std::string> orPolicies = {"admin_only", "own_department"};
    bool orResult = policyEngine.evaluateAny(orPolicies, context);
    std::cout << "   Result: " << (orResult ? "ALLOWED (at least one policy passed)" : "DENIED (all policies failed)") << std::endl;
    std::cout << std::endl;
    
    // Demonstrate policy exception handling
    std::cout << "6. Demonstrating policy exception handling..." << std::endl;
    
    policyEngine.registerPolicy("faulty_policy", [](const AuthorizationContext& ctx) {
        throw std::runtime_error("Simulated policy error");
        return true;
    });
    
    std::cout << "   - Registered 'faulty_policy' that throws an exception" << std::endl;
    
    bool faultyResult = policyEngine.evaluatePolicy("faulty_policy", context);
    std::cout << "   - faulty_policy result: " << (faultyResult ? "ALLOWED" : "DENIED") << std::endl;
    std::cout << "   - Exception was caught and logged, access was denied" << std::endl;
    std::cout << std::endl;
    
    // Demonstrate policy removal
    std::cout << "7. Demonstrating policy management..." << std::endl;
    
    std::cout << "   - Has 'business_hours' policy: " << (policyEngine.hasPolicy("business_hours") ? "yes" : "no") << std::endl;
    
    policyEngine.removePolicy("business_hours");
    std::cout << "   - Removed 'business_hours' policy" << std::endl;
    
    std::cout << "   - Has 'business_hours' policy: " << (policyEngine.hasPolicy("business_hours") ? "yes" : "no") << std::endl;
    std::cout << std::endl;
    
    std::cout << "=== Example Complete ===" << std::endl;
}

/**
 * Real-world usage example: Integrating policies with authorization engine
 */
void demonstrateIntegrationExample() {
    std::cout << std::endl << "=== Integration Example ===" << std::endl << std::endl;
    
    std::cout << "In a real application, you would register policies during bootstrap:" << std::endl;
    std::cout << std::endl;
    
    std::cout << "// In Application::bootstrap()" << std::endl;
    std::cout << "auto& container = getServiceContainer();" << std::endl;
    std::cout << std::endl;
    std::cout << "container.registerService<PolicyEngine>(\"policyEngine\", []() {" << std::endl;
    std::cout << "    auto engine = std::make_shared<PolicyEngine>();" << std::endl;
    std::cout << "    " << std::endl;
    std::cout << "    // Register business policies" << std::endl;
    std::cout << "    engine->registerPolicy(\"business_hours\", businessHoursPolicy);" << std::endl;
    std::cout << "    engine->registerPolicy(\"own_department\", ownDepartmentPolicy);" << std::endl;
    std::cout << "    engine->registerPolicy(\"ip_whitelist\", ipWhitelistPolicy);" << std::endl;
    std::cout << "    " << std::endl;
    std::cout << "    return engine;" << std::endl;
    std::cout << "});" << std::endl;
    std::cout << std::endl;
    
    std::cout << "Then use policies in route configuration:" << std::endl;
    std::cout << std::endl;
    std::cout << "RoutePermissions financialPerms;" << std::endl;
    std::cout << "financialPerms.requiredPermissions = {\"finance.access\"};" << std::endl;
    std::cout << "financialPerms.policies = {\"business_hours\", \"ip_whitelist\"};" << std::endl;
    std::cout << "router->addRoute(\"POST\", \"/api/transactions\", \"FinanceController\", \"create\")" << std::endl;
    std::cout << "      ->setMiddleware(authzMiddleware)" << std::endl;
    std::cout << "      ->setPermissions(financialPerms);" << std::endl;
    std::cout << std::endl;
}

int main() {
    try {
        demonstratePolicyUsage();
        demonstrateIntegrationExample();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}
