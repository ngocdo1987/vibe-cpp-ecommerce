#include "AuthorizationCache.h"

AuthorizationCache::AuthorizationCache(int ttlSeconds, size_t maxSize)
    : _ttlSeconds(ttlSeconds), _maxSize(maxSize), _hits(0), _misses(0) {
}

void AuthorizationCache::put(const CacheKey& key, const AuthorizationDecision& decision) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    // If cache is at max size, remove oldest entry (simple eviction strategy)
    if (_cache.size() >= _maxSize) {
        // Remove first entry (in practice, should use LRU)
        _cache.erase(_cache.begin());
    }
    
    CacheEntry entry;
    entry.decision = decision;
    entry.expiresAt = Poco::DateTime() + Poco::Timespan(_ttlSeconds, 0);
    
    _cache[key] = entry;
}

std::optional<AuthorizationDecision> AuthorizationCache::get(const CacheKey& key) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    auto it = _cache.find(key);
    if (it == _cache.end()) {
        _misses++;
        return std::nullopt;
    }
    
    // Check if entry has expired
    if (it->second.expiresAt < Poco::DateTime()) {
        _cache.erase(it);
        _misses++;
        return std::nullopt;
    }
    
    _hits++;
    return it->second.decision;
}

void AuthorizationCache::invalidateUser(int userId) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    auto it = _cache.begin();
    while (it != _cache.end()) {
        if (it->first.userId == userId) {
            it = _cache.erase(it);
        } else {
            ++it;
        }
    }
}

void AuthorizationCache::invalidatePermission(const std::string& permission) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    auto it = _cache.begin();
    while (it != _cache.end()) {
        if (it->first.permission == permission) {
            it = _cache.erase(it);
        } else {
            ++it;
        }
    }
}

void AuthorizationCache::invalidateResource(const std::string& resourceType, int resourceId) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    auto it = _cache.begin();
    while (it != _cache.end()) {
        if (it->first.resourceType == resourceType && it->first.resourceId == resourceId) {
            it = _cache.erase(it);
        } else {
            ++it;
        }
    }
}

void AuthorizationCache::invalidateAll() {
    std::lock_guard<std::mutex> lock(_mutex);
    _cache.clear();
}

void AuthorizationCache::removeExpired() {
    std::lock_guard<std::mutex> lock(_mutex);
    
    Poco::DateTime now;
    auto it = _cache.begin();
    while (it != _cache.end()) {
        if (it->second.expiresAt < now) {
            it = _cache.erase(it);
        } else {
            ++it;
        }
    }
}

size_t AuthorizationCache::size() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _cache.size();
}

double AuthorizationCache::hitRate() const {
    std::lock_guard<std::mutex> lock(_mutex);
    
    size_t total = _hits + _misses;
    if (total == 0) {
        return 0.0;
    }
    
    return static_cast<double>(_hits) / static_cast<double>(total);
}
