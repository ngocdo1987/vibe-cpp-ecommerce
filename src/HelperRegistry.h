#ifndef HELPERREGISTRY_H
#define HELPERREGISTRY_H

#include <string>
#include <map>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <vector>
#include <Poco/Dynamic/Var.h>

namespace PocoWebFramework {

/**
 * HelperRegistry - Global registry for helper functions
 * 
 * Provides registration and invocation of custom helper functions that can be
 * used across controllers and views. Implements singleton pattern for global access.
 * 
 * Requirements: 7.1, 7.2, 7.3
 */
class HelperRegistry {
public:
    /**
     * Get the singleton instance of HelperRegistry
     * Thread-safe implementation using Meyer's singleton pattern
     */
    static HelperRegistry& instance();
    
    /**
     * Register a helper function with a name
     * 
     * @param name Helper function identifier
     * @param helper Function that takes a vector of arguments and returns a result
     * @throws std::runtime_error if helper with same name already exists
     */
    void registerHelper(const std::string& name, 
                       std::function<Poco::Dynamic::Var(const std::vector<Poco::Dynamic::Var>&)> helper);
    
    /**
     * Call a registered helper function
     * 
     * @param name Helper function identifier
     * @param args Arguments to pass to the helper function
     * @return Result from the helper function
     * @throws std::runtime_error if helper is not registered
     */
    Poco::Dynamic::Var call(const std::string& name, 
                           const std::vector<Poco::Dynamic::Var>& args = {});
    
    /**
     * Check if a helper is registered
     * 
     * @param name Helper function identifier
     * @return true if helper is registered, false otherwise
     */
    bool has(const std::string& name) const;
    
    /**
     * Remove a registered helper
     * 
     * @param name Helper function identifier
     * @return true if helper was removed, false if it didn't exist
     */
    bool remove(const std::string& name);
    
    /**
     * Clear all registered helpers
     * Primarily used for testing
     */
    void clear();
    
    /**
     * Get list of all registered helper names
     * 
     * @return Vector of helper names
     */
    std::vector<std::string> getHelperNames() const;
    
    // Delete copy constructor and assignment operator
    HelperRegistry(const HelperRegistry&) = delete;
    HelperRegistry& operator=(const HelperRegistry&) = delete;
    
private:
    HelperRegistry() = default;
    ~HelperRegistry() = default;
    
    // Map of helper name to helper function
    std::map<std::string, std::function<Poco::Dynamic::Var(const std::vector<Poco::Dynamic::Var>&)>> _helpers;
    
    // Mutex for thread-safe access
    mutable std::mutex _mutex;
};

} // namespace PocoWebFramework

#endif // HELPERREGISTRY_H
