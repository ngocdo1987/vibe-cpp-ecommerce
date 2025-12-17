#ifndef SERVICECONTAINER_H
#define SERVICECONTAINER_H

#include <string>
#include <map>
#include <memory>
#include <functional>
#include <mutex>
#include <stdexcept>

/**
 * ServiceContainer - Dependency injection container with lazy loading
 * 
 * Provides service registration with factory functions, lazy instantiation,
 * singleton instance caching, and thread-safe resolution.
 * 
 * Requirements: 8.1, 8.2, 8.3, 8.4
 */
class ServiceContainer {
public:
    ServiceContainer() = default;
    ~ServiceContainer() = default;
    
    // Prevent copying
    ServiceContainer(const ServiceContainer&) = delete;
    ServiceContainer& operator=(const ServiceContainer&) = delete;
    
    /**
     * Register a service with a factory function
     * The factory will be called on first resolve (lazy loading)
     * 
     * @param name Service identifier
     * @param factory Function that creates the service instance
     */
    template<typename T>
    void registerService(const std::string& name, 
                        std::function<std::shared_ptr<T>()> factory) {
        std::lock_guard<std::mutex> lock(_mutex);
        
        // Wrap the typed factory in a type-erased wrapper
        _factories[name] = [factory]() -> std::shared_ptr<void> {
            return std::static_pointer_cast<void>(factory());
        };
    }
    
    /**
     * Resolve a service by name
     * On first call, instantiates the service using the factory (lazy loading)
     * Subsequent calls return the cached singleton instance
     * 
     * @param name Service identifier
     * @return Shared pointer to the service instance
     * @throws std::runtime_error if service is not registered
     */
    template<typename T>
    std::shared_ptr<T> resolve(const std::string& name) {
        std::lock_guard<std::mutex> lock(_mutex);
        
        // Check if service is registered
        if (_factories.find(name) == _factories.end()) {
            throw std::runtime_error("Service not registered: " + name);
        }
        
        // Check if already instantiated (singleton behavior)
        auto instanceIt = _instances.find(name);
        if (instanceIt != _instances.end()) {
            return std::static_pointer_cast<T>(instanceIt->second);
        }
        
        // Lazy loading: instantiate on first resolve
        auto factory = _factories[name];
        std::shared_ptr<void> instance = factory();
        
        // Cache the instance
        _instances[name] = instance;
        
        return std::static_pointer_cast<T>(instance);
    }
    
    /**
     * Check if a service is registered
     * 
     * @param name Service identifier
     * @return true if service is registered, false otherwise
     */
    bool has(const std::string& name) const {
        std::lock_guard<std::mutex> lock(_mutex);
        return _factories.find(name) != _factories.end();
    }
    
    /**
     * Clear all cached instances (for testing purposes)
     * Factories remain registered
     */
    void clearInstances() {
        std::lock_guard<std::mutex> lock(_mutex);
        _instances.clear();
    }
    
private:
    // Type-erased factory functions
    std::map<std::string, std::function<std::shared_ptr<void>()>> _factories;
    
    // Cached singleton instances
    std::map<std::string, std::shared_ptr<void>> _instances;
    
    // Mutex for thread-safe access
    mutable std::mutex _mutex;
};

#endif // SERVICECONTAINER_H
