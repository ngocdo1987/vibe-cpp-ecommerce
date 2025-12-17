#include "RateLimiter.h"
#include <Poco/DateTimeParser.h>
#include <Poco/DateTimeFormatter.h>
#include <Poco/DateTimeFormat.h>
#include <Poco/DateTime.h>
#include <Poco/Timespan.h>
#include <stdexcept>
#include <cmath>
#include <algorithm>

RateLimiter::RateLimiter(std::shared_ptr<DatabaseConnection> db)
    : _db(db), _maxAttempts(5), _backoffStrategy("exponential"), _resetTimeout(900) {
}

void RateLimiter::setMaxAttempts(int maxAttempts) {
    _maxAttempts = maxAttempts;
}

void RateLimiter::setBackoffStrategy(const std::string& strategy) {
    if (strategy != "linear" && strategy != "exponential") {
        throw std::invalid_argument("Backoff strategy must be 'linear' or 'exponential'");
    }
    _backoffStrategy = strategy;
}

void RateLimiter::setResetTimeout(int seconds) {
    _resetTimeout = seconds;
}

RateLimitResult RateLimiter::checkLimit(const std::string& ipAddress, const std::string& username) {
    try {
        RateLimitResult result;
        result.allowed = true;
        result.attemptsRemaining = _maxAttempts;
        result.backoffSeconds = 0;
        result.errorMessage = "";
        
        Poco::DateTime now;
        std::string nowStr = Poco::DateTimeFormatter::format(now, Poco::DateTimeFormat::ISO8601_FORMAT);
        
        // Check IP-based rate limit
        std::string ipSql = "SELECT attempt_count, last_attempt, locked_until "
                           "FROM login_attempts WHERE ip_address = ?";
        std::vector<Poco::Dynamic::Var> ipParams;
        ipParams.push_back(ipAddress);
        
        auto ipResults = _db->query(ipSql, ipParams);
        
        int ipAttemptCount = 0;
        Poco::DateTime ipLockedUntil;
        
        if (!ipResults.empty()) {
            ipAttemptCount = ipResults[0]["attempt_count"].convert<int>();
            
            // Check if locked_until is set and still in effect
            if (!ipResults[0]["locked_until"].isEmpty()) {
                std::string lockedUntilStr = ipResults[0]["locked_until"].convert<std::string>();
                if (!lockedUntilStr.empty()) {
                    int tzd;
                    ipLockedUntil = Poco::DateTimeParser::parse(
                        Poco::DateTimeFormat::ISO8601_FORMAT,
                        lockedUntilStr,
                        tzd
                    );
                    
                    if (ipLockedUntil > now) {
                        // Still locked
                        Poco::Timespan remaining = ipLockedUntil - now;
                        result.allowed = false;
                        result.attemptsRemaining = 0;
                        result.backoffSeconds = static_cast<int>(remaining.totalSeconds());
                        result.errorMessage = "Too many login attempts from this IP address. Please try again in " +
                                            std::to_string(result.backoffSeconds) + " seconds.";
                        return result;
                    }
                }
            }
            
            // Check if we need to reset based on last_attempt timeout
            if (!ipResults[0]["last_attempt"].isEmpty()) {
                std::string lastAttemptStr = ipResults[0]["last_attempt"].convert<std::string>();
                if (!lastAttemptStr.empty()) {
                    int tzd;
                    Poco::DateTime lastAttempt = Poco::DateTimeParser::parse(
                        Poco::DateTimeFormat::ISO8601_FORMAT,
                        lastAttemptStr,
                        tzd
                    );
                    
                    Poco::Timespan timeSinceLastAttempt = now - lastAttempt;
                    if (timeSinceLastAttempt.totalSeconds() >= _resetTimeout) {
                        // Reset timeout has passed, treat as no attempts
                        ipAttemptCount = 0;
                    }
                }
            }
        }
        
        // Check username-based rate limit
        int usernameAttemptCount = 0;
        Poco::DateTime usernameLockedUntil;
        
        if (!username.empty()) {
            std::string usernameSql = "SELECT attempt_count, last_attempt, locked_until "
                                     "FROM login_attempts WHERE username = ?";
            std::vector<Poco::Dynamic::Var> usernameParams;
            usernameParams.push_back(username);
            
            auto usernameResults = _db->query(usernameSql, usernameParams);
            
            if (!usernameResults.empty()) {
                usernameAttemptCount = usernameResults[0]["attempt_count"].convert<int>();
                
                // Check if locked_until is set and still in effect
                if (!usernameResults[0]["locked_until"].isEmpty()) {
                    std::string lockedUntilStr = usernameResults[0]["locked_until"].convert<std::string>();
                    if (!lockedUntilStr.empty()) {
                        int tzd;
                        usernameLockedUntil = Poco::DateTimeParser::parse(
                            Poco::DateTimeFormat::ISO8601_FORMAT,
                            lockedUntilStr,
                            tzd
                        );
                        
                        if (usernameLockedUntil > now) {
                            // Still locked
                            Poco::Timespan remaining = usernameLockedUntil - now;
                            result.allowed = false;
                            result.attemptsRemaining = 0;
                            result.backoffSeconds = static_cast<int>(remaining.totalSeconds());
                            result.errorMessage = "Too many login attempts for this username. Please try again in " +
                                                std::to_string(result.backoffSeconds) + " seconds.";
                            return result;
                        }
                    }
                }
                
                // Check if we need to reset based on last_attempt timeout
                if (!usernameResults[0]["last_attempt"].isEmpty()) {
                    std::string lastAttemptStr = usernameResults[0]["last_attempt"].convert<std::string>();
                    if (!lastAttemptStr.empty()) {
                        int tzd;
                        Poco::DateTime lastAttempt = Poco::DateTimeParser::parse(
                            Poco::DateTimeFormat::ISO8601_FORMAT,
                            lastAttemptStr,
                            tzd
                        );
                        
                        Poco::Timespan timeSinceLastAttempt = now - lastAttempt;
                        if (timeSinceLastAttempt.totalSeconds() >= _resetTimeout) {
                            // Reset timeout has passed, treat as no attempts
                            usernameAttemptCount = 0;
                        }
                    }
                }
            }
        }
        
        // Use the higher of the two attempt counts
        int maxAttemptCount = std::max(ipAttemptCount, usernameAttemptCount);
        
        if (maxAttemptCount >= _maxAttempts) {
            // Calculate backoff
            int backoff = calculateBackoff(maxAttemptCount);
            result.allowed = false;
            result.attemptsRemaining = 0;
            result.backoffSeconds = backoff;
            result.errorMessage = "Too many login attempts. Please try again in " +
                                std::to_string(backoff) + " seconds.";
        } else {
            result.attemptsRemaining = _maxAttempts - maxAttemptCount;
        }
        
        return result;
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to check rate limit: " + std::string(e.what()));
    }
}

void RateLimiter::recordFailure(const std::string& ipAddress, const std::string& username) {
    try {
        Poco::DateTime now;
        std::string nowStr = Poco::DateTimeFormatter::format(now, Poco::DateTimeFormat::ISO8601_FORMAT);
        
        // Record failure for IP address
        std::string ipCheckSql = "SELECT id, attempt_count FROM login_attempts WHERE ip_address = ?";
        std::vector<Poco::Dynamic::Var> ipCheckParams;
        ipCheckParams.push_back(ipAddress);
        
        auto ipResults = _db->query(ipCheckSql, ipCheckParams);
        
        if (ipResults.empty()) {
            // Insert new record
            std::string ipInsertSql = "INSERT INTO login_attempts (ip_address, username, attempt_count, last_attempt) "
                                     "VALUES (?, ?, 1, ?)";
            std::vector<Poco::Dynamic::Var> ipInsertParams;
            ipInsertParams.push_back(ipAddress);
            ipInsertParams.push_back(username.empty() ? Poco::Dynamic::Var() : username);
            ipInsertParams.push_back(nowStr);
            
            _db->execute(ipInsertSql, ipInsertParams);
        } else {
            // Update existing record
            int attemptCount = ipResults[0]["attempt_count"].convert<int>();
            attemptCount++;
            
            // Calculate backoff if threshold exceeded
            std::string ipUpdateSql;
            std::vector<Poco::Dynamic::Var> ipUpdateParams;
            
            if (attemptCount >= _maxAttempts) {
                int backoff = calculateBackoff(attemptCount);
                Poco::DateTime lockedUntil = now + Poco::Timespan(backoff, 0);
                std::string lockedUntilStr = Poco::DateTimeFormatter::format(
                    lockedUntil,
                    Poco::DateTimeFormat::ISO8601_FORMAT
                );
                
                ipUpdateSql = "UPDATE login_attempts SET attempt_count = ?, last_attempt = ?, "
                             "locked_until = ? WHERE ip_address = ?";
                ipUpdateParams.push_back(attemptCount);
                ipUpdateParams.push_back(nowStr);
                ipUpdateParams.push_back(lockedUntilStr);
                ipUpdateParams.push_back(ipAddress);
            } else {
                ipUpdateSql = "UPDATE login_attempts SET attempt_count = ?, last_attempt = ? "
                             "WHERE ip_address = ?";
                ipUpdateParams.push_back(attemptCount);
                ipUpdateParams.push_back(nowStr);
                ipUpdateParams.push_back(ipAddress);
            }
            
            _db->execute(ipUpdateSql, ipUpdateParams);
        }
        
        // Record failure for username (if provided)
        if (!username.empty()) {
            std::string usernameCheckSql = "SELECT id, attempt_count FROM login_attempts WHERE username = ?";
            std::vector<Poco::Dynamic::Var> usernameCheckParams;
            usernameCheckParams.push_back(username);
            
            auto usernameResults = _db->query(usernameCheckSql, usernameCheckParams);
            
            if (usernameResults.empty()) {
                // Insert new record
                std::string usernameInsertSql = "INSERT INTO login_attempts (ip_address, username, attempt_count, last_attempt) "
                                               "VALUES (?, ?, 1, ?)";
                std::vector<Poco::Dynamic::Var> usernameInsertParams;
                usernameInsertParams.push_back(ipAddress);
                usernameInsertParams.push_back(username);
                usernameInsertParams.push_back(nowStr);
                
                _db->execute(usernameInsertSql, usernameInsertParams);
            } else {
                // Update existing record
                int attemptCount = usernameResults[0]["attempt_count"].convert<int>();
                attemptCount++;
                
                // Calculate backoff if threshold exceeded
                std::string usernameUpdateSql;
                std::vector<Poco::Dynamic::Var> usernameUpdateParams;
                
                if (attemptCount >= _maxAttempts) {
                    int backoff = calculateBackoff(attemptCount);
                    Poco::DateTime lockedUntil = now + Poco::Timespan(backoff, 0);
                    std::string lockedUntilStr = Poco::DateTimeFormatter::format(
                        lockedUntil,
                        Poco::DateTimeFormat::ISO8601_FORMAT
                    );
                    
                    usernameUpdateSql = "UPDATE login_attempts SET attempt_count = ?, last_attempt = ?, "
                                       "locked_until = ? WHERE username = ?";
                    usernameUpdateParams.push_back(attemptCount);
                    usernameUpdateParams.push_back(nowStr);
                    usernameUpdateParams.push_back(lockedUntilStr);
                    usernameUpdateParams.push_back(username);
                } else {
                    usernameUpdateSql = "UPDATE login_attempts SET attempt_count = ?, last_attempt = ? "
                                       "WHERE username = ?";
                    usernameUpdateParams.push_back(attemptCount);
                    usernameUpdateParams.push_back(nowStr);
                    usernameUpdateParams.push_back(username);
                }
                
                _db->execute(usernameUpdateSql, usernameUpdateParams);
            }
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to record failure: " + std::string(e.what()));
    }
}

void RateLimiter::resetCounters(const std::string& ipAddress, const std::string& username) {
    try {
        // Reset IP-based counter
        std::string ipSql = "DELETE FROM login_attempts WHERE ip_address = ?";
        std::vector<Poco::Dynamic::Var> ipParams;
        ipParams.push_back(ipAddress);
        _db->execute(ipSql, ipParams);
        
        // Reset username-based counter (if provided)
        if (!username.empty()) {
            std::string usernameSql = "DELETE FROM login_attempts WHERE username = ?";
            std::vector<Poco::Dynamic::Var> usernameParams;
            usernameParams.push_back(username);
            _db->execute(usernameSql, usernameParams);
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to reset counters: " + std::string(e.what()));
    }
}

void RateLimiter::cleanupExpiredRecords() {
    try {
        Poco::DateTime now;
        Poco::DateTime cutoffTime = now - Poco::Timespan(_resetTimeout, 0);
        std::string cutoffStr = Poco::DateTimeFormatter::format(
            cutoffTime,
            Poco::DateTimeFormat::ISO8601_FORMAT
        );
        
        std::string sql = "DELETE FROM login_attempts WHERE last_attempt < ?";
        std::vector<Poco::Dynamic::Var> params;
        params.push_back(cutoffStr);
        
        _db->execute(sql, params);
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to cleanup expired records: " + std::string(e.what()));
    }
}

int RateLimiter::calculateBackoff(int attemptCount) {
    if (attemptCount < _maxAttempts) {
        return 0;
    }
    
    int excessAttempts = attemptCount - _maxAttempts + 1;
    
    if (_backoffStrategy == "linear") {
        // Linear backoff: 60 seconds per excess attempt
        return excessAttempts * 60;
    } else {
        // Exponential backoff: 2^(excessAttempts) * 30 seconds, capped at 1 hour
        int backoff = static_cast<int>(std::pow(2, excessAttempts) * 30);
        return std::min(backoff, 3600);  // Cap at 1 hour
    }
}
