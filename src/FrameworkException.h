#ifndef FRAMEWORKEXCEPTION_H
#define FRAMEWORKEXCEPTION_H

#include <exception>
#include <string>
#include "Poco/DateTime.h"

/**
 * Base exception class for the Poco Web Framework
 * All framework exceptions inherit from this class
 */
class FrameworkException : public std::exception {
public:
    /**
     * Construct a framework exception with message and HTTP status code
     * @param message Error message describing what went wrong
     * @param statusCode HTTP status code (default: 500 Internal Server Error)
     */
    FrameworkException(const std::string& message, int statusCode = 500);
    
    /**
     * Get the error message
     * @return C-string containing the error message
     */
    const char* what() const noexcept override;
    
    /**
     * Get the HTTP status code associated with this exception
     * @return HTTP status code
     */
    int statusCode() const;

private:
    std::string _message;
    int _statusCode;
};

/**
 * Exception thrown when a requested resource is not found (404)
 */
class NotFoundException : public FrameworkException {
public:
    explicit NotFoundException(const std::string& message) 
        : FrameworkException(message, 404) {}
};

/**
 * Exception thrown when input validation fails (422)
 */
class ValidationException : public FrameworkException {
public:
    explicit ValidationException(const std::string& message) 
        : FrameworkException(message, 422) {}
};

/**
 * Exception thrown when authentication is required but not provided (401)
 */
class UnauthorizedException : public FrameworkException {
public:
    explicit UnauthorizedException(const std::string& message) 
        : FrameworkException(message, 401) {}
};

/**
 * Exception thrown when access to a resource is forbidden (403)
 */
class ForbiddenException : public FrameworkException {
public:
    explicit ForbiddenException(const std::string& message) 
        : FrameworkException(message, 403) {}
};

/**
 * Base exception class for authentication-related errors
 */
class AuthenticationException : public FrameworkException {
public:
    AuthenticationException(const std::string& message, int statusCode = 401)
        : FrameworkException(message, statusCode) {}
};

/**
 * Exception thrown when login credentials are invalid (401)
 */
class InvalidCredentialsException : public AuthenticationException {
public:
    InvalidCredentialsException() 
        : AuthenticationException("Invalid credentials", 401) {}
};

/**
 * Exception thrown when an account is locked (403)
 */
class AccountLockedException : public AuthenticationException {
public:
    explicit AccountLockedException(const Poco::DateTime& until) 
        : AuthenticationException("Account is locked", 403),
          _lockedUntil(until) {}
    
    Poco::DateTime getLockedUntil() const { return _lockedUntil; }
    
private:
    Poco::DateTime _lockedUntil;
};

/**
 * Exception thrown when an account is disabled (403)
 */
class AccountDisabledException : public AuthenticationException {
public:
    AccountDisabledException() 
        : AuthenticationException("Account is disabled", 403) {}
};

/**
 * Exception thrown when rate limit is exceeded (429)
 */
class RateLimitExceededException : public AuthenticationException {
public:
    explicit RateLimitExceededException(int retryAfterSeconds) 
        : AuthenticationException("Too many login attempts", 429),
          _retryAfter(retryAfterSeconds) {}
    
    int getRetryAfter() const { return _retryAfter; }
    
private:
    int _retryAfter;
};

/**
 * Exception thrown when CSRF token validation fails (403)
 */
class CSRFTokenMismatchException : public AuthenticationException {
public:
    CSRFTokenMismatchException() 
        : AuthenticationException("CSRF token mismatch", 403) {}
};

/**
 * Base exception class for authorization-related errors
 */
class AuthorizationException : public FrameworkException {
public:
    AuthorizationException(const std::string& message, int statusCode = 403)
        : FrameworkException(message, statusCode) {}
};

/**
 * Exception thrown when a user lacks required permissions (403)
 */
class InsufficientPermissionsException : public AuthorizationException {
public:
    explicit InsufficientPermissionsException(const std::string& permission = "") 
        : AuthorizationException("Insufficient permissions", 403),
          _permission(permission) {}
    
    std::string getPermission() const { return _permission; }
    
private:
    std::string _permission;
};

/**
 * Exception thrown when a resource is not found during authorization (404)
 */
class ResourceNotFoundException : public AuthorizationException {
public:
    ResourceNotFoundException(const std::string& resourceType, int resourceId) 
        : AuthorizationException("Resource not found", 404),
          _resourceType(resourceType),
          _resourceId(resourceId) {}
    
    std::string getResourceType() const { return _resourceType; }
    int getResourceId() const { return _resourceId; }
    
private:
    std::string _resourceType;
    int _resourceId;
};

/**
 * Exception thrown when policy evaluation fails (500)
 */
class PolicyEvaluationException : public AuthorizationException {
public:
    PolicyEvaluationException(const std::string& policyName, const std::string& error) 
        : AuthorizationException("Policy evaluation failed: " + error, 500),
          _policyName(policyName) {}
    
    std::string getPolicyName() const { return _policyName; }
    
private:
    std::string _policyName;
};

#endif // FRAMEWORKEXCEPTION_H
