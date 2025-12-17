#include "Router.h"
#include <sstream>

void Router::addRoute(const std::string& method, const std::string& pattern,
                     const std::string& controller, const std::string& action,
                     const std::vector<MiddlewareFunction>& middleware) {
    Route route;
    route.method = method;
    route.controller = controller;
    route.action = action;
    route.middleware = middleware;
    
    // Compile the pattern and extract parameter names
    route.pattern = compilePattern(pattern, route.paramNames);
    
    // Add to routes vector
    _routes.push_back(route);
}

void Router::setDefaultRoute(const std::string& controller, const std::string& action) {
    _defaultRoute.method = "";  // Default route matches any method
    _defaultRoute.controller = controller;
    _defaultRoute.action = action;
    _defaultRoute.paramNames.clear();
    _hasDefaultRoute = true;
}

void Router::set404Handler(const std::string& controller, const std::string& action) {
    _notFoundRoute.method = "";  // 404 handler matches any method
    _notFoundRoute.controller = controller;
    _notFoundRoute.action = action;
    _notFoundRoute.paramNames.clear();
    _has404Handler = true;
}

RouteMatch Router::match(const std::string& method, const std::string& uri) {
    RouteMatch result;
    result.matched = false;
    
    // Try to match against registered routes in order
    for (const auto& route : _routes) {
        // Check HTTP method constraint
        if (route.method != method) {
            continue;
        }
        
        // Try to match the URI against the route pattern
        std::smatch matches;
        if (std::regex_match(uri, matches, route.pattern)) {
            // Route matched!
            result.matched = true;
            result.controller = route.controller;
            result.action = route.action;
            result.middleware = route.middleware;
            
            // Extract parameters from capture groups
            // matches[0] is the full match, matches[1..n] are capture groups
            for (size_t i = 0; i < route.paramNames.size() && i + 1 < matches.size(); ++i) {
                result.params[route.paramNames[i]] = matches[i + 1].str();
            }
            
            return result;
        }
    }
    
    // No route matched - check for default route or 404 handler
    if (_has404Handler) {
        result.matched = true;
        result.controller = _notFoundRoute.controller;
        result.action = _notFoundRoute.action;
    } else if (_hasDefaultRoute) {
        result.matched = true;
        result.controller = _defaultRoute.controller;
        result.action = _defaultRoute.action;
    }
    
    return result;
}

std::regex Router::compilePattern(const std::string& pattern, 
                                 std::vector<std::string>& paramNames) {
    paramNames.clear();
    
    std::string regexPattern = "^";
    std::string::size_type pos = 0;
    
    while (pos < pattern.length()) {
        // Look for parameter placeholder starting with ':'
        std::string::size_type colonPos = pattern.find(':', pos);
        
        if (colonPos == std::string::npos) {
            // No more parameters, add the rest of the pattern literally
            std::string remaining = pattern.substr(pos);
            // Escape special regex characters
            for (char c : remaining) {
                if (c == '.' || c == '+' || c == '*' || c == '?' || 
                    c == '^' || c == '$' || c == '(' || c == ')' || 
                    c == '[' || c == ']' || c == '{' || c == '}' || 
                    c == '|' || c == '\\') {
                    regexPattern += '\\';
                }
                regexPattern += c;
            }
            break;
        }
        
        // Add the literal part before the parameter
        std::string literal = pattern.substr(pos, colonPos - pos);
        for (char c : literal) {
            if (c == '.' || c == '+' || c == '*' || c == '?' || 
                c == '^' || c == '$' || c == '(' || c == ')' || 
                c == '[' || c == ']' || c == '{' || c == '}' || 
                c == '|' || c == '\\') {
                regexPattern += '\\';
            }
            regexPattern += c;
        }
        
        // Extract parameter name
        std::string::size_type paramStart = colonPos + 1;
        std::string::size_type paramEnd = paramStart;
        
        // Parameter name continues until we hit a non-alphanumeric character (except underscore)
        while (paramEnd < pattern.length() && 
               (std::isalnum(pattern[paramEnd]) || pattern[paramEnd] == '_')) {
            ++paramEnd;
        }
        
        std::string paramName = pattern.substr(paramStart, paramEnd - paramStart);
        paramNames.push_back(paramName);
        
        // Add a capture group for the parameter
        // Match any characters except '/' (path separator)
        regexPattern += "([^/]+)";
        
        pos = paramEnd;
    }
    
    regexPattern += "$";
    
    return std::regex(regexPattern);
}
