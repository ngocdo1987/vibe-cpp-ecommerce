#include <gtest/gtest.h>
#include "../src/PermissionRepository.h"
#include "../src/PolicyEngine.h"
#include "../src/AuthorizationCache.h"
#include "../src/AuthorizationAuditor.h"
#include "../src/AuthorizationEngine.h"
#include "../src/DatabaseConnection.h"
#include "../src/Permission.h"
#include "../src/Role.h"
#include "../src/UserIdentity.h"
#include <memory>
#include <filesystem>
#include <chrono>
#include <vector>
#include <thread>
#include <future>
#include <numeric>
#include <algorithm>
#include <Poco/DateTime.h>

using namespace PocoWebFramework;

/**
 * Performance Test Suite for Authorization System
 * 
 * These tests measure:
 * - Authorization check latency with and without caching
 * - Cache hit rate under various workloads
 * - Policy evaluation overhead
 * - Concurrent authorization checks
 * 
 * Requirements: 8.1, 8.2
 */

// Helper function to measure execution time in microseconds
template<typename Func>
long long measureExecutionTime(Func func) {
    auto start = std::chrono::high_resolution_clock::now();
    func();
    auto end = std::chrono::high_resolution_clock::now();
    return std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
}

// Helper function to calculate statistics
struct PerformanceStats {
    double mean;
    double median;
    double min;
    double max;
    double p95;  // 95th percentile
    double p99;  // 99th percentile
    
    static PerformanceStats calculate(std::vector<long long>& times) {
        PerformanceStats stats;
        if (times.empty()) {
            return stats;
        }
        
        std::sort(times.begin(), times.end());
        
        stats.min = times.front();
        stats.max = times.back();
        stats.mean = std::accumulate(times.begin(), times.end(), 0.0) / times.size();
        stats.median = times[times.size() / 2];
        stats.p95 = times[static_cast<size_t>(times.size() * 0.95)];
        stats.p99 = times[static_cast<size_t>(times.size() * 0.99)];
        
        return stats;
    }
};

// Test fixture for authorization performance tests
class AuthorizationPerformanceTest : public ::testing::Test {
protected:
    std::shared_ptr<DatabaseConnection> db;
    std::shared_ptr<PermissionRepository> permRepo;
    std::shared_ptr<PolicyEngine> policyEngine;
    std::shared_ptr<AuthorizationCache> cache;
    std::shared_ptr<AuthorizationAuditor> auditor;
    std::shared_ptr<AuthorizationEngine> authzEngine;
    std::shared_ptr<AuthorizationEngine> authzEngineNoCache;
    std::string testDbPath;
    
    void SetUp() override {
        // Create test database
        testDbPath = "test_authz_perf_" + std::to_string(std::time(nullptr)) + ".db";
        db = std::make_shared<DatabaseConnection>("SQLite", testDbPath);
        
        // Create authorization tables
        createAuthorizationTables();
        
        // Initialize components
        permRepo = std::make_shared<PermissionRepository>(db);
        policyEngine = std::make_shared<PolicyEngine>();
        cache = std::make_shared<AuthorizationCache>(300, 10000);
        auditor = std::make_shared<AuthorizationAuditor>(db, false, false);  // Disabled for performance
        
        // Create engine with caching
        authzEngine = std::make_shared<AuthorizationEngine>(
            permRepo, policyEngine, cache, auditor
        );
        
        // Create engine without caching for comparison
        auto noCache = std::make_shared<AuthorizationCache>(0, 0);  // TTL=0 disables caching
        authzEngineNoCache = std::make_shared<AuthorizationEngine>(
            permRepo, policyEngine, noCache, auditor
        );
        
        // Set up test data
        setupTestData();
    }
    
    void TearDown() override {
        // Clean up test database
        if (std::filesystem::exists(testDbPath)) {
            std::filesystem::remove(testDbPath);
        }
    }
    
    void createAuthorizationTables() {
        db->execute(R"(
            CREATE TABLE roles (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name VARCHAR(255) UNIQUE NOT NULL,
                description TEXT,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                updated_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )");
        
        db->execute(R"(
            CREATE TABLE permissions (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name VARCHAR(255) UNIQUE NOT NULL,
                description TEXT,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        )");
        
        db->execute(R"(
            CREATE TABLE role_permissions (
                role_id INTEGER NOT NULL,
                permission_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (role_id, permission_id),
                FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE,
                FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
            )
        )");
        
        db->execute(R"(
            CREATE TABLE user_roles (
                user_id INTEGER NOT NULL,
                role_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (user_id, role_id),
                FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE
            )
        )");
        
        db->execute(R"(
            CREATE TABLE user_permissions (
                user_id INTEGER NOT NULL,
                permission_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (user_id, permission_id),
                FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE
            )
        )");
        
        db->execute(R"(
            CREATE TABLE resource_ownership (
                resource_type VARCHAR(255) NOT NULL,
                resource_id INTEGER NOT NULL,
                owner_id INTEGER NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                PRIMARY KEY (resource_type, resource_id)
            )
        )");
        
        db->execute(R"(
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
        )");
    }
    
    void setupTestData() {
        // Create roles with permissions
        auto editorRole = permRepo->createRole("editor", "Content editor");
        auto adminRole = permRepo->createRole("admin", "Administrator");
        auto viewerRole = permRepo->createRole("viewer", "Viewer");
        
        // Add permissions to roles
        permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.create"));
        permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.update"));
        permRepo->addPermissionToRole(editorRole->getId(), Permission("posts.read"));
        
        permRepo->addPermissionToRole(adminRole->getId(), Permission("admin.access"));
        permRepo->addPermissionToRole(adminRole->getId(), Permission("users.manage"));
        permRepo->addPermissionToRole(adminRole->getId(), Permission("posts.delete"));
        
        permRepo->addPermissionToRole(viewerRole->getId(), Permission("posts.read"));
        
        // Assign roles to test users
        for (int userId = 1; userId <= 100; userId++) {
            if (userId % 3 == 0) {
                permRepo->assignRoleToUser(userId, adminRole->getId());
            } else if (userId % 3 == 1) {
                permRepo->assignRoleToUser(userId, editorRole->getId());
            } else {
                permRepo->assignRoleToUser(userId, viewerRole->getId());
            }
        }
        
        // Set up some resource ownership
        for (int resourceId = 1; resourceId <= 50; resourceId++) {
            permRepo->setResourceOwner("posts", resourceId, resourceId % 100 + 1);
        }
    }
};

/**
 * Performance Test: Authorization check latency with caching
 * 
 * This test measures the latency of authorization checks with caching enabled.
 * It performs multiple authorization checks and calculates statistics.
 * 
 * Expected: Cached checks should be significantly faster than uncached checks.
 * 
 * Requirements: 8.1, 8.2
 */
TEST_F(AuthorizationPerformanceTest, AuthorizationCheckLatencyWithCaching) {
    const int numIterations = 1000;
    std::vector<long long> cachedTimes;
    std::vector<long long> uncachedTimes;
    
    int userId = 1;
    std::string permission = "posts.create";
    
    // Measure uncached authorization checks
    std::cout << "\n=== Measuring uncached authorization checks ===" << std::endl;
    for (int i = 0; i < numIterations; i++) {
        long long time = measureExecutionTime([&]() {
            authzEngineNoCache->can(userId, permission);
        });
        uncachedTimes.push_back(time);
    }
    
    // Measure cached authorization checks (first call populates cache, rest use cache)
    std::cout << "=== Measuring cached authorization checks ===" << std::endl;
    authzEngine->can(userId, permission);  // Warm up cache
    
    for (int i = 0; i < numIterations; i++) {
        long long time = measureExecutionTime([&]() {
            authzEngine->can(userId, permission);
        });
        cachedTimes.push_back(time);
    }
    
    // Calculate statistics
    auto uncachedStats = PerformanceStats::calculate(uncachedTimes);
    auto cachedStats = PerformanceStats::calculate(cachedTimes);
    
    // Print results
    std::cout << "\nUncached Authorization Checks:" << std::endl;
    std::cout << "  Mean:   " << uncachedStats.mean << " μs" << std::endl;
    std::cout << "  Median: " << uncachedStats.median << " μs" << std::endl;
    std::cout << "  Min:    " << uncachedStats.min << " μs" << std::endl;
    std::cout << "  Max:    " << uncachedStats.max << " μs" << std::endl;
    std::cout << "  P95:    " << uncachedStats.p95 << " μs" << std::endl;
    std::cout << "  P99:    " << uncachedStats.p99 << " μs" << std::endl;
    
    std::cout << "\nCached Authorization Checks:" << std::endl;
    std::cout << "  Mean:   " << cachedStats.mean << " μs" << std::endl;
    std::cout << "  Median: " << cachedStats.median << " μs" << std::endl;
    std::cout << "  Min:    " << cachedStats.min << " μs" << std::endl;
    std::cout << "  Max:    " << cachedStats.max << " μs" << std::endl;
    std::cout << "  P95:    " << cachedStats.p95 << " μs" << std::endl;
    std::cout << "  P99:    " << cachedStats.p99 << " μs" << std::endl;
    
    double speedup = uncachedStats.mean / cachedStats.mean;
    std::cout << "\nSpeedup: " << speedup << "x" << std::endl;
    
    // Verify caching provides performance benefit
    EXPECT_LT(cachedStats.mean, uncachedStats.mean);
    EXPECT_GT(speedup, 1.5);  // Expect at least 1.5x speedup
}

/**
 * Performance Test: Cache hit rate under various workloads
 * 
 * This test measures cache hit rate under different access patterns:
 * - Uniform access (all users/permissions equally likely)
 * - Skewed access (some users/permissions more common)
 * - Sequential access (predictable pattern)
 * 
 * Requirements: 8.1, 8.2
 */
TEST_F(AuthorizationPerformanceTest, CacheHitRateUnderVariousWorkloads) {
    const int numRequests = 1000;
    
    // Test 1: Uniform access pattern
    std::cout << "\n=== Testing uniform access pattern ===" << std::endl;
    cache->invalidateAll();
    
    for (int i = 0; i < numRequests; i++) {
        int userId = (i % 100) + 1;
        std::string permission = (i % 2 == 0) ? "posts.create" : "posts.read";
        authzEngine->can(userId, permission);
    }
    
    double uniformHitRate = cache->hitRate();
    std::cout << "Uniform access hit rate: " << (uniformHitRate * 100) << "%" << std::endl;
    std::cout << "Cache size: " << cache->size() << std::endl;
    
    // Test 2: Skewed access pattern (80/20 rule - 20% of users generate 80% of requests)
    std::cout << "\n=== Testing skewed access pattern (80/20) ===" << std::endl;
    cache->invalidateAll();
    
    for (int i = 0; i < numRequests; i++) {
        int userId;
        if (i % 5 < 4) {  // 80% of requests
            userId = (i % 20) + 1;  // From first 20 users
        } else {  // 20% of requests
            userId = (i % 80) + 21;  // From remaining 80 users
        }
        std::string permission = "posts.create";
        authzEngine->can(userId, permission);
    }
    
    double skewedHitRate = cache->hitRate();
    std::cout << "Skewed access hit rate: " << (skewedHitRate * 100) << "%" << std::endl;
    std::cout << "Cache size: " << cache->size() << std::endl;
    
    // Test 3: Sequential access pattern
    std::cout << "\n=== Testing sequential access pattern ===" << std::endl;
    cache->invalidateAll();
    
    for (int i = 0; i < numRequests; i++) {
        int userId = (i / 10) + 1;  // Each user gets 10 consecutive requests
        std::string permission = "posts.read";
        authzEngine->can(userId, permission);
    }
    
    double sequentialHitRate = cache->hitRate();
    std::cout << "Sequential access hit rate: " << (sequentialHitRate * 100) << "%" << std::endl;
    std::cout << "Cache size: " << cache->size() << std::endl;
    
    // Verify hit rates are reasonable
    EXPECT_GT(uniformHitRate, 0.5);  // Should have decent hit rate with repeated access
    EXPECT_GT(skewedHitRate, uniformHitRate);  // Skewed should have higher hit rate
    EXPECT_GT(sequentialHitRate, 0.8);  // Sequential should have very high hit rate
}

/**
 * Performance Test: Policy evaluation overhead
 * 
 * This test measures the overhead of policy evaluation compared to
 * simple permission checks.
 * 
 * Requirements: 8.1, 8.2
 */
TEST_F(AuthorizationPerformanceTest, PolicyEvaluationOverhead) {
    const int numIterations = 1000;
    
    // Register test policies
    policyEngine->registerPolicy("simple_policy", [](const AuthorizationContext& ctx) {
        return true;  // Simple policy
    });
    
    policyEngine->registerPolicy("complex_policy", [](const AuthorizationContext& ctx) {
        // Simulate complex policy with some computation
        int sum = 0;
        for (int i = 0; i < 100; i++) {
            sum += i;
        }
        return sum > 0;
    });
    
    int userId = 1;
    auto user = std::make_shared<UserIdentity>(userId, "testuser", "test@example.com");
    
    // Measure simple permission check (no policy)
    std::vector<long long> simpleCheckTimes;
    std::cout << "\n=== Measuring simple permission checks ===" << std::endl;
    
    for (int i = 0; i < numIterations; i++) {
        long long time = measureExecutionTime([&]() {
            authzEngineNoCache->can(userId, "posts.create");
        });
        simpleCheckTimes.push_back(time);
    }
    
    // Measure permission check with simple policy
    std::vector<long long> simplePolicyTimes;
    std::cout << "=== Measuring checks with simple policy ===" << std::endl;
    
    for (int i = 0; i < numIterations; i++) {
        AuthorizationContext ctx;
        ctx.user = user;
        ctx.permission = Permission("posts.create");
        ctx.timestamp = Poco::DateTime();
        
        long long time = measureExecutionTime([&]() {
            policyEngine->evaluatePolicy("simple_policy", ctx);
        });
        simplePolicyTimes.push_back(time);
    }
    
    // Measure permission check with complex policy
    std::vector<long long> complexPolicyTimes;
    std::cout << "=== Measuring checks with complex policy ===" << std::endl;
    
    for (int i = 0; i < numIterations; i++) {
        AuthorizationContext ctx;
        ctx.user = user;
        ctx.permission = Permission("posts.create");
        ctx.timestamp = Poco::DateTime();
        
        long long time = measureExecutionTime([&]() {
            policyEngine->evaluatePolicy("complex_policy", ctx);
        });
        complexPolicyTimes.push_back(time);
    }
    
    // Calculate statistics
    auto simpleCheckStats = PerformanceStats::calculate(simpleCheckTimes);
    auto simplePolicyStats = PerformanceStats::calculate(simplePolicyTimes);
    auto complexPolicyStats = PerformanceStats::calculate(complexPolicyTimes);
    
    // Print results
    std::cout << "\nSimple Permission Check:" << std::endl;
    std::cout << "  Mean: " << simpleCheckStats.mean << " μs" << std::endl;
    
    std::cout << "\nSimple Policy Evaluation:" << std::endl;
    std::cout << "  Mean: " << simplePolicyStats.mean << " μs" << std::endl;
    std::cout << "  Overhead: " << (simplePolicyStats.mean - simpleCheckStats.mean) << " μs" << std::endl;
    
    std::cout << "\nComplex Policy Evaluation:" << std::endl;
    std::cout << "  Mean: " << complexPolicyStats.mean << " μs" << std::endl;
    std::cout << "  Overhead: " << (complexPolicyStats.mean - simpleCheckStats.mean) << " μs" << std::endl;
    
    // Verify policy overhead is measurable but reasonable
    EXPECT_GT(complexPolicyStats.mean, simplePolicyStats.mean);
}

/**
 * Performance Test: Concurrent authorization checks
 * 
 * This test measures the performance of authorization checks under
 * concurrent load from multiple threads.
 * 
 * Requirements: 8.1, 8.2
 */
TEST_F(AuthorizationPerformanceTest, ConcurrentAuthorizationChecks) {
    const int numThreads = 10;
    const int checksPerThread = 100;
    
    std::cout << "\n=== Testing concurrent authorization checks ===" << std::endl;
    std::cout << "Threads: " << numThreads << std::endl;
    std::cout << "Checks per thread: " << checksPerThread << std::endl;
    
    // Measure concurrent checks with caching
    auto startCached = std::chrono::high_resolution_clock::now();
    
    std::vector<std::future<void>> futures;
    for (int t = 0; t < numThreads; t++) {
        futures.push_back(std::async(std::launch::async, [this, t, checksPerThread]() {
            for (int i = 0; i < checksPerThread; i++) {
                int userId = (t * checksPerThread + i) % 100 + 1;
                std::string permission = (i % 2 == 0) ? "posts.create" : "posts.read";
                authzEngine->can(userId, permission);
            }
        }));
    }
    
    // Wait for all threads to complete
    for (auto& future : futures) {
        future.get();
    }
    
    auto endCached = std::chrono::high_resolution_clock::now();
    long long cachedDuration = std::chrono::duration_cast<std::chrono::milliseconds>(
        endCached - startCached).count();
    
    double cachedThroughput = (numThreads * checksPerThread * 1000.0) / cachedDuration;
    
    std::cout << "\nWith Caching:" << std::endl;
    std::cout << "  Total time: " << cachedDuration << " ms" << std::endl;
    std::cout << "  Throughput: " << cachedThroughput << " checks/sec" << std::endl;
    std::cout << "  Cache hit rate: " << (cache->hitRate() * 100) << "%" << std::endl;
    
    // Measure concurrent checks without caching
    cache->invalidateAll();
    auto startUncached = std::chrono::high_resolution_clock::now();
    
    futures.clear();
    for (int t = 0; t < numThreads; t++) {
        futures.push_back(std::async(std::launch::async, [this, t, checksPerThread]() {
            for (int i = 0; i < checksPerThread; i++) {
                int userId = (t * checksPerThread + i) % 100 + 1;
                std::string permission = (i % 2 == 0) ? "posts.create" : "posts.read";
                authzEngineNoCache->can(userId, permission);
            }
        }));
    }
    
    // Wait for all threads to complete
    for (auto& future : futures) {
        future.get();
    }
    
    auto endUncached = std::chrono::high_resolution_clock::now();
    long long uncachedDuration = std::chrono::duration_cast<std::chrono::milliseconds>(
        endUncached - startUncached).count();
    
    double uncachedThroughput = (numThreads * checksPerThread * 1000.0) / uncachedDuration;
    
    std::cout << "\nWithout Caching:" << std::endl;
    std::cout << "  Total time: " << uncachedDuration << " ms" << std::endl;
    std::cout << "  Throughput: " << uncachedThroughput << " checks/sec" << std::endl;
    
    std::cout << "\nPerformance Improvement:" << std::endl;
    std::cout << "  Speedup: " << (static_cast<double>(uncachedDuration) / cachedDuration) << "x" << std::endl;
    std::cout << "  Throughput increase: " << ((cachedThroughput / uncachedThroughput - 1) * 100) << "%" << std::endl;
    
    // Verify concurrent access works correctly
    EXPECT_GT(cachedThroughput, 0);
    EXPECT_GT(uncachedThroughput, 0);
    EXPECT_GT(cachedThroughput, uncachedThroughput);
}

/**
 * Performance Test: Cache invalidation impact
 * 
 * This test measures the performance impact of cache invalidation
 * operations on authorization checks.
 * 
 * Requirements: 8.1, 8.2
 */
TEST_F(AuthorizationPerformanceTest, CacheInvalidationImpact) {
    const int numIterations = 100;
    std::vector<long long> beforeInvalidationTimes;
    std::vector<long long> afterInvalidationTimes;
    
    int userId = 1;
    std::string permission = "posts.create";
    
    // Warm up cache
    authzEngine->can(userId, permission);
    
    // Measure checks with warm cache
    std::cout << "\n=== Measuring checks with warm cache ===" << std::endl;
    for (int i = 0; i < numIterations; i++) {
        long long time = measureExecutionTime([&]() {
            authzEngine->can(userId, permission);
        });
        beforeInvalidationTimes.push_back(time);
    }
    
    // Invalidate cache and measure cold cache performance
    std::cout << "=== Measuring checks after cache invalidation ===" << std::endl;
    for (int i = 0; i < numIterations; i++) {
        cache->invalidateUser(userId);  // Invalidate before each check
        long long time = measureExecutionTime([&]() {
            authzEngine->can(userId, permission);
        });
        afterInvalidationTimes.push_back(time);
    }
    
    // Calculate statistics
    auto beforeStats = PerformanceStats::calculate(beforeInvalidationTimes);
    auto afterStats = PerformanceStats::calculate(afterInvalidationTimes);
    
    // Print results
    std::cout << "\nWith Warm Cache:" << std::endl;
    std::cout << "  Mean: " << beforeStats.mean << " μs" << std::endl;
    
    std::cout << "\nAfter Invalidation (Cold Cache):" << std::endl;
    std::cout << "  Mean: " << afterStats.mean << " μs" << std::endl;
    
    std::cout << "\nPerformance Impact:" << std::endl;
    std::cout << "  Slowdown: " << (afterStats.mean / beforeStats.mean) << "x" << std::endl;
    
    // Verify invalidation causes performance degradation
    EXPECT_GT(afterStats.mean, beforeStats.mean);
}

/**
 * Performance Test: Different permission check types
 * 
 * This test compares the performance of different types of authorization checks:
 * - Simple permission check
 * - Permission check with resource (ownership)
 * - Multiple permission check (canAll)
 * - Multiple permission check (canAny)
 * 
 * Requirements: 8.1, 8.2
 */
TEST_F(AuthorizationPerformanceTest, DifferentPermissionCheckTypes) {
    const int numIterations = 1000;
    
    int userId = 1;
    std::string resourceType = "posts";
    int resourceId = 1;
    
    // Measure simple permission check
    std::vector<long long> simpleTimes;
    std::cout << "\n=== Measuring simple permission checks ===" << std::endl;
    
    for (int i = 0; i < numIterations; i++) {
        long long time = measureExecutionTime([&]() {
            authzEngineNoCache->can(userId, "posts.create");
        });
        simpleTimes.push_back(time);
    }
    
    // Measure permission check with resource
    std::vector<long long> resourceTimes;
    std::cout << "=== Measuring permission checks with resource ===" << std::endl;
    
    for (int i = 0; i < numIterations; i++) {
        long long time = measureExecutionTime([&]() {
            authzEngineNoCache->can(userId, "posts.update", resourceType, resourceId);
        });
        resourceTimes.push_back(time);
    }
    
    // Measure canAll (multiple permissions with AND logic)
    std::vector<long long> canAllTimes;
    std::cout << "=== Measuring canAll checks ===" << std::endl;
    
    std::vector<std::string> allPermissions = {"posts.create", "posts.update", "posts.read"};
    for (int i = 0; i < numIterations; i++) {
        long long time = measureExecutionTime([&]() {
            authzEngineNoCache->canAll(userId, allPermissions);
        });
        canAllTimes.push_back(time);
    }
    
    // Measure canAny (multiple permissions with OR logic)
    std::vector<long long> canAnyTimes;
    std::cout << "=== Measuring canAny checks ===" << std::endl;
    
    std::vector<std::string> anyPermissions = {"posts.create", "posts.update", "posts.read"};
    for (int i = 0; i < numIterations; i++) {
        long long time = measureExecutionTime([&]() {
            authzEngineNoCache->canAny(userId, anyPermissions);
        });
        canAnyTimes.push_back(time);
    }
    
    // Calculate statistics
    auto simpleStats = PerformanceStats::calculate(simpleTimes);
    auto resourceStats = PerformanceStats::calculate(resourceTimes);
    auto canAllStats = PerformanceStats::calculate(canAllTimes);
    auto canAnyStats = PerformanceStats::calculate(canAnyTimes);
    
    // Print results
    std::cout << "\nSimple Permission Check:" << std::endl;
    std::cout << "  Mean: " << simpleStats.mean << " μs" << std::endl;
    
    std::cout << "\nPermission Check with Resource:" << std::endl;
    std::cout << "  Mean: " << resourceStats.mean << " μs" << std::endl;
    std::cout << "  Overhead: " << (resourceStats.mean - simpleStats.mean) << " μs" << std::endl;
    
    std::cout << "\ncanAll (3 permissions):" << std::endl;
    std::cout << "  Mean: " << canAllStats.mean << " μs" << std::endl;
    std::cout << "  Overhead: " << (canAllStats.mean - simpleStats.mean) << " μs" << std::endl;
    
    std::cout << "\ncanAny (3 permissions):" << std::endl;
    std::cout << "  Mean: " << canAnyStats.mean << " μs" << std::endl;
    std::cout << "  Overhead: " << (canAnyStats.mean - simpleStats.mean) << " μs" << std::endl;
    
    // Verify all check types work
    EXPECT_GT(simpleStats.mean, 0);
    EXPECT_GT(resourceStats.mean, 0);
    EXPECT_GT(canAllStats.mean, 0);
    EXPECT_GT(canAnyStats.mean, 0);
}
