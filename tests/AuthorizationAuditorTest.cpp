#include <gtest/gtest.h>
#include "AuthorizationAuditor.h"
#include "AuthorizationContext.h"
#include "AuthorizationDecision.h"
#include "DatabaseConnection.h"
#include "UserIdentity.h"
#include "Permission.h"
#include <Poco/DateTime.h>
#include <memory>

/**
 * Test suite for AuthorizationAuditor.
 * 
 * These tests verify:
 * - Audit logging functionality
 * - Query methods (findByUser, findByPermission, findDenials)
 * - Configuration methods (setEnabled, setLogGranted)
 * - Cleanup functionality (deleteOlderThan)
 * - Conditional logging based on configuration
 */

class AuthorizationAuditorTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create in-memory SQLite database for testing
        db = std::make_shared<DatabaseConnection>("SQLite", ":memory:");
        
        // Create authorization_audit_log table
        std::string createTableSql = R"(
            CREATE TABLE authorization_audit_log (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                user_id INTEGER,
                username VARCHAR(255),
                permission VARCHAR(255) NOT NULL,
                resource_type VARCHAR(255),
                resource_id INTEGER,
                granted BOOLEAN NOT NULL,
                reason TEXT,
                ip_address VARCHAR(45),
                user_agent TEXT,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )";
        db->execute(createTableSql);
    }
    
    std::shared_ptr<DatabaseConnection> db;
};

// Test basic audit logging
TEST_F(AuthorizationAuditorTest, BasicLogging) {
    AuthorizationAuditor auditor(db, true, true);
    
    // Create context
    AuthorizationContext context;
    context.user = std::make_shared<UserIdentity>(123, "testuser", "test@example.com");
    context.permission = Permission("posts.create");
    context.resourceType = "posts";
    context.resourceId = 456;
    context.ipAddress = "192.168.1.1";
    context.userAgent = "Mozilla/5.0";
    context.timestamp = Poco::DateTime();
    
    // Create decision
    AuthorizationDecision decision = AuthorizationDecision::allow("User has permission");
    
    // Log the decision
    auditor.log(context, decision);
    
    // Verify entry was logged
    auto results = db->query("SELECT * FROM authorization_audit_log");
    ASSERT_EQ(results.size(), 1);
    
    EXPECT_EQ(results[0].at("user_id").convert<int>(), 123);
    EXPECT_EQ(results[0].at("username").convert<std::string>(), "testuser");
    EXPECT_EQ(results[0].at("permission").convert<std::string>(), "posts.create");
    EXPECT_EQ(results[0].at("resource_type").convert<std::string>(), "posts");
    EXPECT_EQ(results[0].at("resource_id").convert<int>(), 456);
    EXPECT_EQ(results[0].at("granted").convert<bool>(), true);
    EXPECT_EQ(results[0].at("reason").convert<std::string>(), "User has permission");
    EXPECT_EQ(results[0].at("ip_address").convert<std::string>(), "192.168.1.1");
    EXPECT_EQ(results[0].at("user_agent").convert<std::string>(), "Mozilla/5.0");
}

// Test logging when disabled
TEST_F(AuthorizationAuditorTest, LoggingDisabled) {
    AuthorizationAuditor auditor(db, false, true);  // Disabled
    
    AuthorizationContext context;
    context.user = std::make_shared<UserIdentity>(123, "testuser", "test@example.com");
    context.permission = Permission("posts.create");
    context.timestamp = Poco::DateTime();
    
    AuthorizationDecision decision = AuthorizationDecision::allow();
    
    // Log should not write anything
    auditor.log(context, decision);
    
    auto results = db->query("SELECT * FROM authorization_audit_log");
    EXPECT_EQ(results.size(), 0);
}

// Test logging only denials
TEST_F(AuthorizationAuditorTest, LogOnlyDenials) {
    AuthorizationAuditor auditor(db, true, false);  // Log denials only
    
    AuthorizationContext context;
    context.user = std::make_shared<UserIdentity>(123, "testuser", "test@example.com");
    context.permission = Permission("posts.create");
    context.timestamp = Poco::DateTime();
    
    // Log a granted decision - should not be logged
    AuthorizationDecision grantedDecision = AuthorizationDecision::allow();
    auditor.log(context, grantedDecision);
    
    auto results = db->query("SELECT * FROM authorization_audit_log");
    EXPECT_EQ(results.size(), 0);
    
    // Log a denied decision - should be logged
    AuthorizationDecision deniedDecision = AuthorizationDecision::deny("Insufficient permissions");
    auditor.log(context, deniedDecision);
    
    results = db->query("SELECT * FROM authorization_audit_log");
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].at("granted").convert<bool>(), false);
}

// Test setEnabled
TEST_F(AuthorizationAuditorTest, SetEnabled) {
    AuthorizationAuditor auditor(db, true, true);
    
    AuthorizationContext context;
    context.user = std::make_shared<UserIdentity>(123, "testuser", "test@example.com");
    context.permission = Permission("posts.create");
    context.timestamp = Poco::DateTime();
    
    AuthorizationDecision decision = AuthorizationDecision::allow();
    
    // Log with enabled
    auditor.log(context, decision);
    auto results = db->query("SELECT * FROM authorization_audit_log");
    EXPECT_EQ(results.size(), 1);
    
    // Disable and try to log
    auditor.setEnabled(false);
    auditor.log(context, decision);
    
    results = db->query("SELECT * FROM authorization_audit_log");
    EXPECT_EQ(results.size(), 1);  // Still only 1 entry
    
    // Re-enable and log
    auditor.setEnabled(true);
    auditor.log(context, decision);
    
    results = db->query("SELECT * FROM authorization_audit_log");
    EXPECT_EQ(results.size(), 2);  // Now 2 entries
}

// Test setLogGranted
TEST_F(AuthorizationAuditorTest, SetLogGranted) {
    AuthorizationAuditor auditor(db, true, false);  // Start with denials only
    
    AuthorizationContext context;
    context.user = std::make_shared<UserIdentity>(123, "testuser", "test@example.com");
    context.permission = Permission("posts.create");
    context.timestamp = Poco::DateTime();
    
    // Try to log granted - should not be logged
    AuthorizationDecision grantedDecision = AuthorizationDecision::allow();
    auditor.log(context, grantedDecision);
    
    auto results = db->query("SELECT * FROM authorization_audit_log");
    EXPECT_EQ(results.size(), 0);
    
    // Enable logging granted decisions
    auditor.setLogGranted(true);
    auditor.log(context, grantedDecision);
    
    results = db->query("SELECT * FROM authorization_audit_log");
    EXPECT_EQ(results.size(), 1);
}

// Test findByUser
TEST_F(AuthorizationAuditorTest, FindByUser) {
    AuthorizationAuditor auditor(db, true, true);
    
    // Log entries for different users
    AuthorizationContext context1;
    context1.user = std::make_shared<UserIdentity>(123, "user1", "user1@example.com");
    context1.permission = Permission("posts.create");
    context1.timestamp = Poco::DateTime();
    auditor.log(context1, AuthorizationDecision::allow());
    
    AuthorizationContext context2;
    context2.user = std::make_shared<UserIdentity>(124, "user2", "user2@example.com");
    context2.permission = Permission("posts.update");
    context2.timestamp = Poco::DateTime();
    auditor.log(context2, AuthorizationDecision::allow());
    
    AuthorizationContext context3;
    context3.user = std::make_shared<UserIdentity>(123, "user1", "user1@example.com");
    context3.permission = Permission("posts.delete");
    context3.timestamp = Poco::DateTime();
    auditor.log(context3, AuthorizationDecision::deny());
    
    // Query for user 123
    Poco::DateTime from;
    from -= Poco::Timespan(1, 0, 0, 0, 0);  // 1 day ago
    Poco::DateTime to;
    to += Poco::Timespan(1, 0, 0, 0, 0);  // 1 day from now
    
    auto entries = auditor.findByUser(123, from, to);
    
    ASSERT_EQ(entries.size(), 2);
    EXPECT_EQ(entries[0].userId, 123);
    EXPECT_EQ(entries[1].userId, 123);
}

// Test findByPermission
TEST_F(AuthorizationAuditorTest, FindByPermission) {
    AuthorizationAuditor auditor(db, true, true);
    
    // Log entries with different permissions
    AuthorizationContext context1;
    context1.user = std::make_shared<UserIdentity>(123, "user1", "user1@example.com");
    context1.permission = Permission("posts.create");
    context1.timestamp = Poco::DateTime();
    auditor.log(context1, AuthorizationDecision::allow());
    
    AuthorizationContext context2;
    context2.user = std::make_shared<UserIdentity>(124, "user2", "user2@example.com");
    context2.permission = Permission("posts.update");
    context2.timestamp = Poco::DateTime();
    auditor.log(context2, AuthorizationDecision::allow());
    
    AuthorizationContext context3;
    context3.user = std::make_shared<UserIdentity>(125, "user3", "user3@example.com");
    context3.permission = Permission("posts.create");
    context3.timestamp = Poco::DateTime();
    auditor.log(context3, AuthorizationDecision::allow());
    
    // Query for "posts.create" permission
    Poco::DateTime from;
    from -= Poco::Timespan(1, 0, 0, 0, 0);
    Poco::DateTime to;
    to += Poco::Timespan(1, 0, 0, 0, 0);
    
    auto entries = auditor.findByPermission("posts.create", from, to);
    
    ASSERT_EQ(entries.size(), 2);
    EXPECT_EQ(entries[0].permission, "posts.create");
    EXPECT_EQ(entries[1].permission, "posts.create");
}

// Test findDenials
TEST_F(AuthorizationAuditorTest, FindDenials) {
    AuthorizationAuditor auditor(db, true, true);
    
    // Log mix of granted and denied decisions
    AuthorizationContext context1;
    context1.user = std::make_shared<UserIdentity>(123, "user1", "user1@example.com");
    context1.permission = Permission("posts.create");
    context1.timestamp = Poco::DateTime();
    auditor.log(context1, AuthorizationDecision::allow());
    
    AuthorizationContext context2;
    context2.user = std::make_shared<UserIdentity>(124, "user2", "user2@example.com");
    context2.permission = Permission("posts.delete");
    context2.timestamp = Poco::DateTime();
    auditor.log(context2, AuthorizationDecision::deny("Insufficient permissions"));
    
    AuthorizationContext context3;
    context3.user = std::make_shared<UserIdentity>(125, "user3", "user3@example.com");
    context3.permission = Permission("admin.access");
    context3.timestamp = Poco::DateTime();
    auditor.log(context3, AuthorizationDecision::deny("Not an admin"));
    
    // Query for denials
    Poco::DateTime from;
    from -= Poco::Timespan(1, 0, 0, 0, 0);
    Poco::DateTime to;
    to += Poco::Timespan(1, 0, 0, 0, 0);
    
    auto entries = auditor.findDenials(from, to);
    
    ASSERT_EQ(entries.size(), 2);
    EXPECT_FALSE(entries[0].granted);
    EXPECT_FALSE(entries[1].granted);
}

// Test deleteOlderThan
TEST_F(AuthorizationAuditorTest, DeleteOlderThan) {
    AuthorizationAuditor auditor(db, true, true);
    
    // Create old timestamp (2 days ago)
    Poco::DateTime oldTimestamp;
    oldTimestamp -= Poco::Timespan(2, 0, 0, 0, 0);
    
    // Create recent timestamp (now)
    Poco::DateTime recentTimestamp;
    
    // Log old entry
    AuthorizationContext oldContext;
    oldContext.user = std::make_shared<UserIdentity>(123, "user1", "user1@example.com");
    oldContext.permission = Permission("posts.create");
    oldContext.timestamp = oldTimestamp;
    auditor.log(oldContext, AuthorizationDecision::allow());
    
    // Log recent entry
    AuthorizationContext recentContext;
    recentContext.user = std::make_shared<UserIdentity>(124, "user2", "user2@example.com");
    recentContext.permission = Permission("posts.update");
    recentContext.timestamp = recentTimestamp;
    auditor.log(recentContext, AuthorizationDecision::allow());
    
    // Verify both entries exist
    auto results = db->query("SELECT * FROM authorization_audit_log");
    EXPECT_EQ(results.size(), 2);
    
    // Delete entries older than 1 day
    Poco::DateTime cutoff;
    cutoff -= Poco::Timespan(1, 0, 0, 0, 0);
    auditor.deleteOlderThan(cutoff);
    
    // Verify only recent entry remains
    results = db->query("SELECT * FROM authorization_audit_log");
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].at("user_id").convert<int>(), 124);
}

// Test logging without user (null user)
TEST_F(AuthorizationAuditorTest, LoggingWithoutUser) {
    AuthorizationAuditor auditor(db, true, true);
    
    AuthorizationContext context;
    context.user = nullptr;  // No user
    context.permission = Permission("public.access");
    context.timestamp = Poco::DateTime();
    
    AuthorizationDecision decision = AuthorizationDecision::allow();
    
    auditor.log(context, decision);
    
    auto results = db->query("SELECT * FROM authorization_audit_log");
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].at("user_id").convert<int>(), 0);
    EXPECT_EQ(results[0].at("username").convert<std::string>(), "");
}

// Test logging without resource
TEST_F(AuthorizationAuditorTest, LoggingWithoutResource) {
    AuthorizationAuditor auditor(db, true, true);
    
    AuthorizationContext context;
    context.user = std::make_shared<UserIdentity>(123, "testuser", "test@example.com");
    context.permission = Permission("admin.access");
    // No resource type or ID
    context.timestamp = Poco::DateTime();
    
    AuthorizationDecision decision = AuthorizationDecision::allow();
    
    auditor.log(context, decision);
    
    auto results = db->query("SELECT * FROM authorization_audit_log");
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].at("resource_type").convert<std::string>(), "");
    EXPECT_EQ(results[0].at("resource_id").convert<int>(), 0);
}

// Test audit entry completeness
TEST_F(AuthorizationAuditorTest, AuditEntryCompleteness) {
    AuthorizationAuditor auditor(db, true, true);
    
    AuthorizationContext context;
    context.user = std::make_shared<UserIdentity>(123, "testuser", "test@example.com");
    context.permission = Permission("posts.create");
    context.resourceType = "posts";
    context.resourceId = 456;
    context.ipAddress = "192.168.1.100";
    context.userAgent = "TestAgent/1.0";
    context.timestamp = Poco::DateTime();
    
    AuthorizationDecision decision = AuthorizationDecision::deny("Test reason");
    
    auditor.log(context, decision);
    
    // Query using findByUser to test the full round-trip
    Poco::DateTime from;
    from -= Poco::Timespan(1, 0, 0, 0, 0);
    Poco::DateTime to;
    to += Poco::Timespan(1, 0, 0, 0, 0);
    
    auto entries = auditor.findByUser(123, from, to);
    
    ASSERT_EQ(entries.size(), 1);
    
    const auto& entry = entries[0];
    EXPECT_EQ(entry.userId, 123);
    EXPECT_EQ(entry.username, "testuser");
    EXPECT_EQ(entry.permission, "posts.create");
    EXPECT_EQ(entry.resourceType, "posts");
    EXPECT_EQ(entry.resourceId, 456);
    EXPECT_FALSE(entry.granted);
    EXPECT_EQ(entry.reason, "Test reason");
    EXPECT_EQ(entry.ipAddress, "192.168.1.100");
    EXPECT_EQ(entry.userAgent, "TestAgent/1.0");
}
