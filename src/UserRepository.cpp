#include "UserRepository.h"
#include <Poco/DateTimeParser.h>
#include <Poco/DateTimeFormatter.h>
#include <Poco/DateTimeFormat.h>
#include <stdexcept>

UserRepository::UserRepository(std::shared_ptr<DatabaseConnection> db)
    : _db(db) {
}

std::shared_ptr<UserIdentity> UserRepository::findById(int id) {
    try {
        std::string sql = "SELECT id, username, email, active, locked, disabled, locked_until "
                         "FROM users WHERE id = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(id);
        
        auto results = _db->query(sql, params);
        
        if (results.empty()) {
            return nullptr;
        }
        
        return constructUserFromRow(results[0]);
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to find user by ID: " + std::string(e.what()));
    }
}

std::shared_ptr<UserIdentity> UserRepository::findByUsername(const std::string& username) {
    try {
        std::string sql = "SELECT id, username, email, active, locked, disabled, locked_until "
                         "FROM users WHERE username = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(username);
        
        auto results = _db->query(sql, params);
        
        if (results.empty()) {
            return nullptr;
        }
        
        return constructUserFromRow(results[0]);
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to find user by username: " + std::string(e.what()));
    }
}

std::shared_ptr<UserIdentity> UserRepository::findByEmail(const std::string& email) {
    try {
        std::string sql = "SELECT id, username, email, active, locked, disabled, locked_until "
                         "FROM users WHERE email = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(email);
        
        auto results = _db->query(sql, params);
        
        if (results.empty()) {
            return nullptr;
        }
        
        return constructUserFromRow(results[0]);
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to find user by email: " + std::string(e.what()));
    }
}

std::shared_ptr<UserIdentity> UserRepository::findByIdentifier(const std::string& identifier) {
    try {
        // Try to find by username or email
        std::string sql = "SELECT id, username, email, active, locked, disabled, locked_until "
                         "FROM users WHERE username = ? OR email = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(identifier);
        params.push_back(identifier);
        
        auto results = _db->query(sql, params);
        
        if (results.empty()) {
            return nullptr;
        }
        
        return constructUserFromRow(results[0]);
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to find user by identifier: " + std::string(e.what()));
    }
}

bool UserRepository::create(const UserIdentity& user, const std::string& passwordHash) {
    try {
        std::string sql = "INSERT INTO users (username, email, password_hash, active, locked, disabled, locked_until) "
                         "VALUES (?, ?, ?, ?, ?, ?, ?)";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(user.getUsername());
        params.push_back(user.getEmail());
        params.push_back(passwordHash);
        params.push_back(user.isActive());
        params.push_back(user.isLocked());
        params.push_back(user.isDisabled());
        
        // Handle locked_until timestamp
        if (user.getLockedUntil().year() > 0) {
            std::string lockedUntilStr = Poco::DateTimeFormatter::format(
                user.getLockedUntil(),
                Poco::DateTimeFormat::ISO8601_FORMAT
            );
            params.push_back(lockedUntilStr);
        } else {
            params.push_back(Poco::Dynamic::Var());  // NULL
        }
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to create user: " + std::string(e.what()));
    }
}

bool UserRepository::updatePasswordHash(int userId, const std::string& passwordHash) {
    try {
        std::string sql = "UPDATE users SET password_hash = ?, updated_at = CURRENT_TIMESTAMP "
                         "WHERE id = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(passwordHash);
        params.push_back(userId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to update password hash: " + std::string(e.what()));
    }
}

bool UserRepository::updateAccountState(int userId, bool active, bool locked, bool disabled) {
    try {
        std::string sql = "UPDATE users SET active = ?, locked = ?, disabled = ?, "
                         "updated_at = CURRENT_TIMESTAMP WHERE id = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(active);
        params.push_back(locked);
        params.push_back(disabled);
        params.push_back(userId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to update account state: " + std::string(e.what()));
    }
}

bool UserRepository::setLockedUntil(int userId, const Poco::DateTime& until) {
    try {
        std::string sql = "UPDATE users SET locked_until = ?, updated_at = CURRENT_TIMESTAMP "
                         "WHERE id = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        
        // Format the DateTime as ISO8601 string
        std::string lockedUntilStr = Poco::DateTimeFormatter::format(
            until,
            Poco::DateTimeFormat::ISO8601_FORMAT
        );
        params.push_back(lockedUntilStr);
        params.push_back(userId);
        
        int rowsAffected = _db->execute(sql, params);
        return rowsAffected > 0;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to set locked until: " + std::string(e.what()));
    }
}

std::string UserRepository::getPasswordHash(int userId) {
    try {
        std::string sql = "SELECT password_hash FROM users WHERE id = ?";
        
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(userId);
        
        auto results = _db->query(sql, params);
        
        if (results.empty()) {
            return "";
        }
        
        return results[0]["password_hash"].convert<std::string>();
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to get password hash: " + std::string(e.what()));
    }
}

std::shared_ptr<UserIdentity> UserRepository::constructUserFromRow(
    const std::map<std::string, Poco::Dynamic::Var>& row) {
    
    int id = row.at("id").convert<int>();
    std::string username = row.at("username").convert<std::string>();
    std::string email = row.at("email").convert<std::string>();
    
    auto identity = std::make_shared<UserIdentity>(id, username, email);
    
    // Set account state flags
    identity->setActive(row.at("active").convert<bool>());
    identity->setLocked(row.at("locked").convert<bool>());
    identity->setDisabled(row.at("disabled").convert<bool>());
    
    // Handle locked_until timestamp
    if (!row.at("locked_until").isEmpty()) {
        std::string lockedUntilStr = row.at("locked_until").convert<std::string>();
        if (!lockedUntilStr.empty()) {
            int tzd;
            Poco::DateTime lockedUntil = Poco::DateTimeParser::parse(
                Poco::DateTimeFormat::ISO8601_FORMAT,
                lockedUntilStr,
                tzd
            );
            identity->setLockedUntil(lockedUntil);
        }
    }
    
    return identity;
}
