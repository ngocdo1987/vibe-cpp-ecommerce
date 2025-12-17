#ifndef ROUTER_H
#define ROUTER_H

#include <string>
#include <vector>
#include <map>
#include <regex>
#include <memory>
#include <functional>

// Forward declarations
namespace PocoWebFramework {
    class Request;
    class Response;
}

// Type alias for middleware function
using MiddlewareFunction = std::function<bool(PocoWebFramework::Request&, PocoWebFramework::Response&)>;

/**
 * Route structure representing a registered route in the routing system.
 * 
 * A Route maps an HTTP method and URL pattern to a controller and action method.
 * It supports parameterized routes with placeholders (e.g., /users/:id).
 */
struct Route {
    std::string method;                      // HTTP method (GET, POST, PUT, DELETE, etc.)
    std::regex pattern;                      // Compiled regex pattern for URL matching
    std::string controller;                  // Controller class name to invoke
    std::string action;                      // Action method name within the controller
    std::vector<std::string> paramNames;     // Names of parameters extracted from URL
    std::vector<MiddlewareFunction> middleware; // Middleware functions to execute before controller
};

/**
 * RouteMatch structure representing the result of route matching.
 * 
 * Contains information about whether a route was matched and the details
 * needed to dispatch the request to the appropriate controller action.
 */
struct RouteMatch {
    bool matched;                            // Whether a matching route was found
    std::string controller;                  // Matched controller class name
    std::string action;                      // Matched action method name
    std::map<std::string, std::string> params; // Extracted route parameters (name -> value)
    std::vector<MiddlewareFunction> middleware; // Middleware functions to execute
};

/**
 * Router class responsible for URL routing in the web framework.
 * 
 * The Router maps incoming HTTP requests to controller actions based on
 * URL patterns and HTTP methods. It supports:
 * - Static routes (exact path matching)
 * - Parameterized routes with placeholders (e.g., /users/:id)
 * - HTTP method constraints (GET, POST, PUT, DELETE, etc.)
 * - Default route and custom 404 handlers
 * 
 * Routes are matched in the order they are registered, with the first
 * matching route being selected.
 */
class Router {
public:
    /**
     * Register a new route with the router.
     * 
     * Converts URL patterns with parameter placeholders (e.g., :id, :name)
     * into compiled regex patterns for efficient matching.
     * 
     * @param method HTTP method (GET, POST, PUT, DELETE, etc.)
     * @param pattern URL pattern with optional placeholders (e.g., "/users/:id")
     * @param controller Controller class name to invoke
     * @param action Action method name within the controller
     * @param middleware Optional vector of middleware functions to execute before controller
     * 
     * Requirements: 2.1, 2.2
     */
    void addRoute(const std::string& method, const std::string& pattern,
                 const std::string& controller, const std::string& action,
                 const std::vector<MiddlewareFunction>& middleware = {});
    
    /**
     * Set the default route to use when no routes match.
     * 
     * @param controller Controller class name for default route
     * @param action Action method name for default route
     * 
     * Requirements: 2.5
     */
    void setDefaultRoute(const std::string& controller, const std::string& action);
    
    /**
     * Set a custom 404 handler for unmatched routes.
     * 
     * @param controller Controller class name for 404 handler
     * @param action Action method name for 404 handler
     * 
     * Requirements: 2.6
     */
    void set404Handler(const std::string& controller, const std::string& action);
    
    /**
     * Match an incoming request against registered routes.
     * 
     * Tests the URL against registered routes in order, returning the first match.
     * If no route matches, returns the default route or 404 handler.
     * 
     * @param method HTTP method of the request
     * @param uri Request URI to match
     * @return RouteMatch containing match result and extracted parameters
     * 
     * Requirements: 2.1, 2.2, 2.3, 2.4, 2.5
     */
    RouteMatch match(const std::string& method, const std::string& uri);
    
private:
    /**
     * Convert a URL pattern with placeholders to a regex pattern.
     * 
     * Converts patterns like "/users/:id" to regex like "^/users/([^/]+)$"
     * and extracts parameter names.
     * 
     * @param pattern URL pattern with placeholders
     * @param paramNames Output vector to store extracted parameter names
     * @return Compiled regex pattern
     */
    std::regex compilePattern(const std::string& pattern, 
                             std::vector<std::string>& paramNames);
    
    std::vector<Route> _routes;        // Registered routes in order
    Route _defaultRoute;               // Default route when no match
    Route _notFoundRoute;              // 404 handler route
    bool _hasDefaultRoute = false;     // Whether default route is set
    bool _has404Handler = false;       // Whether 404 handler is set
};

#endif // ROUTER_H
