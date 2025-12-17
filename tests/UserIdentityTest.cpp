#include <gtest/gtest.h>
#include "UserIdentity.h"
#include <Poco/DateTime.h>
#include <Poco/DateTimeParser.h>
#include <Poco/DateTimeFormat.h>

// Test fixture for UserIdentity tests
class UserIdentityTest : public ::testing::Test {
protected:
    // Helper to create a test identity
    UserIdentity createTestIdentity() {
        return UserIdentity(1, "testuser", "test@example.com");
    }
};

// Unit test: Constructor initializes basic fields
TEST_F(UserIdentityTest, ConstructorInitializesBasicFields) {
    UserIdentity identity(42, "john_doe", "john@example.com");
    
    EXPECT_EQ(identity.getId(), 42);
    EXPECT_EQ(identity.getUsername(), "john_doe");
    EXPECT_EQ(identity.getEmail(), "john@example.com");
}

// Unit test: Constructor initializes status flags to defaults
// Requirements: 1.5 - Account state initialization
TEST_F(UserIdentityTest, ConstructorInitializesStatusFlagsToDefaults) {
    UserIdentity identity(1, "testuser", "test@example.com");
    
    // Default values: active=true, locked=false, disabled=false
    EXPECT_TRUE(identity.isActive());
    EXPECT_FALSE(identity.isLocked());
    EXPECT_FALSE(identity.isDisabled());
}

// Unit test: Active flag can be set and retrieved
TEST_F(UserIdentityTest, ActiveFlagCanBeSetAndRetrieved) {
    UserIdentity identity = createTestIdentity();
    
    identity.setActive(false);
    EXPECT_FALSE(identity.isActive());
    
    identity.setActive(true);
    EXPECT_TRUE(identity.isActive());
}

// Unit test: Locked flag can be set and retrieved
TEST_F(UserIdentityTest, LockedFlagCanBeSetAndRetrieved) {
    UserIdentity identity = createTestIdentity();
    
    identity.setLocked(true);
    EXPECT_TRUE(identity.isLocked());
    
    identity.setLocked(false);
    EXPECT_FALSE(identity.isLocked());
}

// Unit test: Disabled flag can be set and retrieved
TEST_F(UserIdentityTest, DisabledFlagCanBeSetAndRetrieved) {
    UserIdentity identity = createTestIdentity();
    
    identity.setDisabled(true);
    EXPECT_TRUE(identity.isDisabled());
    
    identity.setDisabled(false);
    EXPECT_FALSE(identity.isDisabled());
}

// Unit test: LockedUntil timestamp can be set and retrieved
TEST_F(UserIdentityTest, LockedUntilTimestampCanBeSetAndRetrieved) {
    UserIdentity identity = createTestIdentity();
    
    Poco::DateTime lockTime(2024, 12, 31, 23, 59, 59);
    identity.setLockedUntil(lockTime);
    
    Poco::DateTime retrieved = identity.getLockedUntil();
    EXPECT_EQ(retrieved.year(), 2024);
    EXPECT_EQ(retrieved.month(), 12);
    EXPECT_EQ(retrieved.day(), 31);
    EXPECT_EQ(retrieved.hour(), 23);
    EXPECT_EQ(retrieved.minute(), 59);
    EXPECT_EQ(retrieved.second(), 59);
}

// Unit test: Serialize creates valid JSON string
TEST_F(UserIdentityTest, SerializeCreatesValidJsonString) {
    UserIdentity identity(123, "alice", "alice@example.com");
    identity.setActive(true);
    identity.setLocked(false);
    identity.setDisabled(false);
    
    std::string serialized = identity.serialize();
    
    // Should contain JSON structure
    EXPECT_NE(serialized.find("\"id\""), std::string::npos);
    EXPECT_NE(serialized.find("\"username\""), std::string::npos);
    EXPECT_NE(serialized.find("\"email\""), std::string::npos);
    EXPECT_NE(serialized.find("\"active\""), std::string::npos);
    EXPECT_NE(serialized.find("\"locked\""), std::string::npos);
    EXPECT_NE(serialized.find("\"disabled\""), std::string::npos);
}

// Unit test: Serialize includes all identity attributes
TEST_F(UserIdentityTest, SerializeIncludesAllIdentityAttributes) {
    UserIdentity identity(456, "bob", "bob@example.com");
    identity.setActive(false);
    identity.setLocked(true);
    identity.setDisabled(false);
    
    std::string serialized = identity.serialize();
    
    // Check that values are present
    EXPECT_NE(serialized.find("456"), std::string::npos);
    EXPECT_NE(serialized.find("bob"), std::string::npos);
    EXPECT_NE(serialized.find("bob@example.com"), std::string::npos);
}

// Unit test: Serialize includes lockedUntil timestamp when set
TEST_F(UserIdentityTest, SerializeIncludesLockedUntilWhenSet) {
    UserIdentity identity = createTestIdentity();
    Poco::DateTime lockTime(2025, 1, 15, 10, 30, 0);
    identity.setLockedUntil(lockTime);
    
    std::string serialized = identity.serialize();
    
    // Should contain the timestamp in some form
    EXPECT_NE(serialized.find("lockedUntil"), std::string::npos);
    EXPECT_NE(serialized.find("2025"), std::string::npos);
}

// Unit test: Deserialize reconstructs identity from JSON
TEST_F(UserIdentityTest, DeserializeReconstructsIdentityFromJson) {
    UserIdentity original(789, "charlie", "charlie@example.com");
    original.setActive(true);
    original.setLocked(false);
    original.setDisabled(true);
    
    std::string serialized = original.serialize();
    UserIdentity deserialized = UserIdentity::deserialize(serialized);
    
    EXPECT_EQ(deserialized.getId(), 789);
    EXPECT_EQ(deserialized.getUsername(), "charlie");
    EXPECT_EQ(deserialized.getEmail(), "charlie@example.com");
    EXPECT_EQ(deserialized.isActive(), true);
    EXPECT_EQ(deserialized.isLocked(), false);
    EXPECT_EQ(deserialized.isDisabled(), true);
}

// Unit test: Serialize-deserialize round trip preserves all data
TEST_F(UserIdentityTest, SerializeDeserializeRoundTripPreservesAllData) {
    UserIdentity original(999, "dave", "dave@example.com");
    original.setActive(false);
    original.setLocked(true);
    original.setDisabled(false);
    Poco::DateTime lockTime(2025, 6, 1, 12, 0, 0);
    original.setLockedUntil(lockTime);
    
    std::string serialized = original.serialize();
    UserIdentity deserialized = UserIdentity::deserialize(serialized);
    
    // Verify all fields match
    EXPECT_EQ(deserialized.getId(), original.getId());
    EXPECT_EQ(deserialized.getUsername(), original.getUsername());
    EXPECT_EQ(deserialized.getEmail(), original.getEmail());
    EXPECT_EQ(deserialized.isActive(), original.isActive());
    EXPECT_EQ(deserialized.isLocked(), original.isLocked());
    EXPECT_EQ(deserialized.isDisabled(), original.isDisabled());
    
    // Verify timestamp (compare components due to potential precision differences)
    Poco::DateTime deserializedLockTime = deserialized.getLockedUntil();
    EXPECT_EQ(deserializedLockTime.year(), lockTime.year());
    EXPECT_EQ(deserializedLockTime.month(), lockTime.month());
    EXPECT_EQ(deserializedLockTime.day(), lockTime.day());
    EXPECT_EQ(deserializedLockTime.hour(), lockTime.hour());
    EXPECT_EQ(deserializedLockTime.minute(), lockTime.minute());
}

// Unit test: Deserialize handles empty lockedUntil
TEST_F(UserIdentityTest, DeserializeHandlesEmptyLockedUntil) {
    UserIdentity original = createTestIdentity();
    // Don't set lockedUntil, leave it as default
    
    std::string serialized = original.serialize();
    UserIdentity deserialized = UserIdentity::deserialize(serialized);
    
    // Should not throw and should have default DateTime
    EXPECT_EQ(deserialized.getId(), original.getId());
    EXPECT_EQ(deserialized.getUsername(), original.getUsername());
}

// Unit test: Multiple status flags can be set independently
TEST_F(UserIdentityTest, MultipleStatusFlagsCanBeSetIndependently) {
    UserIdentity identity = createTestIdentity();
    
    // Set different combinations
    identity.setActive(false);
    identity.setLocked(true);
    identity.setDisabled(true);
    
    EXPECT_FALSE(identity.isActive());
    EXPECT_TRUE(identity.isLocked());
    EXPECT_TRUE(identity.isDisabled());
    
    // Change one flag
    identity.setLocked(false);
    
    EXPECT_FALSE(identity.isActive());
    EXPECT_FALSE(identity.isLocked());
    EXPECT_TRUE(identity.isDisabled());
}

// Unit test: Username with special characters
TEST_F(UserIdentityTest, UsernameWithSpecialCharacters) {
    UserIdentity identity(1, "user_name-123", "user@example.com");
    
    EXPECT_EQ(identity.getUsername(), "user_name-123");
    
    std::string serialized = identity.serialize();
    UserIdentity deserialized = UserIdentity::deserialize(serialized);
    
    EXPECT_EQ(deserialized.getUsername(), "user_name-123");
}

// Unit test: Email with various formats
TEST_F(UserIdentityTest, EmailWithVariousFormats) {
    UserIdentity identity(1, "testuser", "test.user+tag@sub.example.com");
    
    EXPECT_EQ(identity.getEmail(), "test.user+tag@sub.example.com");
    
    std::string serialized = identity.serialize();
    UserIdentity deserialized = UserIdentity::deserialize(serialized);
    
    EXPECT_EQ(deserialized.getEmail(), "test.user+tag@sub.example.com");
}

// Unit test: Large user ID values
TEST_F(UserIdentityTest, LargeUserIdValues) {
    UserIdentity identity(2147483647, "maxuser", "max@example.com");
    
    EXPECT_EQ(identity.getId(), 2147483647);
    
    std::string serialized = identity.serialize();
    UserIdentity deserialized = UserIdentity::deserialize(serialized);
    
    EXPECT_EQ(deserialized.getId(), 2147483647);
}
