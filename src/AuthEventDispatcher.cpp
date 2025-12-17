#include "AuthEventDispatcher.h"
#include <exception>
#include <stdexcept>

namespace PocoWebFramework {

AuthEventDispatcher::AuthEventDispatcher(std::shared_ptr<Logger> logger)
    : _logger(logger) {
    if (!logger) {
        throw std::invalid_argument("Logger cannot be null");
    }
}

void AuthEventDispatcher::registerHandler(AuthEvent event, AuthEventHandler handler) {
    _handlers[event].push_back(handler);
}

void AuthEventDispatcher::dispatch(const AuthEventData& eventData) {
    // Find handlers for this event type
    auto it = _handlers.find(eventData.event);
    if (it == _handlers.end()) {
        // No handlers registered for this event
        return;
    }
    
    const std::vector<AuthEventHandler>& handlers = it->second;
    
    // Invoke all handlers, isolating exceptions
    for (size_t i = 0; i < handlers.size(); ++i) {
        try {
            handlers[i](eventData);
        } catch (const std::exception& e) {
            // Log the exception but continue with other handlers
            std::string errorMsg = "Exception in authentication event handler for event '" +
                                  eventToString(eventData.event) + "': " + e.what();
            _logger->error(errorMsg);
        } catch (...) {
            // Catch any non-standard exceptions
            std::string errorMsg = "Unknown exception in authentication event handler for event '" +
                                  eventToString(eventData.event) + "'";
            _logger->error(errorMsg);
        }
    }
}

std::string AuthEventDispatcher::eventToString(AuthEvent event) const {
    switch (event) {
        case AuthEvent::LOGIN_SUCCESS:
            return "LOGIN_SUCCESS";
        case AuthEvent::LOGIN_FAILURE:
            return "LOGIN_FAILURE";
        case AuthEvent::LOGOUT:
            return "LOGOUT";
        case AuthEvent::ACCOUNT_LOCKED:
            return "ACCOUNT_LOCKED";
        case AuthEvent::PASSWORD_CHANGED:
            return "PASSWORD_CHANGED";
        case AuthEvent::REMEMBER_ME_USED:
            return "REMEMBER_ME_USED";
        default:
            return "UNKNOWN";
    }
}

} // namespace PocoWebFramework
