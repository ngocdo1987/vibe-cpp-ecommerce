#include <gtest/gtest.h>
#include "../src/PolicyEngine.h"
#include "../src/AuthorizationContext.h"
#include "../src/Permission.h"
#include "../src/UserIdentity.h"
#include <memory>
#include <set>

/**
 * Test suite for example authorization policies
 * 
 * Tests the custom policies demonstrated in authorization_policies_example.cpp
 * to ensure they work correctly.
 * 
 * Requirements: 5.1, 12.1, 12.2, 12.3
 */

class AuthorizationPoliciesExampleTest : public ::testing::Test {
protected:
    void SetUp() override {
        engine = std::make_shared<PolicyEngine>();
        
        // Create a basic authorization context for testing
        context.user = std::make_shared<UserIdentity>(1, "testuser", "test@example.com");
        context.permission = Permission("test.action");
        context.timestamp = Poco::DateTime();
    }
    
    std::shared_ptr<PolicyEngine> engine;
    AuthorizationContext context;
};

// Test Business Hours Policy
TEST_F(AuthorizationPoliciesExampleTest, BusinessHoursPolicyAllowsDuringBusinessHours) {
    engine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
        int hour = ctx.timestamp.hour();
        return hour >= 9 && hour < 17;
    });
    
    // Set time to 10 AM (during business hours)
    context.timestamp = Poco::DateTime(2024, 1, 15, 10, 0, 0);
    
    bool result = engine->evaluatePolicy("business_hours", context);
    
    EXPECT_TRUE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, BusinessHoursPolicyDeniesOutsideBusinessHours) {
    engine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
        int hour = ctx.timestamp.hour();
        return hour >= 9 && hour < 17;
    });
    
    // Set time to 8 PM (outside business hours)
    context.timestamp = Poco::DateTime(2024, 1, 15, 20, 0, 0);
    
    bool result = engine->evaluatePolicy("business_hours", context);
    
    EXPECT_FALSE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, BusinessHoursPolicyDeniesEarlyMorning) {
    engine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
        int hour = ctx.timestamp.hour();
        return hour >= 9 && hour < 17;
    });
    
    // Set time to 6 AM (before business hours)
    context.timestamp = Poco::DateTime(2024, 1, 15, 6, 0, 0);
    
    bool result = engine->evaluatePolicy("business_hours", context);
    
    EXPECT_FALSE(result);
}

// Test Own Department Policy
TEST_F(AuthorizationPoliciesExampleTest, OwnDepartmentPolicyAllowsSameDepartment) {
    engine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
        auto userDeptIt = ctx.requestData.find("user_department");
        if (userDeptIt == ctx.requestData.end()) {
            return false;
        }
        
        auto resourceDeptIt = ctx.resourceAttributes.find("department");
        if (resourceDeptIt == ctx.resourceAttributes.end()) {
            return false;
        }
        
        return userDeptIt->second == resourceDeptIt->second;
    });
    
    context.requestData["user_department"] = "engineering";
    context.resourceAttributes["department"] = "engineering";
    
    bool result = engine->evaluatePolicy("own_department", context);
    
    EXPECT_TRUE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, OwnDepartmentPolicyDeniesDifferentDepartment) {
    engine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
        auto userDeptIt = ctx.requestData.find("user_department");
        if (userDeptIt == ctx.requestData.end()) {
            return false;
        }
        
        auto resourceDeptIt = ctx.resourceAttributes.find("department");
        if (resourceDeptIt == ctx.resourceAttributes.end()) {
            return false;
        }
        
        return userDeptIt->second == resourceDeptIt->second;
    });
    
    context.requestData["user_department"] = "engineering";
    context.resourceAttributes["department"] = "marketing";
    
    bool result = engine->evaluatePolicy("own_department", context);
    
    EXPECT_FALSE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, OwnDepartmentPolicyDeniesWhenUserDepartmentMissing) {
    engine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
        auto userDeptIt = ctx.requestData.find("user_department");
        if (userDeptIt == ctx.requestData.end()) {
            return false;
        }
        
        auto resourceDeptIt = ctx.resourceAttributes.find("department");
        if (resourceDeptIt == ctx.resourceAttributes.end()) {
            return false;
        }
        
        return userDeptIt->second == resourceDeptIt->second;
    });
    
    // Don't set user_department
    context.resourceAttributes["department"] = "engineering";
    
    bool result = engine->evaluatePolicy("own_department", context);
    
    EXPECT_FALSE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, OwnDepartmentPolicyDeniesWhenResourceDepartmentMissing) {
    engine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
        auto userDeptIt = ctx.requestData.find("user_department");
        if (userDeptIt == ctx.requestData.end()) {
            return false;
        }
        
        auto resourceDeptIt = ctx.resourceAttributes.find("department");
        if (resourceDeptIt == ctx.resourceAttributes.end()) {
            return false;
        }
        
        return userDeptIt->second == resourceDeptIt->second;
    });
    
    context.requestData["user_department"] = "engineering";
    // Don't set resource department
    
    bool result = engine->evaluatePolicy("own_department", context);
    
    EXPECT_FALSE(result);
}

// Test IP Whitelist Policy
TEST_F(AuthorizationPoliciesExampleTest, IpWhitelistPolicyAllowsWhitelistedIp) {
    engine->registerPolicy("ip_whitelist", [](const AuthorizationContext& ctx) {
        static const std::set<std::string> whitelist = {
            "127.0.0.1",
            "192.168.1.100",
            "10.0.0.1"
        };
        
        if (ctx.ipAddress.empty()) {
            return false;
        }
        
        return whitelist.find(ctx.ipAddress) != whitelist.end();
    });
    
    context.ipAddress = "192.168.1.100";
    
    bool result = engine->evaluatePolicy("ip_whitelist", context);
    
    EXPECT_TRUE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, IpWhitelistPolicyDeniesNonWhitelistedIp) {
    engine->registerPolicy("ip_whitelist", [](const AuthorizationContext& ctx) {
        static const std::set<std::string> whitelist = {
            "127.0.0.1",
            "192.168.1.100",
            "10.0.0.1"
        };
        
        if (ctx.ipAddress.empty()) {
            return false;
        }
        
        return whitelist.find(ctx.ipAddress) != whitelist.end();
    });
    
    context.ipAddress = "8.8.8.8";
    
    bool result = engine->evaluatePolicy("ip_whitelist", context);
    
    EXPECT_FALSE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, IpWhitelistPolicyDeniesEmptyIp) {
    engine->registerPolicy("ip_whitelist", [](const AuthorizationContext& ctx) {
        static const std::set<std::string> whitelist = {
            "127.0.0.1",
            "192.168.1.100",
            "10.0.0.1"
        };
        
        if (ctx.ipAddress.empty()) {
            return false;
        }
        
        return whitelist.find(ctx.ipAddress) != whitelist.end();
    });
    
    context.ipAddress = "";
    
    bool result = engine->evaluatePolicy("ip_whitelist", context);
    
    EXPECT_FALSE(result);
}

// Test Weekday Only Policy
TEST_F(AuthorizationPoliciesExampleTest, WeekdayOnlyPolicyAllowsWeekdays) {
    engine->registerPolicy("weekday_only", [](const AuthorizationContext& ctx) {
        int dayOfWeek = ctx.timestamp.dayOfWeek();
        return dayOfWeek >= 1 && dayOfWeek <= 5;
    });
    
    // Set to Wednesday (day 3)
    context.timestamp = Poco::DateTime(2024, 1, 17, 10, 0, 0);  // Wednesday
    
    bool result = engine->evaluatePolicy("weekday_only", context);
    
    EXPECT_TRUE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, WeekdayOnlyPolicyDeniesSaturday) {
    engine->registerPolicy("weekday_only", [](const AuthorizationContext& ctx) {
        int dayOfWeek = ctx.timestamp.dayOfWeek();
        return dayOfWeek >= 1 && dayOfWeek <= 5;
    });
    
    // Set to Saturday (day 6)
    context.timestamp = Poco::DateTime(2024, 1, 20, 10, 0, 0);  // Saturday
    
    bool result = engine->evaluatePolicy("weekday_only", context);
    
    EXPECT_FALSE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, WeekdayOnlyPolicyDeniesSunday) {
    engine->registerPolicy("weekday_only", [](const AuthorizationContext& ctx) {
        int dayOfWeek = ctx.timestamp.dayOfWeek();
        return dayOfWeek >= 1 && dayOfWeek <= 5;
    });
    
    // Set to Sunday (day 0)
    context.timestamp = Poco::DateTime(2024, 1, 21, 10, 0, 0);  // Sunday
    
    bool result = engine->evaluatePolicy("weekday_only", context);
    
    EXPECT_FALSE(result);
}

// Test User Status Policy
TEST_F(AuthorizationPoliciesExampleTest, UserStatusPolicyAllowsActiveUser) {
    engine->registerPolicy("user_status", [](const AuthorizationContext& ctx) {
        if (!ctx.user) {
            return false;
        }
        
        return ctx.user->isActive() && 
               !ctx.user->isLocked() && 
               !ctx.user->isDisabled();
    });
    
    context.user->setActive(true);
    context.user->setLocked(false);
    context.user->setDisabled(false);
    
    bool result = engine->evaluatePolicy("user_status", context);
    
    EXPECT_TRUE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, UserStatusPolicyDeniesInactiveUser) {
    engine->registerPolicy("user_status", [](const AuthorizationContext& ctx) {
        if (!ctx.user) {
            return false;
        }
        
        return ctx.user->isActive() && 
               !ctx.user->isLocked() && 
               !ctx.user->isDisabled();
    });
    
    context.user->setActive(false);
    context.user->setLocked(false);
    context.user->setDisabled(false);
    
    bool result = engine->evaluatePolicy("user_status", context);
    
    EXPECT_FALSE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, UserStatusPolicyDeniesLockedUser) {
    engine->registerPolicy("user_status", [](const AuthorizationContext& ctx) {
        if (!ctx.user) {
            return false;
        }
        
        return ctx.user->isActive() && 
               !ctx.user->isLocked() && 
               !ctx.user->isDisabled();
    });
    
    context.user->setActive(true);
    context.user->setLocked(true);
    context.user->setDisabled(false);
    
    bool result = engine->evaluatePolicy("user_status", context);
    
    EXPECT_FALSE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, UserStatusPolicyDeniesDisabledUser) {
    engine->registerPolicy("user_status", [](const AuthorizationContext& ctx) {
        if (!ctx.user) {
            return false;
        }
        
        return ctx.user->isActive() && 
               !ctx.user->isLocked() && 
               !ctx.user->isDisabled();
    });
    
    context.user->setActive(true);
    context.user->setLocked(false);
    context.user->setDisabled(true);
    
    bool result = engine->evaluatePolicy("user_status", context);
    
    EXPECT_FALSE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, UserStatusPolicyDeniesNullUser) {
    engine->registerPolicy("user_status", [](const AuthorizationContext& ctx) {
        if (!ctx.user) {
            return false;
        }
        
        return ctx.user->isActive() && 
               !ctx.user->isLocked() && 
               !ctx.user->isDisabled();
    });
    
    context.user = nullptr;
    
    bool result = engine->evaluatePolicy("user_status", context);
    
    EXPECT_FALSE(result);
}

// Test Policy Composition
TEST_F(AuthorizationPoliciesExampleTest, PolicyCompositionAndLogicRequiresAllPolicies) {
    // Register multiple policies
    engine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
        int hour = ctx.timestamp.hour();
        return hour >= 9 && hour < 17;
    });
    
    engine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
        auto userDeptIt = ctx.requestData.find("user_department");
        auto resourceDeptIt = ctx.resourceAttributes.find("department");
        if (userDeptIt == ctx.requestData.end() || resourceDeptIt == ctx.resourceAttributes.end()) {
            return false;
        }
        return userDeptIt->second == resourceDeptIt->second;
    });
    
    engine->registerPolicy("user_status", [](const AuthorizationContext& ctx) {
        if (!ctx.user) return false;
        return ctx.user->isActive() && !ctx.user->isLocked() && !ctx.user->isDisabled();
    });
    
    // Set up context that satisfies all policies
    context.timestamp = Poco::DateTime(2024, 1, 15, 10, 0, 0);  // 10 AM
    context.requestData["user_department"] = "engineering";
    context.resourceAttributes["department"] = "engineering";
    context.user->setActive(true);
    context.user->setLocked(false);
    context.user->setDisabled(false);
    
    std::vector<std::string> policies = {"business_hours", "own_department", "user_status"};
    bool result = engine->evaluateAll(policies, context);
    
    EXPECT_TRUE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, PolicyCompositionAndLogicFailsIfOnePolicyFails) {
    // Register multiple policies
    engine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
        int hour = ctx.timestamp.hour();
        return hour >= 9 && hour < 17;
    });
    
    engine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
        auto userDeptIt = ctx.requestData.find("user_department");
        auto resourceDeptIt = ctx.resourceAttributes.find("department");
        if (userDeptIt == ctx.requestData.end() || resourceDeptIt == ctx.resourceAttributes.end()) {
            return false;
        }
        return userDeptIt->second == resourceDeptIt->second;
    });
    
    // Set up context where business_hours passes but own_department fails
    context.timestamp = Poco::DateTime(2024, 1, 15, 10, 0, 0);  // 10 AM
    context.requestData["user_department"] = "engineering";
    context.resourceAttributes["department"] = "marketing";  // Different department
    
    std::vector<std::string> policies = {"business_hours", "own_department"};
    bool result = engine->evaluateAll(policies, context);
    
    EXPECT_FALSE(result);
}

TEST_F(AuthorizationPoliciesExampleTest, PolicyCompositionOrLogicPassesIfOnePolicyPasses) {
    // Register multiple policies
    engine->registerPolicy("admin_only", [](const AuthorizationContext& ctx) {
        auto roleIt = ctx.requestData.find("user_role");
        return roleIt != ctx.requestData.end() && roleIt->second == "admin";
    });
    
    engine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
        auto userDeptIt = ctx.requestData.find("user_department");
        auto resourceDeptIt = ctx.resourceAttributes.find("department");
        if (userDeptIt == ctx.requestData.end() || resourceDeptIt == ctx.resourceAttributes.end()) {
            return false;
        }
        return userDeptIt->second == resourceDeptIt->second;
    });
    
    // Set up context where user is not admin but is in same department
    context.requestData["user_role"] = "developer";
    context.requestData["user_department"] = "engineering";
    context.resourceAttributes["department"] = "engineering";
    
    std::vector<std::string> policies = {"admin_only", "own_department"};
    bool result = engine->evaluateAny(policies, context);
    
    EXPECT_TRUE(result);
}
