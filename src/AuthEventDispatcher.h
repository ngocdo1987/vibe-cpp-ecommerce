#ifndef AUTHEVENTDISPATCHER_H
#define AUTHEVENTDISPATCHER_H

#include <functional>
#include <vector>
#include <map>
#include <memory>
#include "AuthEvent.h"
#include "Logger.h"

namespace PocoWebFramework {

/**
 * AuthEventHandler type
 * 
 * A function that handles authentication events.
 * Handlers receive AuthEventData containing all relevant event information.
 */
using AuthEventHandler = std::function<void(const AuthEventData&)>;

/**
 * AuthEventDispatcher class
 * 
 * Manages registration and dispatching of authentication event handlers.
 * This class provides a hook system that allows custom code to execute
 * during the authentication lifecycle.
 * 
 * Features:
 * - Register multiple handlers for each event type
 * - Dispatch events to all registered handlers
 * - Exception isolation: handler failures don't affect other handlers
 * - Automatic logging of handler exceptions
 * 
 * Example usage:
 * @code
 * auto dispatcher = std::make_shared<AuthEventDispatcher>(logger);
 * 
 * // Register a handler for successful logins
 * dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
 *     std::cout << "User " << data.user->getUsername() << " logged in" << std::endl;
 * });
 * 
 * // Dispatch an event
 * AuthEventData eventData(AuthEvent::LOGIN_SUCCESS, userIdentity);
 * eventData.ipAddress = "192.168.1.1";
 * dispatcher->dispatch(eventData);
 * @endcode
 * 
 * Requirements: 11.5, 11.6
 */
class AuthEventDispatcher {
public:
    /**
     * Constructor
     * 
     * @param logger Logger instance for logging handler exceptions
     */
    explicit AuthEventDispatcher(std::shared_ptr<Logger> logger);
    
    /**
     * Register an event handler
     * 
     * Registers a handler function to be invoked when the specified
     * event type is dispatched. Multiple handlers can be registered
     * for the same event type.
     * 
     * @param event The event type to handle
     * @param handler The handler function to invoke
     * 
     * Example:
     * @code
     * dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [](const AuthEventData& data) {
     *     // Log failed login attempt
     *     logFailedAttempt(data.metadata["username"], data.ipAddress);
     * });
     * @endcode
     */
    void registerHandler(AuthEvent event, AuthEventHandler handler);
    
    /**
     * Dispatch an event to all registered handlers
     * 
     * Invokes all handlers registered for the event type specified in
     * the event data. If a handler throws an exception, the exception
     * is caught, logged, and other handlers continue to execute.
     * 
     * This ensures that a failing handler does not prevent other handlers
     * from executing, maintaining system stability.
     * 
     * @param eventData The event data to pass to handlers
     * 
     * Example:
     * @code
     * AuthEventData eventData(AuthEvent::ACCOUNT_LOCKED, userIdentity);
     * eventData.ipAddress = "192.168.1.1";
     * eventData.metadata["locked_until"] = "2024-12-17T10:30:00Z";
     * dispatcher->dispatch(eventData);
     * @endcode
     */
    void dispatch(const AuthEventData& eventData);
    
private:
    /**
     * Map of event types to their registered handlers
     * Each event type can have multiple handlers
     */
    std::map<AuthEvent, std::vector<AuthEventHandler>> _handlers;
    
    /**
     * Logger for recording handler exceptions
     */
    std::shared_ptr<Logger> _logger;
    
    /**
     * Convert AuthEvent enum to string for logging
     * 
     * @param event The event type
     * @return String representation of the event
     */
    std::string eventToString(AuthEvent event) const;
};

} // namespace PocoWebFramework

#endif // AUTHEVENTDISPATCHER_H
