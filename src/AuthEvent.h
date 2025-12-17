#ifndef AUTHEVENT_H
#define AUTHEVENT_H

#include <string>
#include <map>
#include <memory>
#include <Poco/DateTime.h>
#include "UserIdentity.h"

/**
 * AuthEvent enumeration
 * 
 * Defines the types of authentication events that can be triggered
 * during the authentication lifecycle. These events allow custom
 * handlers to be registered for logging, auditing, and business logic.
 */
enum class AuthEvent {
    /**
     * Triggered when a user successfully logs in
     * Event data includes user identity and request details
     */
    LOGIN_SUCCESS,
    
    /**
     * Triggered when a login attempt fails
     * Event data includes attempt details (username, IP, reason)
     */
    LOGIN_FAILURE,
    
    /**
     * Triggered when a user logs out
     * Event data includes user identity
     */
    LOGOUT,
    
    /**
     * Triggered when an account is locked due to failed attempts
     * Event data includes user identity and lock details
     */
    ACCOUNT_LOCKED,
    
    /**
     * Triggered when a user's password is changed
     * Event data includes user identity
     */
    PASSWORD_CHANGED,
    
    /**
     * Triggered when a remember-me token is used for authentication
     * Event data includes user identity and token details
     */
    REMEMBER_ME_USED
};

/**
 * AuthEventData structure
 * 
 * Contains all relevant information about an authentication event.
 * This data is passed to event handlers when events are triggered.
 * 
 * The structure includes:
 * - Event type
 * - User identity (may be null for failed login attempts)
 * - Request context (IP address, user agent)
 * - Additional metadata specific to the event
 * - Timestamp of the event
 */
struct AuthEventData {
    /**
     * The type of authentication event
     */
    AuthEvent event;
    
    /**
     * The user identity associated with the event
     * May be nullptr for events like LOGIN_FAILURE where user is not authenticated
     */
    std::shared_ptr<UserIdentity> user;
    
    /**
     * The IP address from which the request originated
     */
    std::string ipAddress;
    
    /**
     * The user agent string from the request
     */
    std::string userAgent;
    
    /**
     * Additional metadata specific to the event
     * 
     * Examples:
     * - For LOGIN_FAILURE: {"reason": "invalid_password", "username": "john"}
     * - For ACCOUNT_LOCKED: {"locked_until": "2024-12-17T10:30:00Z", "reason": "too_many_attempts"}
     * - For REMEMBER_ME_USED: {"token_id": "123"}
     */
    std::map<std::string, std::string> metadata;
    
    /**
     * The timestamp when the event occurred
     */
    Poco::DateTime timestamp;
    
    /**
     * Default constructor
     * Initializes timestamp to current time
     */
    AuthEventData() : timestamp() {}
    
    /**
     * Constructor with event type
     * 
     * @param eventType The type of authentication event
     */
    explicit AuthEventData(AuthEvent eventType) 
        : event(eventType), timestamp() {}
    
    /**
     * Constructor with event type and user
     * 
     * @param eventType The type of authentication event
     * @param userIdentity The user identity associated with the event
     */
    AuthEventData(AuthEvent eventType, std::shared_ptr<UserIdentity> userIdentity)
        : event(eventType), user(userIdentity), timestamp() {}
};

#endif // AUTHEVENT_H
