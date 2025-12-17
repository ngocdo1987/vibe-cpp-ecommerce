#include "CSRFProtection.h"
#include "SessionManager.h"
#include <Poco/Random.h>
#include <Poco/RandomStream.h>
#include <Poco/DigestEngine.h>
#include <Poco/SHA2Engine.h>
#include <sstream>
#include <iomanip>

namespace PocoWebFramework {

CSRFProtection::CSRFProtection(std::shared_ptr<SessionManager> sessionManager, 
                               const std::string& sessionKey)
    : _sessionManager(sessionManager), _sessionKey(sessionKey) {
}

std::string CSRFProtection::generateToken(const std::string& sessionId) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    // Generate a new secure token - ensures unique tokens per session (Requirement 8.1, 8.2)
    std::string token = generateSecureToken();
    
    // Store the token based on storage mode
    if (_sessionManager) {
        // Session storage mode - store in SessionManager with appropriate key (Requirement 8.2)
        _sessionManager->set(sessionId, _sessionKey, token);
    } else {
        // Internal storage mode - store in internal map
        _tokens[sessionId] = token;
    }
    
    return token;
}

bool CSRFProtection::validateToken(const std::string& sessionId, const std::string& token) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    std::string storedToken;
    
    // Retrieve the stored token based on storage mode
    if (_sessionManager) {
        // Session storage mode - retrieve from SessionManager
        Poco::Dynamic::Var tokenVar = _sessionManager->get(sessionId, _sessionKey);
        if (tokenVar.isEmpty()) {
            return false;
        }
        storedToken = tokenVar.convert<std::string>();
    } else {
        // Internal storage mode - retrieve from internal map
        auto it = _tokens.find(sessionId);
        if (it == _tokens.end()) {
            return false;
        }
        storedToken = it->second;
    }
    
    // Use constant-time comparison to prevent timing attacks (Requirement 8.3, 8.5)
    return constantTimeCompare(token, storedToken);
}

std::string CSRFProtection::getToken(const std::string& sessionId) const {
    std::lock_guard<std::mutex> lock(_mutex);
    
    if (_sessionManager) {
        // Session storage mode
        Poco::Dynamic::Var tokenVar = _sessionManager->get(sessionId, _sessionKey);
        if (tokenVar.isEmpty()) {
            return "";
        }
        return tokenVar.convert<std::string>();
    } else {
        // Internal storage mode
        auto it = _tokens.find(sessionId);
        if (it != _tokens.end()) {
            return it->second;
        }
        return "";
    }
}

void CSRFProtection::removeToken(const std::string& sessionId) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    if (_sessionManager) {
        // Session storage mode - remove from SessionManager
        // Note: SessionManager doesn't have a remove method for individual keys,
        // so we set it to empty string
        _sessionManager->set(sessionId, _sessionKey, "");
    } else {
        // Internal storage mode
        _tokens.erase(sessionId);
    }
}

void CSRFProtection::setSessionKey(const std::string& sessionKey) {
    std::lock_guard<std::mutex> lock(_mutex);
    _sessionKey = sessionKey;
}

std::string CSRFProtection::getSessionKey() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _sessionKey;
}

std::string CSRFProtection::generateSecureToken() const {
    // Use Poco's Random class with secure seeding
    Poco::Random random;
    random.seed();
    
    // Generate 32 random bytes
    std::vector<unsigned char> randomBytes;
    randomBytes.reserve(32);
    
    for (int i = 0; i < 32; ++i) {
        randomBytes.push_back(static_cast<unsigned char>(random.next(256)));
    }
    
    // Hash the random bytes using SHA-256 for additional security
    Poco::SHA2Engine sha256;
    sha256.update(randomBytes.data(), randomBytes.size());
    const Poco::DigestEngine::Digest& digest = sha256.digest();
    
    // Convert to hexadecimal string
    std::ostringstream oss;
    for (unsigned char byte : digest) {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
    }
    
    return oss.str();
}

bool CSRFProtection::constantTimeCompare(const std::string& a, const std::string& b) const {
    // Constant-time comparison to prevent timing attacks (Requirement 8.3, 8.5)
    if (a.length() != b.length()) {
        return false;
    }
    
    // XOR all characters and accumulate the result
    // This ensures the comparison takes the same time regardless of where differences occur
    unsigned char result = 0;
    for (size_t i = 0; i < a.length(); ++i) {
        result |= static_cast<unsigned char>(a[i]) ^ static_cast<unsigned char>(b[i]);
    }
    
    return result == 0;
}

} // namespace PocoWebFramework
