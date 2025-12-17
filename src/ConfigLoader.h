#ifndef CONFIGLOADER_H
#define CONFIGLOADER_H

#include <string>
#include <mutex>
#include <memory>
#include <Poco/JSON/Object.h>
#include <Poco/Dynamic/Var.h>

namespace PocoWebFramework {

/**
 * ConfigLoader - Singleton class for loading and managing application configuration
 * 
 * Supports YAML, JSON, and TOML configuration files with environment-based overrides.
 * Provides thread-safe access to configuration values using dot notation.
 */
class ConfigLoader {
public:
    /**
     * Get the singleton instance of ConfigLoader
     * Thread-safe implementation using Meyer's singleton pattern
     */
    static ConfigLoader& instance();
    
    /**
     * Load configuration from file(s)
     * @param configPath Path to the base configuration file
     * @param environment Optional environment name (e.g., "development", "production")
     *                    If provided, loads environment-specific config and merges it
     */
    void load(const std::string& configPath, const std::string& environment = "");
    
    /**
     * Get a configuration value by key using dot notation
     * @param key Configuration key (e.g., "database.host")
     * @param defaultValue Default value to return if key not found
     * @return Configuration value or default
     */
    template<typename T>
    T get(const std::string& key, const T& defaultValue = T()) const;
    
    /**
     * Check if a configuration key exists
     * @param key Configuration key using dot notation
     * @return true if key exists, false otherwise
     */
    bool has(const std::string& key) const;
    
    /**
     * Clear all loaded configuration
     * Primarily used for testing
     */
    void clear();
    
    // Delete copy constructor and assignment operator
    ConfigLoader(const ConfigLoader&) = delete;
    ConfigLoader& operator=(const ConfigLoader&) = delete;
    
private:
    ConfigLoader() = default;
    ~ConfigLoader() = default;
    
    /**
     * Parse a configuration file based on its extension
     * @param filePath Path to the configuration file
     * @return Parsed configuration as JSON object
     */
    Poco::JSON::Object::Ptr parseFile(const std::string& filePath);
    
    /**
     * Parse YAML configuration file
     */
    Poco::JSON::Object::Ptr parseYAML(const std::string& filePath);
    
    /**
     * Parse JSON configuration file
     */
    Poco::JSON::Object::Ptr parseJSON(const std::string& filePath);
    
    /**
     * Parse TOML configuration file
     */
    Poco::JSON::Object::Ptr parseTOML(const std::string& filePath);
    
    /**
     * Merge override configuration into base configuration
     * Override values take precedence over base values
     * @param base Base configuration object (modified in place)
     * @param override Override configuration object
     */
    void merge(Poco::JSON::Object::Ptr base, Poco::JSON::Object::Ptr override);
    
    /**
     * Get a nested value from configuration using dot notation
     * @param key Dot-notation key (e.g., "database.host")
     * @return Dynamic variable containing the value, or empty if not found
     */
    Poco::Dynamic::Var getValue(const std::string& key) const;
    
    /**
     * Convert YAML/TOML node to Poco JSON structure
     */
    template<typename NodeType>
    Poco::Dynamic::Var convertToVar(const NodeType& node);
    
    Poco::JSON::Object::Ptr _config;
    mutable std::mutex _mutex;
};

// Template implementation
template<typename T>
T ConfigLoader::get(const std::string& key, const T& defaultValue) const {
    std::lock_guard<std::mutex> lock(_mutex);
    
    try {
        Poco::Dynamic::Var value = getValue(key);
        if (value.isEmpty()) {
            return defaultValue;
        }
        return value.convert<T>();
    } catch (...) {
        return defaultValue;
    }
}

} // namespace PocoWebFramework

#endif // CONFIGLOADER_H
