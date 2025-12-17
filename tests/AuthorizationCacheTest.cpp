#include <gtest/gtest.h>
#include "AuthorizationCache.h"
#include "AuthorizationDecision.h"

/**
 * Test suite for AuthorizationCache structures and basic functionality.
 * 
 * These tests verify:
 * - CacheKey structure and comparison operators
 * - CacheEntry structure
 * - Basic cache operations (put/get)
 */

// Test CacheKey toString method
TEST(AuthorizationCacheTest, CacheKeyToString) {
    CacheKey key;
    key.userId = 123;
    key.permission = "posts.create";
    key.resourceType = "posts";
    key.resourceId = 456;
    
    std::string expected = "123:posts.create:posts:456";
    EXPECT_EQ(key.toString(), expected);
}

// Test CacheKey toString with empty resource
TEST(AuthorizationCacheTest, CacheKeyToStringEmptyResource) {
    CacheKey key;
    key.userId = 123;
    key.permission = "admin.access";
    key.resourceType = "";
    key.resourceId = 0;
    
    std::string expected = "123:admin.access::0";
    EXPECT_EQ(key.toString(), expected);
}

// Test CacheKey equality operator
TEST(AuthorizationCacheTest, CacheKeyEquality) {
    CacheKey key1;
    key1.userId = 123;
    key1.permission = "posts.create";
    key1.resourceType = "posts";
    key1.resourceId = 456;
    
    CacheKey key2;
    key2.userId = 123;
    key2.permission = "posts.create";
    key2.resourceType = "posts";
    key2.resourceId = 456;
    
    EXPECT_TRUE(key1 == key2);
}

// Test CacheKey inequality
TEST(AuthorizationCacheTest, CacheKeyInequality) {
    CacheKey key1;
    key1.userId = 123;
    key1.permission = "posts.create";
    key1.resourceType = "posts";
    key1.resourceId = 456;
    
    CacheKey key2;
    key2.userId = 124;  // Different user
    key2.permission = "posts.create";
    key2.resourceType = "posts";
    key2.resourceId = 456;
    
    EXPECT_FALSE(key1 == key2);
}

// Test CacheKey less-than operator (for std::map)
TEST(AuthorizationCacheTest, CacheKeyLessThan) {
    CacheKey key1;
    key1.userId = 123;
    key1.permission = "posts.create";
    key1.resourceType = "posts";
    key1.resourceId = 456;
    
    CacheKey key2;
    key2.userId = 124;
    key2.permission = "posts.create";
    key2.resourceType = "posts";
    key2.resourceId = 456;
    
    EXPECT_TRUE(key1 < key2);
    EXPECT_FALSE(key2 < key1);
}

// Test CacheKey less-than with different permissions
TEST(AuthorizationCacheTest, CacheKeyLessThanPermission) {
    CacheKey key1;
    key1.userId = 123;
    key1.permission = "posts.create";
    key1.resourceType = "posts";
    key1.resourceId = 456;
    
    CacheKey key2;
    key2.userId = 123;
    key2.permission = "posts.update";
    key2.resourceType = "posts";
    key2.resourceId = 456;
    
    EXPECT_TRUE(key1 < key2);
}

// Test CacheEntry structure
TEST(AuthorizationCacheTest, CacheEntryStructure) {
    CacheEntry entry;
    entry.decision = AuthorizationDecision::allow("Test reason");
    entry.expiresAt = Poco::DateTime();
    
    EXPECT_TRUE(entry.decision.granted);
    EXPECT_EQ(entry.decision.reason, "Test reason");
}

// Test basic cache put and get
TEST(AuthorizationCacheTest, BasicPutAndGet) {
    AuthorizationCache cache(300, 100);
    
    CacheKey key;
    key.userId = 123;
    key.permission = "posts.create";
    key.resourceType = "";
    key.resourceId = 0;
    
    AuthorizationDecision decision = AuthorizationDecision::allow("User has permission");
    
    cache.put(key, decision);
    
    auto retrieved = cache.get(key);
    ASSERT_TRUE(retrieved.has_value());
    EXPECT_TRUE(retrieved->granted);
    EXPECT_EQ(retrieved->reason, "User has permission");
}

// Test cache miss
TEST(AuthorizationCacheTest, CacheMiss) {
    AuthorizationCache cache(300, 100);
    
    CacheKey key;
    key.userId = 999;
    key.permission = "nonexistent.permission";
    key.resourceType = "";
    key.resourceId = 0;
    
    auto retrieved = cache.get(key);
    EXPECT_FALSE(retrieved.has_value());
}

// Test cache size
TEST(AuthorizationCacheTest, CacheSize) {
    AuthorizationCache cache(300, 100);
    
    EXPECT_EQ(cache.size(), 0);
    
    CacheKey key;
    key.userId = 123;
    key.permission = "posts.create";
    key.resourceType = "";
    key.resourceId = 0;
    
    cache.put(key, AuthorizationDecision::allow());
    
    EXPECT_EQ(cache.size(), 1);
}

// Test cache invalidateAll
TEST(AuthorizationCacheTest, InvalidateAll) {
    AuthorizationCache cache(300, 100);
    
    CacheKey key1;
    key1.userId = 123;
    key1.permission = "posts.create";
    key1.resourceType = "";
    key1.resourceId = 0;
    
    CacheKey key2;
    key2.userId = 124;
    key2.permission = "posts.update";
    key2.resourceType = "";
    key2.resourceId = 0;
    
    cache.put(key1, AuthorizationDecision::allow());
    cache.put(key2, AuthorizationDecision::allow());
    
    EXPECT_EQ(cache.size(), 2);
    
    cache.invalidateAll();
    
    EXPECT_EQ(cache.size(), 0);
}

// Test cache invalidateUser
TEST(AuthorizationCacheTest, InvalidateUser) {
    AuthorizationCache cache(300, 100);
    
    CacheKey key1;
    key1.userId = 123;
    key1.permission = "posts.create";
    key1.resourceType = "";
    key1.resourceId = 0;
    
    CacheKey key2;
    key2.userId = 124;
    key2.permission = "posts.update";
    key2.resourceType = "";
    key2.resourceId = 0;
    
    cache.put(key1, AuthorizationDecision::allow());
    cache.put(key2, AuthorizationDecision::allow());
    
    EXPECT_EQ(cache.size(), 2);
    
    cache.invalidateUser(123);
    
    EXPECT_EQ(cache.size(), 1);
    
    auto retrieved1 = cache.get(key1);
    EXPECT_FALSE(retrieved1.has_value());
    
    auto retrieved2 = cache.get(key2);
    EXPECT_TRUE(retrieved2.has_value());
}

// Test cache invalidatePermission
TEST(AuthorizationCacheTest, InvalidatePermission) {
    AuthorizationCache cache(300, 100);
    
    CacheKey key1;
    key1.userId = 123;
    key1.permission = "posts.create";
    key1.resourceType = "";
    key1.resourceId = 0;
    
    CacheKey key2;
    key2.userId = 124;
    key2.permission = "posts.update";
    key2.resourceType = "";
    key2.resourceId = 0;
    
    cache.put(key1, AuthorizationDecision::allow());
    cache.put(key2, AuthorizationDecision::allow());
    
    EXPECT_EQ(cache.size(), 2);
    
    cache.invalidatePermission("posts.create");
    
    EXPECT_EQ(cache.size(), 1);
    
    auto retrieved1 = cache.get(key1);
    EXPECT_FALSE(retrieved1.has_value());
    
    auto retrieved2 = cache.get(key2);
    EXPECT_TRUE(retrieved2.has_value());
}

// Test cache invalidateResource
TEST(AuthorizationCacheTest, InvalidateResource) {
    AuthorizationCache cache(300, 100);
    
    CacheKey key1;
    key1.userId = 123;
    key1.permission = "posts.update";
    key1.resourceType = "posts";
    key1.resourceId = 456;
    
    CacheKey key2;
    key2.userId = 124;
    key2.permission = "posts.update";
    key2.resourceType = "posts";
    key2.resourceId = 789;
    
    cache.put(key1, AuthorizationDecision::allow());
    cache.put(key2, AuthorizationDecision::allow());
    
    EXPECT_EQ(cache.size(), 2);
    
    cache.invalidateResource("posts", 456);
    
    EXPECT_EQ(cache.size(), 1);
    
    auto retrieved1 = cache.get(key1);
    EXPECT_FALSE(retrieved1.has_value());
    
    auto retrieved2 = cache.get(key2);
    EXPECT_TRUE(retrieved2.has_value());
}

// Test cache hit rate
TEST(AuthorizationCacheTest, HitRate) {
    AuthorizationCache cache(300, 100);
    
    CacheKey key;
    key.userId = 123;
    key.permission = "posts.create";
    key.resourceType = "";
    key.resourceId = 0;
    
    // Initial hit rate should be 0
    EXPECT_EQ(cache.hitRate(), 0.0);
    
    // Put a value
    cache.put(key, AuthorizationDecision::allow());
    
    // One hit
    cache.get(key);
    EXPECT_GT(cache.hitRate(), 0.0);
    
    // One miss
    CacheKey missingKey;
    missingKey.userId = 999;
    missingKey.permission = "nonexistent";
    missingKey.resourceType = "";
    missingKey.resourceId = 0;
    cache.get(missingKey);
    
    // Hit rate should be 0.5 (1 hit, 1 miss)
    EXPECT_DOUBLE_EQ(cache.hitRate(), 0.5);
}

// Test cache TTL expiration
TEST(AuthorizationCacheTest, TTLExpiration) {
    // Create cache with 1 second TTL
    AuthorizationCache cache(1, 100);
    
    CacheKey key;
    key.userId = 123;
    key.permission = "posts.create";
    key.resourceType = "";
    key.resourceId = 0;
    
    // Put a value in cache
    AuthorizationDecision decision = AuthorizationDecision::allow("User has permission");
    cache.put(key, decision);
    
    // Verify entry exists
    EXPECT_EQ(cache.size(), 1);
    auto retrieved = cache.get(key);
    ASSERT_TRUE(retrieved.has_value());
    EXPECT_TRUE(retrieved->granted);
    
    // Wait for TTL to expire (1 second + small buffer)
    Poco::Thread::sleep(1100);
    
    // Entry should be automatically removed on get() due to expiration
    auto expiredRetrieved = cache.get(key);
    EXPECT_FALSE(expiredRetrieved.has_value());
    
    // Cache should be empty after expired entry is removed
    EXPECT_EQ(cache.size(), 0);
}

// Test removeExpired method
TEST(AuthorizationCacheTest, RemoveExpiredMethod) {
    // Create cache with 1 second TTL
    AuthorizationCache cache(1, 100);
    
    CacheKey key1;
    key1.userId = 123;
    key1.permission = "posts.create";
    key1.resourceType = "";
    key1.resourceId = 0;
    
    CacheKey key2;
    key2.userId = 124;
    key2.permission = "posts.update";
    key2.resourceType = "";
    key2.resourceId = 0;
    
    // Put two values in cache
    cache.put(key1, AuthorizationDecision::allow());
    cache.put(key2, AuthorizationDecision::allow());
    
    EXPECT_EQ(cache.size(), 2);
    
    // Wait for TTL to expire
    Poco::Thread::sleep(1100);
    
    // Explicitly remove expired entries
    cache.removeExpired();
    
    // Both entries should be removed
    EXPECT_EQ(cache.size(), 0);
}

// Test mixed expired and non-expired entries
TEST(AuthorizationCacheTest, MixedExpiredEntries) {
    // Create cache with 2 second TTL
    AuthorizationCache cache(2, 100);
    
    CacheKey key1;
    key1.userId = 123;
    key1.permission = "posts.create";
    key1.resourceType = "";
    key1.resourceId = 0;
    
    // Put first entry
    cache.put(key1, AuthorizationDecision::allow());
    
    // Wait 1 second
    Poco::Thread::sleep(1000);
    
    CacheKey key2;
    key2.userId = 124;
    key2.permission = "posts.update";
    key2.resourceType = "";
    key2.resourceId = 0;
    
    // Put second entry (1 second after first)
    cache.put(key2, AuthorizationDecision::allow());
    
    EXPECT_EQ(cache.size(), 2);
    
    // Wait another 1.2 seconds (total 2.2 seconds from first entry, 1.2 from second)
    Poco::Thread::sleep(1200);
    
    // Remove expired entries - first should be expired, second should not
    cache.removeExpired();
    
    // Only second entry should remain
    EXPECT_EQ(cache.size(), 1);
    
    auto retrieved1 = cache.get(key1);
    EXPECT_FALSE(retrieved1.has_value());
    
    auto retrieved2 = cache.get(key2);
    EXPECT_TRUE(retrieved2.has_value());
}
