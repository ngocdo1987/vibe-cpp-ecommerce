#ifndef ERRORHANDLER_H
#define ERRORHANDLER_H

#include <string>
#include <map>
#include <memory>
#include <exception>

namespace PocoWebFramework {

// Forward declarations
class Logger;
class Response;
class ViewEngine;

/**
 * ErrorHandler - Handles exceptions and errors during request processing
 * 
 * Catches exceptions, logs error details, and renders appropriate error pages
 * based on environment (development vs production). Supports custom error pages
 * per HTTP status code.
 */
class ErrorHandler {
public:
    /**
     * Constructor
     * @param environment Environment name ("development", "production", etc.)
     * @param logger Shared pointer to Logger instance for error logging
     */
    ErrorHandler(const std::string& environment, std::shared_ptr<Logger> logger);
    
    /**
     * Handle an exception and generate appropriate error response
     * @param e The exception that was thrown
     * @param response Response object to send error response
     */
    void handleException(const std::exception& e, Response& response);
    
    /**
     * Set a custom error page template for a specific HTTP status code
     * @param statusCode HTTP status code (e.g., 404, 500)
     * @param templatePath Path to the custom error template
     */
    void setCustomErrorPage(int statusCode, const std::string& templatePath);
    
    /**
     * Set the ViewEngine for rendering custom error pages
     * @param viewEngine Shared pointer to ViewEngine instance
     */
    void setViewEngine(std::shared_ptr<ViewEngine> viewEngine);
    
    /**
     * Get the current environment
     * @return Environment string
     */
    std::string getEnvironment() const;
    
    /**
     * Check if running in development mode
     * @return true if environment is "development", false otherwise
     */
    bool isDevelopment() const;

private:
    /**
     * Render an error page with appropriate detail level based on environment
     * @param statusCode HTTP status code
     * @param message Error message
     * @param details Detailed error information (stack trace, etc.)
     * @return Rendered error page HTML
     */
    std::string renderErrorPage(int statusCode, const std::string& message, 
                                const std::string& details = "");
    
    /**
     * Render a development mode error page with full details
     * @param statusCode HTTP status code
     * @param message Error message
     * @param details Detailed error information
     * @return Rendered error page HTML
     */
    std::string renderDevelopmentError(int statusCode, const std::string& message,
                                      const std::string& details);
    
    /**
     * Render a production mode error page with generic message
     * @param statusCode HTTP status code
     * @param message Generic error message
     * @return Rendered error page HTML
     */
    std::string renderProductionError(int statusCode, const std::string& message);
    
    /**
     * Get a generic error message for a status code
     * @param statusCode HTTP status code
     * @return Generic error message appropriate for production
     */
    std::string getGenericErrorMessage(int statusCode) const;
    
    /**
     * Get the HTTP reason phrase for a status code
     * @param statusCode HTTP status code
     * @return Reason phrase (e.g., "Not Found" for 404)
     */
    std::string getStatusReason(int statusCode) const;
    
    /**
     * Escape HTML special characters for safe display
     * @param text Text to escape
     * @return HTML-escaped text
     */
    std::string escapeHtml(const std::string& text) const;
    
    std::string _environment;
    std::shared_ptr<Logger> _logger;
    std::shared_ptr<ViewEngine> _viewEngine;
    std::map<int, std::string> _customErrorPages;
};

} // namespace PocoWebFramework

#endif // ERRORHANDLER_H
