#include "ConfigLoader.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <Poco/JSON/Parser.h>
#include <Poco/JSON/Array.h>
#include <yaml-cpp/yaml.h>
#include <cpptoml.h>

namespace PocoWebFramework {

ConfigLoader& ConfigLoader::instance() {
    static ConfigLoader instance;
    return instance;
}

void ConfigLoader::load(const std::string& configPath, const std::string& environment) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    // Load base configuration
    _config = parseFile(configPath);
    
    if (_config.isNull()) {
        _config = new Poco::JSON::Object();
    }
    
    // If environment is specified, load and merge environment-specific config
    if (!environment.empty()) {
        // Determine environment config path
        std::filesystem::path basePath(configPath);
        std::string extension = basePath.extension().string();
        std::string stem = basePath.stem().string();
        std::string parentPath = basePath.parent_path().string();
        
        std::string envConfigPath;
        if (parentPath.empty()) {
            envConfigPath = stem + "." + environment + extension;
        } else {
            envConfigPath = parentPath + "/" + stem + "." + environment + extension;
        }
        
        // Try to load environment-specific config
        if (std::filesystem::exists(envConfigPath)) {
            Poco::JSON::Object::Ptr envConfig = parseFile(envConfigPath);
            if (!envConfig.isNull()) {
                merge(_config, envConfig);
            }
        }
    }
}

bool ConfigLoader::has(const std::string& key) const {
    std::lock_guard<std::mutex> lock(_mutex);
    Poco::Dynamic::Var value = getValue(key);
    return !value.isEmpty();
}

void ConfigLoader::clear() {
    std::lock_guard<std::mutex> lock(_mutex);
    _config = new Poco::JSON::Object();
}

Poco::JSON::Object::Ptr ConfigLoader::parseFile(const std::string& filePath) {
    std::filesystem::path path(filePath);
    std::string extension = path.extension().string();
    
    if (extension == ".yaml" || extension == ".yml") {
        return parseYAML(filePath);
    } else if (extension == ".json") {
        return parseJSON(filePath);
    } else if (extension == ".toml") {
        return parseTOML(filePath);
    }
    
    throw std::runtime_error("Unsupported configuration file format: " + extension);
}

Poco::JSON::Object::Ptr ConfigLoader::parseJSON(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open configuration file: " + filePath);
    }
    
    Poco::JSON::Parser parser;
    Poco::Dynamic::Var result = parser.parse(file);
    file.close();
    
    return result.extract<Poco::JSON::Object::Ptr>();
}

Poco::JSON::Object::Ptr ConfigLoader::parseYAML(const std::string& filePath) {
    YAML::Node root = YAML::LoadFile(filePath);
    Poco::JSON::Object::Ptr obj = new Poco::JSON::Object();
    
    // Convert YAML to Poco JSON
    std::function<Poco::Dynamic::Var(const YAML::Node&)> convertNode;
    convertNode = [&](const YAML::Node& node) -> Poco::Dynamic::Var {
        if (node.IsScalar()) {
            std::string value = node.as<std::string>();
            // Try to detect type
            if (value == "true" || value == "false") {
                return node.as<bool>();
            }
            try {
                // Try integer
                if (value.find('.') == std::string::npos) {
                    return node.as<int>();
                } else {
                    return node.as<double>();
                }
            } catch (...) {
                return value;
            }
        } else if (node.IsSequence()) {
            Poco::JSON::Array::Ptr arr = new Poco::JSON::Array();
            for (const auto& item : node) {
                arr->add(convertNode(item));
            }
            return arr;
        } else if (node.IsMap()) {
            Poco::JSON::Object::Ptr obj = new Poco::JSON::Object();
            for (const auto& pair : node) {
                std::string key = pair.first.as<std::string>();
                obj->set(key, convertNode(pair.second));
            }
            return obj;
        }
        return Poco::Dynamic::Var();
    };
    
    return convertNode(root).extract<Poco::JSON::Object::Ptr>();
}

Poco::JSON::Object::Ptr ConfigLoader::parseTOML(const std::string& filePath) {
    auto root = cpptoml::parse_file(filePath);
    Poco::JSON::Object::Ptr obj = new Poco::JSON::Object();
    
    // Convert TOML to Poco JSON
    std::function<Poco::Dynamic::Var(const std::shared_ptr<cpptoml::base>&)> convertNode;
    convertNode = [&](const std::shared_ptr<cpptoml::base>& node) -> Poco::Dynamic::Var {
        if (auto v = node->as<std::string>()) {
            return v->get();
        } else if (auto v = node->as<int64_t>()) {
            return static_cast<int>(v->get());
        } else if (auto v = node->as<double>()) {
            return v->get();
        } else if (auto v = node->as<bool>()) {
            return v->get();
        } else if (auto arr = node->as_array()) {
            Poco::JSON::Array::Ptr jsonArr = new Poco::JSON::Array();
            for (const auto& item : arr->get()) {
                jsonArr->add(convertNode(item));
            }
            return jsonArr;
        } else if (auto table = node->as_table()) {
            Poco::JSON::Object::Ptr jsonObj = new Poco::JSON::Object();
            for (const auto& pair : *table) {
                jsonObj->set(pair.first, convertNode(pair.second));
            }
            return jsonObj;
        }
        return Poco::Dynamic::Var();
    };
    
    for (const auto& pair : *root) {
        obj->set(pair.first, convertNode(pair.second));
    }
    
    return obj;
}

void ConfigLoader::merge(Poco::JSON::Object::Ptr base, Poco::JSON::Object::Ptr override) {
    if (base.isNull() || override.isNull()) {
        return;
    }
    
    // Iterate through override keys
    for (auto it = override->begin(); it != override->end(); ++it) {
        const std::string& key = it->first;
        Poco::Dynamic::Var overrideValue = it->second;
        
        // Check if base has this key and both are objects
        if (base->has(key)) {
            Poco::Dynamic::Var baseValue = base->get(key);
            
            // If both are objects, recursively merge
            if (baseValue.type() == typeid(Poco::JSON::Object::Ptr) &&
                overrideValue.type() == typeid(Poco::JSON::Object::Ptr)) {
                
                Poco::JSON::Object::Ptr baseObj = baseValue.extract<Poco::JSON::Object::Ptr>();
                Poco::JSON::Object::Ptr overrideObj = overrideValue.extract<Poco::JSON::Object::Ptr>();
                merge(baseObj, overrideObj);
                continue;
            }
        }
        
        // Otherwise, override the value
        base->set(key, overrideValue);
    }
}

Poco::Dynamic::Var ConfigLoader::getValue(const std::string& key) const {
    if (_config.isNull()) {
        return Poco::Dynamic::Var();
    }
    
    // Split key by dots
    std::vector<std::string> parts;
    std::stringstream ss(key);
    std::string part;
    while (std::getline(ss, part, '.')) {
        parts.push_back(part);
    }
    
    // Navigate through nested objects
    Poco::Dynamic::Var current = _config;
    for (const auto& part : parts) {
        if (current.isEmpty()) {
            return Poco::Dynamic::Var();
        }
        
        if (current.type() == typeid(Poco::JSON::Object::Ptr)) {
            Poco::JSON::Object::Ptr obj = current.extract<Poco::JSON::Object::Ptr>();
            if (!obj->has(part)) {
                return Poco::Dynamic::Var();
            }
            current = obj->get(part);
        } else {
            return Poco::Dynamic::Var();
        }
    }
    
    return current;
}

} // namespace PocoWebFramework
