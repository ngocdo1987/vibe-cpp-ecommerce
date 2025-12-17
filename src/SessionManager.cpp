#include "SessionManager.h"
#include <Poco/UUIDGenerator.h>
#include <Poco/JSON/Parser.h>
#include <Poco/JSON/Object.h>
#include <Poco/JSON/Stringifier.h>
#include <sstream>
#include <algorithm>

SessionManager::SessionManager(std::shared_ptr<SessionStorage> storage, int timeout)
    : _storage(storage), _timeout(timeout) {
}

std::string SessionManager::generateSessionId() {
    Poco::UUIDGenerator& generator = Poco::UUIDGenerator::defaultGenerator();
    Poco::UUID uuid = generator.createRandom();
    return uuid.toString();
}

std::string SessionManager::start() {
    std::lock_guard<std::mutex> lock(_mutex);
    
    std::string sessionId = generateSessionId();
    
    // Initialize empty session data
    std::map<std::string, Poco::Dynamic::Var> emptyData;
    saveSessionData(sessionId, emptyData);
    
    // Track creation time
    _lastActivity[sessionId] = std::chrono::system_clock::now();
    
    return sessionId;
}

void SessionManager::destroy(const std::string& sessionId) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    // Remove from storage
    _storage->remove(sessionId);
    
    // Remove from activity tracking
    _lastActivity.erase(sessionId);
}

void SessionManager::set(const std::string& sessionId, const std::string& key, 
                        const Poco::Dynamic::Var& value) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    // Load existing session data
    auto data = loadSessionData(sessionId);
    
    // Set the new value
    data[key] = value;
    
    // Save back to storage
    saveSessionData(sessionId, data);
    
    // Update activity timestamp
    updateLastActivity(sessionId);
}

Poco::Dynamic::Var SessionManager::get(const std::string& sessionId, const std::string& key) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    // Check if session is expired
    if (isExpired(sessionId)) {
        return Poco::Dynamic::Var();
    }
    
    // Load session data
    auto data = loadSessionData(sessionId);
    
    // Update activity timestamp
    updateLastActivity(sessionId);
    
    // Return the value if it exists
    auto it = data.find(key);
    if (it != data.end()) {
        return it->second;
    }
    
    return Poco::Dynamic::Var();
}

bool SessionManager::has(const std::string& sessionId, const std::string& key) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    // Check if session is expired
    if (isExpired(sessionId)) {
        return false;
    }
    
    // Load session data
    auto data = loadSessionData(sessionId);
    
    // Update activity timestamp
    updateLastActivity(sessionId);
    
    return data.find(key) != data.end();
}

bool SessionManager::isExpired(const std::string& sessionId) {
    auto it = _lastActivity.find(sessionId);
    if (it == _lastActivity.end()) {
        // No activity record means session doesn't exist or was never accessed
        // Try to load from storage to check if it exists
        std::string data = _storage->load(sessionId);
        if (data.empty()) {
            return true; // Session doesn't exist
        }
        // Session exists but no activity record, initialize it
        _lastActivity[sessionId] = std::chrono::system_clock::now();
        return false;
    }
    
    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - it->second);
    
    return elapsed.count() > _timeout;
}

void SessionManager::cleanupExpired() {
    std::lock_guard<std::mutex> lock(_mutex);
    
    std::vector<std::string> expiredSessions;
    
    // Find all expired sessions
    for (const auto& pair : _lastActivity) {
        auto now = std::chrono::system_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - pair.second);
        
        if (elapsed.count() > _timeout) {
            expiredSessions.push_back(pair.first);
        }
    }
    
    // Remove expired sessions
    for (const auto& sessionId : expiredSessions) {
        _storage->remove(sessionId);
        _lastActivity.erase(sessionId);
    }
}

void SessionManager::setTimeout(int timeout) {
    std::lock_guard<std::mutex> lock(_mutex);
    _timeout = timeout;
}

int SessionManager::getTimeout() const {
    return _timeout;
}

std::map<std::string, Poco::Dynamic::Var> SessionManager::loadSessionData(const std::string& sessionId) {
    std::string serialized = _storage->load(sessionId);
    
    if (serialized.empty()) {
        return std::map<std::string, Poco::Dynamic::Var>();
    }
    
    return deserializeData(serialized);
}

void SessionManager::saveSessionData(const std::string& sessionId, 
                                     const std::map<std::string, Poco::Dynamic::Var>& data) {
    std::string serialized = serializeData(data);
    _storage->save(sessionId, serialized);
}

std::string SessionManager::serializeData(const std::map<std::string, Poco::Dynamic::Var>& data) {
    Poco::JSON::Object jsonObj;
    
    for (const auto& pair : data) {
        jsonObj.set(pair.first, pair.second);
    }
    
    std::ostringstream oss;
    Poco::JSON::Stringifier::stringify(jsonObj, oss);
    
    return oss.str();
}

std::map<std::string, Poco::Dynamic::Var> SessionManager::deserializeData(const std::string& serialized) {
    std::map<std::string, Poco::Dynamic::Var> data;
    
    try {
        Poco::JSON::Parser parser;
        Poco::Dynamic::Var result = parser.parse(serialized);
        Poco::JSON::Object::Ptr jsonObj = result.extract<Poco::JSON::Object::Ptr>();
        
        std::vector<std::string> names;
        jsonObj->getNames(names);
        
        for (const auto& name : names) {
            data[name] = jsonObj->get(name);
        }
    } catch (const std::exception& e) {
        // If parsing fails, return empty map
        data.clear();
    }
    
    return data;
}

void SessionManager::updateLastActivity(const std::string& sessionId) {
    _lastActivity[sessionId] = std::chrono::system_clock::now();
}

std::chrono::system_clock::time_point SessionManager::getLastActivity(const std::string& sessionId) {
    auto it = _lastActivity.find(sessionId);
    if (it != _lastActivity.end()) {
        return it->second;
    }
    return std::chrono::system_clock::time_point();
}

void SessionManager::invalidateUserSessions(int userId) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    std::vector<std::string> sessionsToDestroy;
    
    // Iterate through all active sessions
    for (const auto& pair : _lastActivity) {
        const std::string& sessionId = pair.first;
        
        // Load session data to check user_id
        auto data = loadSessionData(sessionId);
        
        // Check if this session belongs to the specified user
        auto it = data.find("user_id");
        if (it != data.end() && !it->second.isEmpty()) {
            try {
                int sessionUserId = it->second.convert<int>();
                if (sessionUserId == userId) {
                    sessionsToDestroy.push_back(sessionId);
                }
            } catch (const std::exception&) {
                // Skip sessions with invalid user_id
                continue;
            }
        }
    }
    
    // Destroy all sessions belonging to this user
    for (const auto& sessionId : sessionsToDestroy) {
        _storage->remove(sessionId);
        _lastActivity.erase(sessionId);
    }
}

std::vector<std::string> SessionManager::getAllSessionIds() {
    std::lock_guard<std::mutex> lock(_mutex);
    
    std::vector<std::string> sessionIds;
    sessionIds.reserve(_lastActivity.size());
    
    for (const auto& pair : _lastActivity) {
        sessionIds.push_back(pair.first);
    }
    
    return sessionIds;
}
