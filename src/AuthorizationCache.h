#ifndef AUTHORIZATIONCACHE_H
#define AUTHORIZATIONCACHE_H

#include "AuthorizationDecision.h"
#include <string>
#include <map>
#include <optional>
#include <mutex>
#include <Poco/DateTime.h>

/**
 * CacheKey structure
 * 
 * Represents a unique key for caching authorization decisions.
 * The key is composed of the user ID, permission name, resource type, and resource ID.
 * This allows the cache to store different decisions for different combinations of
 * user, permission, and resource.
 */
struct CacheKey {
    /**
     * The ID of the user for whom the authorization decision was made.
     */
    int userId;
    
    /**
     * The permission name that was checked (e.g., "posts.create").
     */
    std::string permission;
    
    /**
     * The type of resource being accessed (e.g., "posts", "users").
     * Empty string if no specific resource is involved.
     */
    std::string resourceType;
    
    /**
     * The ID of the specific resource being accessed.
     * 0 if no specific resource is involved.
     */
    int resourceId;
    
    /**
     * Convert the cache key to a string representation.
     * Format: "userId:permission:resourceType:resourceId"
     * 
     * @return String representation of the cache key
     */
    std::string toString() const {
        // Optimized: Pre-allocate string capacity to avoid reallocations
        std::string result;
        result.reserve(32 + permission.length() + resourceType.length());
        result.append(std::to_string(userId));
        result.push_back(':');
        result.append(permission);
        result.push_back(':');
        result.append(resourceType);
        result.push_back(':');
        result.append(std::to_string(resourceId));
        return result;
    }
    
    /**
     * Compute a hash for this cache key.
     * Used for faster lookups in unordered containers.
     * 
     * @return Hash value for this key
     */
    size_t hash() const {
        // Combine hashes of all fields using FNV-1a algorithm
        size_t h = 2166136261u;
        h = (h ^ userId) * 16777619u;
        for (char c : permission) {
            h = (h ^ c) * 16777619u;
        }
        for (char c : resourceType) {
            h = (h ^ c) * 16777619u;
        }
        h = (h ^ resourceId) * 16777619u;
        return h;
    }
    
    /**
     * Less-than operator for use in std::map.
     * Compares keys lexicographically by userId, permission, resourceType, resourceId.
     * 
     * @param other The cache key to compare with
     * @return true if this key is less than the other key
     */
    bool operator<(const CacheKey& other) const {
        if (userId != other.userId) return userId < other.userId;
        if (permission != other.permission) return permission < other.permission;
        if (resourceType != other.resourceType) return resourceType < other.resourceType;
        return resourceId < other.resourceId;
    }
    
    /**
     * Equality operator for comparing cache keys.
     * 
     * @param other The cache key to compare with
     * @return true if all fields are equal
     */
    bool operator==(const CacheKey& other) const {
        return userId == other.userId &&
               permission == other.permission &&
               resourceType == other.resourceType &&
               resourceId == other.resourceId;
    }
};

/**
 * CacheEntry structure
 * 
 * Represents a cached authorization decision with an expiration time.
 * Each entry stores the decision that was made and when it should expire.
 */
struct CacheEntry {
    /**
     * The authorization decision that was cached.
     * Contains whether access was granted, the reason, and other details.
     */
    AuthorizationDecision decision;
    
    /**
     * The timestamp when this cache entry expires.
     * After this time, the entry should be removed and the authorization
     * check should be re-evaluated.
     */
    Poco::DateTime expiresAt;
};

/**
 * AuthorizationCache class
 * 
 * Caches authorization decisions to improve performance by avoiding
 * repeated database queries and policy evaluations for the same
 * authorization checks.
 * 
 * Features:
 * - TTL-based expiration
 * - Maximum size limit with LRU eviction
 * - Selective invalidation (by user, permission, or resource)
 * - Thread-safe operations
 * - Hit rate tracking for monitoring
 */
class AuthorizationCache {
public:
    /**
     * Construct an authorization cache with specified TTL and max size.
     * 
     * @param ttlSeconds Time-to-live for cache entries in seconds (default: 300 = 5 minutes)
     * @param maxSize Maximum number of entries in the cache (default: 10000)
     */
    AuthorizationCache(int ttlSeconds = 300, size_t maxSize = 10000);
    
    /**
     * Store an authorization decision in the cache.
     * The entry will expire after the configured TTL.
     * 
     * @param key The cache key identifying this decision
     * @param decision The authorization decision to cache
     */
    void put(const CacheKey& key, const AuthorizationDecision& decision);
    
    /**
     * Retrieve a cached authorization decision.
     * Returns empty optional if the key is not found or the entry has expired.
     * 
     * @param key The cache key to look up
     * @return The cached decision if found and not expired, empty optional otherwise
     */
    std::optional<AuthorizationDecision> get(const CacheKey& key);
    
    /**
     * Invalidate all cached decisions for a specific user.
     * Called when a user's roles or permissions change.
     * 
     * @param userId The ID of the user whose cache entries should be invalidated
     */
    void invalidateUser(int userId);
    
    /**
     * Invalidate all cached decisions for a specific permission.
     * Called when the definition or assignment of a permission changes.
     * 
     * @param permission The permission name whose cache entries should be invalidated
     */
    void invalidatePermission(const std::string& permission);
    
    /**
     * Invalidate all cached decisions for a specific resource.
     * Called when a resource's ownership or properties change.
     * 
     * @param resourceType The type of resource (e.g., "posts")
     * @param resourceId The ID of the resource
     */
    void invalidateResource(const std::string& resourceType, int resourceId);
    
    /**
     * Invalidate all cached decisions.
     * Called when there are widespread permission changes or for maintenance.
     */
    void invalidateAll();
    
    /**
     * Remove expired entries from the cache.
     * This is called automatically during get operations, but can also
     * be called manually for maintenance.
     */
    void removeExpired();
    
    /**
     * Get the current number of entries in the cache.
     * 
     * @return The number of cached entries
     */
    size_t size() const;
    
    /**
     * Get the cache hit rate (hits / total requests).
     * Useful for monitoring cache effectiveness.
     * 
     * @return The hit rate as a value between 0.0 and 1.0
     */
    double hitRate() const;
    
private:
    /**
     * The cache storage, mapping keys to entries.
     */
    std::map<CacheKey, CacheEntry> _cache;
    
    /**
     * Time-to-live for cache entries in seconds.
     */
    int _ttlSeconds;
    
    /**
     * Maximum number of entries allowed in the cache.
     */
    size_t _maxSize;
    
    /**
     * Number of cache hits (successful lookups).
     */
    size_t _hits;
    
    /**
     * Number of cache misses (failed lookups).
     */
    size_t _misses;
    
    /**
     * Mutex for thread-safe cache operations.
     */
    mutable std::mutex _mutex;
};

#endif // AUTHORIZATIONCACHE_H
