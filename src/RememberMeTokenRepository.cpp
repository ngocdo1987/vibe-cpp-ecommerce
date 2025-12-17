#include "RememberMeTokenRepository.h"
#include <Poco/Random.h>
#include <Poco/Base64Encoder.h>
#include <Poco/DateTimeFormatter.h>
#include <Poco/DateTimeFormat.h>
#include <Poco/DateTimeParser.h>
#include <sstream>
#include <stdexcept>

namespace PocoWebFramework {

RememberMeTokenRepository::RememberMeTokenRepository(
    std::shared_ptr<DatabaseConnection> db,
    std::shared_ptr<PasswordHasher> hasher)
    : _db(db), _hasher(hasher) {
    
    if (!_db) {
        throw std::invalid_argument("DatabaseConnection cannot be null");
    }
    if (!_hasher) {
        throw std::invalid_argument("PasswordHasher cannot be null");
    }
}

std::string RememberMeTokenRepository::createToken(int userId, int lifetimeSeconds) {
    // Generate a cryptographically secure random token
    std::string rawToken = generateRandomToken();
    
    // Hash the token before storing
    std::string tokenHash = _hasher->hash(rawToken);
    
    // Calculate expiration time
    Poco::DateTime now;
    Poco::DateTime expiresAt = now;
    expiresAt += Poco::Timespan(lifetimeSeconds, 0);
    
    // Format timestamps for database
    std::string createdAtStr = Poco::DateTimeFormatter::format(now, Poco::DateTimeFormat::ISO8601_FORMAT);
    std::string expiresAtStr = Poco::DateTimeFormatter::format(expiresAt, Poco::DateTimeFormat::ISO8601_FORMAT);
    
    // Store the token in the database
    std::string sql = "INSERT INTO remember_me_tokens (user_id, token_hash, expires_at, created_at) "
                     "VALUES (?, ?, ?, ?)";
    
    std::vector<Poco::Dynamic::Var> params;
    params.push_back(userId);
    params.push_back(tokenHash);
    params.push_back(expiresAtStr);
    params.push_back(createdAtStr);
    
    _db->execute(sql, params);
    
    // Return the raw token to be sent to the client
    return rawToken;
}

std::optional<int> RememberMeTokenRepository::verifyToken(const std::string& rawToken) {
    if (rawToken.empty()) {
        return std::nullopt;
    }
    
    // Find the token by verifying against stored hashes
    auto tokenOpt = findTokenByRawValue(rawToken);
    
    if (!tokenOpt.has_value()) {
        return std::nullopt;
    }
    
    RememberMeToken token = tokenOpt.value();
    
    // Check if token has expired
    Poco::DateTime now;
    if (token.expiresAt < now) {
        // Token has expired, invalidate it
        std::string sql = "DELETE FROM remember_me_tokens WHERE id = ?";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(token.id);
        _db->execute(sql, params);
        
        return std::nullopt;
    }
    
    // Token is valid, return user ID
    return token.userId;
}

std::string RememberMeTokenRepository::rotateToken(const std::string& oldToken) {
    if (oldToken.empty()) {
        return "";
    }
    
    // Verify the old token and get user ID
    auto userIdOpt = verifyToken(oldToken);
    
    if (!userIdOpt.has_value()) {
        return "";
    }
    
    int userId = userIdOpt.value();
    
    // Invalidate the old token
    invalidateToken(oldToken);
    
    // Create and return a new token
    return createToken(userId);
}

void RememberMeTokenRepository::invalidateUserTokens(int userId) {
    std::string sql = "DELETE FROM remember_me_tokens WHERE user_id = ?";
    
    std::vector<Poco::Dynamic::Var> params;
    params.push_back(userId);
    
    _db->execute(sql, params);
}

void RememberMeTokenRepository::invalidateToken(const std::string& rawToken) {
    if (rawToken.empty()) {
        return;
    }
    
    // Find the token by verifying against stored hashes
    auto tokenOpt = findTokenByRawValue(rawToken);
    
    if (!tokenOpt.has_value()) {
        return;
    }
    
    RememberMeToken token = tokenOpt.value();
    
    // Delete the token from database
    std::string sql = "DELETE FROM remember_me_tokens WHERE id = ?";
    std::vector<Poco::Dynamic::Var> params;
    params.push_back(token.id);
    
    _db->execute(sql, params);
}

void RememberMeTokenRepository::cleanupExpiredTokens() {
    Poco::DateTime now;
    std::string nowStr = Poco::DateTimeFormatter::format(now, Poco::DateTimeFormat::ISO8601_FORMAT);
    
    std::string sql = "DELETE FROM remember_me_tokens WHERE expires_at < ?";
    
    std::vector<Poco::Dynamic::Var> params;
    params.push_back(nowStr);
    
    _db->execute(sql, params);
}

std::string RememberMeTokenRepository::generateRandomToken() {
    // Generate 32 bytes of cryptographically secure random data
    Poco::Random random;
    random.seed();
    
    std::vector<unsigned char> tokenBytes;
    tokenBytes.reserve(32);
    
    for (int i = 0; i < 32; ++i) {
        tokenBytes.push_back(static_cast<unsigned char>(random.next(256)));
    }
    
    // Convert to string and encode as base64
    std::string tokenData(tokenBytes.begin(), tokenBytes.end());
    return base64Encode(tokenData);
}

std::string RememberMeTokenRepository::base64Encode(const std::string& data) {
    std::ostringstream oss;
    Poco::Base64Encoder encoder(oss);
    encoder.rdbuf()->setLineLength(0);  // No line breaks
    encoder << data;
    encoder.close();
    return oss.str();
}

std::optional<RememberMeToken> RememberMeTokenRepository::findTokenByRawValue(
    const std::string& rawToken) {
    
    // Get all non-expired tokens from database
    Poco::DateTime now;
    std::string nowStr = Poco::DateTimeFormatter::format(now, Poco::DateTimeFormat::ISO8601_FORMAT);
    
    std::string sql = "SELECT id, user_id, token_hash, expires_at, created_at "
                     "FROM remember_me_tokens "
                     "WHERE expires_at > ?";
    
    std::vector<Poco::Dynamic::Var> params;
    params.push_back(nowStr);
    
    auto results = _db->query(sql, params);
    
    // Verify the raw token against each stored hash
    for (const auto& row : results) {
        std::string storedHash = row.at("token_hash").convert<std::string>();
        
        // Use PasswordHasher to verify the token
        if (_hasher->verify(rawToken, storedHash)) {
            // Found matching token
            RememberMeToken token;
            token.id = row.at("id").convert<int>();
            token.userId = row.at("user_id").convert<int>();
            token.tokenHash = storedHash;
            
            // Parse timestamps
            std::string expiresAtStr = row.at("expires_at").convert<std::string>();
            std::string createdAtStr = row.at("created_at").convert<std::string>();
            
            int tzd;
            Poco::DateTimeParser::parse(Poco::DateTimeFormat::ISO8601_FORMAT, expiresAtStr, token.expiresAt, tzd);
            Poco::DateTimeParser::parse(Poco::DateTimeFormat::ISO8601_FORMAT, createdAtStr, token.createdAt, tzd);
            
            return token;
        }
    }
    
    // No matching token found
    return std::nullopt;
}

} // namespace PocoWebFramework
