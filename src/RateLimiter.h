#ifndef RATELIMITER_H
#define RATELIMITER_H

#include <string>
#include <memory>
#include "DatabaseConnection.h"

/**
 * RateLimitResult structure
 * 
 * Represents the result of a rate limit check during login attempts.
 * Contains information about whether the attempt is allowed, remaining attempts,
 * backoff duration, and error details.
 * 
 * Requirements: 9.4
 */
struct RateLimitResult {
    bool allowed;                  // True if the login attempt is allowed
    int attemptsRemaining;         // Number of attempts remaining before rate limit
    int backoffSeconds;            // Number of seconds to wait before retry (0 if allowed)
    std::string errorMessage;      // Human-readable error message (empty if allowed)
};

/**
 * RateLimiter class
 * 
 * Tracks and limits authentication attempts to prevent brute force attacks.
 * Implements rate limiting based on both IP address and username, with
 * configurable exponential or linear backoff strategies.
 * 
 * Responsibilities:
 * - Track login attempts by IP address and username
 * - Apply exponential or linear backoff after threshold exceeded
 * - Reset counters on successful login or timeout
 * - Clean up expired rate limit records
 * 
 * Requirements: 9.1, 9.2, 9.3, 9.4, 9.5, 9.6
 */
class RateLimiter {
public:
    /**
     * Constructor
     * 
     * @param db Shared pointer to DatabaseConnection for storing attempt records
     */
    RateLimiter(std::shared_ptr<DatabaseConnection> db);
    
    /**
     * Set the maximum number of allowed attempts before rate limiting
     * 
     * @param maxAttempts Maximum attempts (default: 5)
     */
    void setMaxAttempts(int maxAttempts);
    
    /**
     * Set the backoff strategy for rate limiting
     * 
     * @param strategy Backoff strategy: "linear" or "exponential" (default: "exponential")
     */
    void setBackoffStrategy(const std::string& strategy);
    
    /**
     * Set the timeout after which attempt counters are automatically reset
     * 
     * @param seconds Reset timeout in seconds (default: 900 = 15 minutes)
     */
    void setResetTimeout(int seconds);
    
    /**
     * Check if a login attempt is allowed based on rate limiting
     * 
     * This method checks both IP-based and username-based rate limits
     * and returns whether the attempt should be allowed to proceed.
     * 
     * @param ipAddress Source IP address of the login attempt
     * @param username Username being attempted
     * @return RateLimitResult with allowed status and backoff information
     * 
     * Requirements: 9.1, 9.2, 9.3, 9.4
     */
    RateLimitResult checkLimit(const std::string& ipAddress, const std::string& username);
    
    /**
     * Record a failed login attempt
     * 
     * Increments the attempt counters for both the IP address and username.
     * 
     * @param ipAddress Source IP address of the failed attempt
     * @param username Username that was attempted
     * 
     * Requirements: 9.1, 9.2
     */
    void recordFailure(const std::string& ipAddress, const std::string& username);
    
    /**
     * Reset attempt counters on successful login
     * 
     * Clears the attempt counters for both the IP address and username.
     * 
     * @param ipAddress Source IP address of the successful login
     * @param username Username that successfully logged in
     * 
     * Requirements: 9.5
     */
    void resetCounters(const std::string& ipAddress, const std::string& username);
    
    /**
     * Clean up expired rate limit records
     * 
     * Removes records that have exceeded the reset timeout period.
     * This should be called periodically to prevent database bloat.
     * 
     * Requirements: 9.6
     */
    void cleanupExpiredRecords();
    
private:
    /**
     * Calculate backoff duration based on attempt count
     * 
     * Uses the configured backoff strategy (linear or exponential)
     * to calculate how long the user must wait before retrying.
     * 
     * @param attemptCount Number of failed attempts
     * @return Backoff duration in seconds
     * 
     * Requirements: 9.3
     */
    int calculateBackoff(int attemptCount);
    
    std::shared_ptr<DatabaseConnection> _db;
    int _maxAttempts;
    std::string _backoffStrategy;
    int _resetTimeout;
};

#endif // RATELIMITER_H
