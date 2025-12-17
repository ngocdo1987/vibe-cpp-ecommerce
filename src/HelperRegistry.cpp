#include "HelperRegistry.h"
#include <algorithm>

namespace PocoWebFramework {

HelperRegistry& HelperRegistry::instance() {
    // Meyer's singleton - thread-safe in C++11 and later
    static HelperRegistry instance;
    return instance;
}

void HelperRegistry::registerHelper(const std::string& name, 
                                   std::function<Poco::Dynamic::Var(const std::vector<Poco::Dynamic::Var>&)> helper) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    // Check if helper already exists
    if (_helpers.find(name) != _helpers.end()) {
        throw std::runtime_error("Helper already registered: " + name);
    }
    
    _helpers[name] = helper;
}

Poco::Dynamic::Var HelperRegistry::call(const std::string& name, 
                                       const std::vector<Poco::Dynamic::Var>& args) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    // Check if helper is registered
    auto it = _helpers.find(name);
    if (it == _helpers.end()) {
        throw std::runtime_error("Helper not registered: " + name);
    }
    
    // Call the helper function
    return it->second(args);
}

bool HelperRegistry::has(const std::string& name) const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _helpers.find(name) != _helpers.end();
}

bool HelperRegistry::remove(const std::string& name) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    auto it = _helpers.find(name);
    if (it == _helpers.end()) {
        return false;
    }
    
    _helpers.erase(it);
    return true;
}

void HelperRegistry::clear() {
    std::lock_guard<std::mutex> lock(_mutex);
    _helpers.clear();
}

std::vector<std::string> HelperRegistry::getHelperNames() const {
    std::lock_guard<std::mutex> lock(_mutex);
    
    std::vector<std::string> names;
    names.reserve(_helpers.size());
    
    for (const auto& pair : _helpers) {
        names.push_back(pair.first);
    }
    
    return names;
}

} // namespace PocoWebFramework
