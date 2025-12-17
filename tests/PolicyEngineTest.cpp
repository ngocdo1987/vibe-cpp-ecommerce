#include <gtest/gtest.h>
#include "../src/PolicyEngine.h"
#include "../src/AuthorizationContext.h"
#include "../src/AuthorizationDecision.h"
#include "../src/Permission.h"
#include "../src/UserIdentity.h"
#include <memory>

/**
 * Test suite for PolicyEngine class
 * 
 * Tests policy registration, evaluation, composition (AND/OR logic),
 * and exception handling.
 * 
 * Requirements: 5.1, 5.2, 5.5, 5.6, 12.1, 12.2, 12.4
 */

class PolicyEngineTest : public ::testing::Test {
protected:
    void SetUp() override {
        engine = std::make_shared<PolicyEngine>();
        
        // Create a basic authorization context for testing
        context.user = std::make_shared<UserIdentity>(1, "testuser");
        context.permission = Permission("test.action");
        context.timestamp = Poco::DateTime();
    }
    
    std::shared_ptr<PolicyEngine> engine;
    AuthorizationContext context;
};

// Test policy registration
TEST_F(PolicyEngineTest, RegisterPolicyStoresPolicy) {
    engine->registerPolicy("test_policy", [](const AuthorizationContext& ctx) {
        return true;
    });
    
    EXPECT_TRUE(engine->hasPolicy("test_policy"));
}

TEST_F(PolicyEngineTest, RegisterPolicyWithSameNameReplacesExisting) {
    engine->registerPolicy("test_policy", [](const AuthorizationContext& ctx) {
        return true;
    });
    
    engine->registerPolicy("test_policy", [](const AuthorizationContext& ctx) {
        return false;
    });
    
    EXPECT_TRUE(engine->hasPolicy("test_policy"));
    EXPECT_FALSE(engine->evaluatePolicy("test_policy", context));
}

TEST_F(PolicyEngineTest, HasPolicyReturnsFalseForNonExistentPolicy) {
    EXPECT_FALSE(engine->hasPolicy("nonexistent"));
}

// Test policy evaluation
TEST_F(PolicyEngineTest, EvaluatePolicyInvokesFunction) {
    bool invoked = false;
    
    engine->registerPolicy("test_policy", [&invoked](const AuthorizationContext& ctx) {
        invoked = true;
        return true;
    });
    
    engine->evaluatePolicy("test_policy", context);
    
    EXPECT_TRUE(invoked);
}

TEST_F(PolicyEngineTest, EvaluatePolicyPassesContext) {
    std::shared_ptr<UserIdentity> capturedUser;
    
    engine->registerPolicy("test_policy", [&capturedUser](const AuthorizationContext& ctx) {
        capturedUser = ctx.user;
        return true;
    });
    
    engine->evaluatePolicy("test_policy", context);
    
    EXPECT_EQ(context.user, capturedUser);
    EXPECT_EQ(1, capturedUser->getId());
}

TEST_F(PolicyEngineTest, EvaluatePolicyReturnsTrue) {
    engine->registerPolicy("allow_policy", [](const AuthorizationContext& ctx) {
        return true;
    });
    
    bool result = engine->evaluatePolicy("allow_policy", context);
    
    EXPECT_TRUE(result);
}

TEST_F(PolicyEngineTest, EvaluatePolicyReturnsFalse) {
    engine->registerPolicy("deny_policy", [](const AuthorizationContext& ctx) {
        return false;
    });
    
    bool result = engine->evaluatePolicy("deny_policy", context);
    
    EXPECT_FALSE(result);
}

TEST_F(PolicyEngineTest, EvaluatePolicyThrowsForNonExistentPolicy) {
    EXPECT_THROW(
        engine->evaluatePolicy("nonexistent", context),
        std::runtime_error
    );
}

// Test exception handling
TEST_F(PolicyEngineTest, EvaluatePolicyReturnsFalseOnException) {
    engine->registerPolicy("throwing_policy", [](const AuthorizationContext& ctx) {
        throw std::runtime_error("Policy error");
    });
    
    bool result = engine->evaluatePolicy("throwing_policy", context);
    
    EXPECT_FALSE(result);
}

TEST_F(PolicyEngineTest, EvaluatePolicyReturnsFalseOnUnknownException) {
    engine->registerPolicy("throwing_policy", [](const AuthorizationContext& ctx) {
        throw "Unknown error";
    });
    
    bool result = engine->evaluatePolicy("throwing_policy", context);
    
    EXPECT_FALSE(result);
}

// Test evaluateAll (AND logic)
TEST_F(PolicyEngineTest, EvaluateAllReturnsTrueWhenAllPoliciesPass) {
    engine->registerPolicy("policy1", [](const AuthorizationContext& ctx) {
        return true;
    });
    
    engine->registerPolicy("policy2", [](const AuthorizationContext& ctx) {
        return true;
    });
    
    engine->registerPolicy("policy3", [](const AuthorizationContext& ctx) {
        return true;
    });
    
    std::vector<std::string> policies = {"policy1", "policy2", "policy3"};
    bool result = engine->evaluateAll(policies, context);
    
    EXPECT_TRUE(result);
}

TEST_F(PolicyEngineTest, EvaluateAllReturnsFalseWhenAnyPolicyFails) {
    engine->registerPolicy("policy1", [](const AuthorizationContext& ctx) {
        return true;
    });
    
    engine->registerPolicy("policy2", [](const AuthorizationContext& ctx) {
        return false;  // This one fails
    });
    
    engine->registerPolicy("policy3", [](const AuthorizationContext& ctx) {
        return true;
    });
    
    std::vector<std::string> policies = {"policy1", "policy2", "policy3"};
    bool result = engine->evaluateAll(policies, context);
    
    EXPECT_FALSE(result);
}

TEST_F(PolicyEngineTest, EvaluateAllReturnsTrueForEmptyList) {
    std::vector<std::string> policies;
    bool result = engine->evaluateAll(policies, context);
    
    EXPECT_TRUE(result);
}

TEST_F(PolicyEngineTest, EvaluateAllStopsOnFirstFailure) {
    int evaluationCount = 0;
    
    engine->registerPolicy("policy1", [&evaluationCount](const AuthorizationContext& ctx) {
        evaluationCount++;
        return true;
    });
    
    engine->registerPolicy("policy2", [&evaluationCount](const AuthorizationContext& ctx) {
        evaluationCount++;
        return false;  // Fails here
    });
    
    engine->registerPolicy("policy3", [&evaluationCount](const AuthorizationContext& ctx) {
        evaluationCount++;
        return true;
    });
    
    std::vector<std::string> policies = {"policy1", "policy2", "policy3"};
    engine->evaluateAll(policies, context);
    
    // Should stop after policy2 fails
    EXPECT_EQ(2, evaluationCount);
}

// Test evaluateAny (OR logic)
TEST_F(PolicyEngineTest, EvaluateAnyReturnsTrueWhenAnyPolicyPasses) {
    engine->registerPolicy("policy1", [](const AuthorizationContext& ctx) {
        return false;
    });
    
    engine->registerPolicy("policy2", [](const AuthorizationContext& ctx) {
        return true;  // This one passes
    });
    
    engine->registerPolicy("policy3", [](const AuthorizationContext& ctx) {
        return false;
    });
    
    std::vector<std::string> policies = {"policy1", "policy2", "policy3"};
    bool result = engine->evaluateAny(policies, context);
    
    EXPECT_TRUE(result);
}

TEST_F(PolicyEngineTest, EvaluateAnyReturnsFalseWhenAllPoliciesFail) {
    engine->registerPolicy("policy1", [](const AuthorizationContext& ctx) {
        return false;
    });
    
    engine->registerPolicy("policy2", [](const AuthorizationContext& ctx) {
        return false;
    });
    
    engine->registerPolicy("policy3", [](const AuthorizationContext& ctx) {
        return false;
    });
    
    std::vector<std::string> policies = {"policy1", "policy2", "policy3"};
    bool result = engine->evaluateAny(policies, context);
    
    EXPECT_FALSE(result);
}

TEST_F(PolicyEngineTest, EvaluateAnyReturnsFalseForEmptyList) {
    std::vector<std::string> policies;
    bool result = engine->evaluateAny(policies, context);
    
    EXPECT_FALSE(result);
}

TEST_F(PolicyEngineTest, EvaluateAnyStopsOnFirstSuccess) {
    int evaluationCount = 0;
    
    engine->registerPolicy("policy1", [&evaluationCount](const AuthorizationContext& ctx) {
        evaluationCount++;
        return false;
    });
    
    engine->registerPolicy("policy2", [&evaluationCount](const AuthorizationContext& ctx) {
        evaluationCount++;
        return true;  // Succeeds here
    });
    
    engine->registerPolicy("policy3", [&evaluationCount](const AuthorizationContext& ctx) {
        evaluationCount++;
        return true;
    });
    
    std::vector<std::string> policies = {"policy1", "policy2", "policy3"};
    engine->evaluateAny(policies, context);
    
    // Should stop after policy2 succeeds
    EXPECT_EQ(2, evaluationCount);
}

TEST_F(PolicyEngineTest, EvaluateAnyContinuesOnNonExistentPolicy) {
    engine->registerPolicy("policy1", [](const AuthorizationContext& ctx) {
        return false;
    });
    
    // policy2 doesn't exist
    
    engine->registerPolicy("policy3", [](const AuthorizationContext& ctx) {
        return true;
    });
    
    std::vector<std::string> policies = {"policy1", "nonexistent", "policy3"};
    bool result = engine->evaluateAny(policies, context);
    
    // Should continue past nonexistent policy and find policy3
    EXPECT_TRUE(result);
}

// Test removePolicy
TEST_F(PolicyEngineTest, RemovePolicyDeletesPolicy) {
    engine->registerPolicy("test_policy", [](const AuthorizationContext& ctx) {
        return true;
    });
    
    EXPECT_TRUE(engine->hasPolicy("test_policy"));
    
    engine->removePolicy("test_policy");
    
    EXPECT_FALSE(engine->hasPolicy("test_policy"));
}

TEST_F(PolicyEngineTest, RemovePolicyDoesNothingForNonExistentPolicy) {
    // Should not throw or cause issues
    engine->removePolicy("nonexistent");
    
    EXPECT_FALSE(engine->hasPolicy("nonexistent"));
}

// Test policy with resource context
TEST_F(PolicyEngineTest, PolicyCanAccessResourceInformation) {
    context.resourceType = "posts";
    context.resourceId = 123;
    context.resourceAttributes["status"] = "published";
    
    std::optional<std::string> capturedResourceType;
    std::optional<int> capturedResourceId;
    std::string capturedStatus;
    
    engine->registerPolicy("resource_policy", [&](const AuthorizationContext& ctx) {
        capturedResourceType = ctx.resourceType;
        capturedResourceId = ctx.resourceId;
        capturedStatus = ctx.resourceAttributes.at("status");
        return true;
    });
    
    engine->evaluatePolicy("resource_policy", context);
    
    EXPECT_TRUE(capturedResourceType.has_value());
    EXPECT_EQ("posts", capturedResourceType.value());
    EXPECT_TRUE(capturedResourceId.has_value());
    EXPECT_EQ(123, capturedResourceId.value());
    EXPECT_EQ("published", capturedStatus);
}

// Test policy with request context
TEST_F(PolicyEngineTest, PolicyCanAccessRequestInformation) {
    context.ipAddress = "192.168.1.1";
    context.userAgent = "Mozilla/5.0";
    context.requestData["method"] = "POST";
    
    std::string capturedIp;
    std::string capturedUserAgent;
    std::string capturedMethod;
    
    engine->registerPolicy("request_policy", [&](const AuthorizationContext& ctx) {
        capturedIp = ctx.ipAddress;
        capturedUserAgent = ctx.userAgent;
        capturedMethod = ctx.requestData.at("method");
        return true;
    });
    
    engine->evaluatePolicy("request_policy", context);
    
    EXPECT_EQ("192.168.1.1", capturedIp);
    EXPECT_EQ("Mozilla/5.0", capturedUserAgent);
    EXPECT_EQ("POST", capturedMethod);
}

// Test realistic policy scenarios
TEST_F(PolicyEngineTest, BusinessHoursPolicyExample) {
    engine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
        int hour = ctx.timestamp.hour();
        return hour >= 9 && hour < 17;  // 9 AM to 5 PM
    });
    
    // Set context to business hours (10 AM)
    context.timestamp = Poco::DateTime(2024, 1, 15, 10, 0, 0);
    EXPECT_TRUE(engine->evaluatePolicy("business_hours", context));
    
    // Set context to after hours (8 PM)
    context.timestamp = Poco::DateTime(2024, 1, 15, 20, 0, 0);
    EXPECT_FALSE(engine->evaluatePolicy("business_hours", context));
}

TEST_F(PolicyEngineTest, IpWhitelistPolicyExample) {
    engine->registerPolicy("ip_whitelist", [](const AuthorizationContext& ctx) {
        std::vector<std::string> whitelist = {"192.168.1.1", "10.0.0.1", "172.16.0.1"};
        return std::find(whitelist.begin(), whitelist.end(), ctx.ipAddress) != whitelist.end();
    });
    
    context.ipAddress = "192.168.1.1";
    EXPECT_TRUE(engine->evaluatePolicy("ip_whitelist", context));
    
    context.ipAddress = "8.8.8.8";
    EXPECT_FALSE(engine->evaluatePolicy("ip_whitelist", context));
}
