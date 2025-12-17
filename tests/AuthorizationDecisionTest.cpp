#include <gtest/gtest.h>
#include "../src/AuthorizationDecision.h"

/**
 * Test suite for AuthorizationDecision structure
 * 
 * Tests the basic functionality of the AuthorizationDecision struct,
 * including the static factory methods allow() and deny().
 */

TEST(AuthorizationDecisionTest, AllowFactoryMethodCreatesGrantedDecision) {
    auto decision = AuthorizationDecision::allow();
    
    EXPECT_TRUE(decision.granted);
    EXPECT_EQ("Authorized", decision.reason);
    EXPECT_TRUE(decision.matchedPermissions.empty());
    EXPECT_TRUE(decision.policyName.empty());
}

TEST(AuthorizationDecisionTest, AllowFactoryMethodWithCustomReason) {
    auto decision = AuthorizationDecision::allow("User is resource owner");
    
    EXPECT_TRUE(decision.granted);
    EXPECT_EQ("User is resource owner", decision.reason);
    EXPECT_TRUE(decision.matchedPermissions.empty());
    EXPECT_TRUE(decision.policyName.empty());
}

TEST(AuthorizationDecisionTest, DenyFactoryMethodCreatesDeniedDecision) {
    auto decision = AuthorizationDecision::deny();
    
    EXPECT_FALSE(decision.granted);
    EXPECT_EQ("Insufficient permissions", decision.reason);
    EXPECT_TRUE(decision.matchedPermissions.empty());
    EXPECT_TRUE(decision.policyName.empty());
}

TEST(AuthorizationDecisionTest, DenyFactoryMethodWithCustomReason) {
    auto decision = AuthorizationDecision::deny("Policy evaluation failed");
    
    EXPECT_FALSE(decision.granted);
    EXPECT_EQ("Policy evaluation failed", decision.reason);
    EXPECT_TRUE(decision.matchedPermissions.empty());
    EXPECT_TRUE(decision.policyName.empty());
}

TEST(AuthorizationDecisionTest, CanSetMatchedPermissions) {
    auto decision = AuthorizationDecision::allow("Has required permissions");
    decision.matchedPermissions = {"posts.create", "posts.read"};
    
    EXPECT_TRUE(decision.granted);
    EXPECT_EQ(2, decision.matchedPermissions.size());
    EXPECT_EQ("posts.create", decision.matchedPermissions[0]);
    EXPECT_EQ("posts.read", decision.matchedPermissions[1]);
}

TEST(AuthorizationDecisionTest, CanSetPolicyName) {
    auto decision = AuthorizationDecision::allow("Policy approved");
    decision.policyName = "business_hours";
    
    EXPECT_TRUE(decision.granted);
    EXPECT_EQ("business_hours", decision.policyName);
}

TEST(AuthorizationDecisionTest, StructCanBeDirectlyConstructed) {
    AuthorizationDecision decision;
    decision.granted = true;
    decision.reason = "Direct construction";
    decision.matchedPermissions = {"admin.access"};
    decision.policyName = "custom_policy";
    
    EXPECT_TRUE(decision.granted);
    EXPECT_EQ("Direct construction", decision.reason);
    EXPECT_EQ(1, decision.matchedPermissions.size());
    EXPECT_EQ("admin.access", decision.matchedPermissions[0]);
    EXPECT_EQ("custom_policy", decision.policyName);
}
