#ifndef APPLICATION_H
#define APPLICATION_H

#include <Poco/Net/HTTPServer.h>
#include <Poco/Net/HTTPRequestHandlerFactory.h>
#include <Poco/Net/HTTPServerParams.h>
#include <Poco/Net/ServerSocket.h>
#include <memory>
#include <string>
#include <functional>

// Forward declarations
class Router;
class ServiceContainer;
class FrontController;

namespace PocoWebFramework {
    class Logger;
    class ErrorHandler;
    class ViewEngine;
    class SessionManager;
}

/**
 * FrontControllerFactory - Factory for creating FrontController instances
 * 
 * Implements Poco's HTTPRequestHandlerFactory interface to create
 * FrontController instances for each incoming HTTP request.
 */
class FrontControllerFactory : public Poco::Net::HTTPRequestHandlerFactory {
public:
    /**
     * Constructor
     * @param router Shared pointer to Router instance
     * @param container Shared pointer to ServiceContainer instance
     */
    FrontControllerFactory(std::shared_ptr<Router> router,
                          std::shared_ptr<ServiceContainer> container);
    
    /**
     * Create a new request handler for an incoming request
     * @param request The incoming HTTP request
     * @return New FrontController instance
     */
    Poco::Net::HTTPRequestHandler* createRequestHandler(
        const Poco::Net::HTTPServerRequest& request) override;
    
private:
    std::shared_ptr<Router> _router;
    std::shared_ptr<ServiceContainer> _container;
};

/**
 * Application - Main application class for the Poco Web Framework
 * 
 * Provides initialization, configuration, service setup, route registration,
 * and server lifecycle management. This is the main entry point for
 * applications built with the framework.
 * 
 * Typical usage:
 * ```cpp
 * Application app;
 * app.initialize("config/app.yaml", "development");
 * 
 * // Register routes
 * app.route("GET", "/", "HomeController", "index");
 * app.route("GET", "/users/:id", "UserController", "show");
 * 
 * // Register controllers
 * app.registerController("HomeController", [](auto req, auto res, auto container) {
 *     return std::make_shared<HomeController>(req, res, container);
 * });
 * 
 * // Start the server
 * app.start();
 * 
 * // ... application runs ...
 * 
 * // Stop the server
 * app.stop();
 * ```
 */
class Application {
public:
    /**
     * Constructor
     */
    Application();
    
    /**
     * Destructor - ensures server is stopped
     */
    ~Application();
    
    /**
     * Initialize the application
     * Loads configuration, sets up services, and prepares the framework
     * 
     * @param configPath Path to the base configuration file
     * @param environment Environment name (e.g., "development", "production")
     * 
     * Requirements: 6.1, 6.2, 6.3
     */
    void initialize(const std::string& configPath, const std::string& environment = "");
    
    /**
     * Register a route with the router
     * 
     * @param method HTTP method (GET, POST, PUT, DELETE, etc.)
     * @param pattern URL pattern with optional placeholders (e.g., "/users/:id")
     * @param controller Controller class name
     * @param action Action method name
     * @param middleware Optional vector of middleware functions to execute before controller
     * 
     * Requirements: 2.1, 2.2
     */
    void route(const std::string& method, const std::string& pattern,
               const std::string& controller, const std::string& action,
               const std::vector<MiddlewareFunction>& middleware = {});
    
    /**
     * Set the default route
     * 
     * @param controller Controller class name for default route
     * @param action Action method name for default route
     * 
     * Requirements: 2.5
     */
    void setDefaultRoute(const std::string& controller, const std::string& action);
    
    /**
     * Set a custom 404 handler
     * 
     * @param controller Controller class name for 404 handler
     * @param action Action method name for 404 handler
     * 
     * Requirements: 2.6
     */
    void set404Handler(const std::string& controller, const std::string& action);
    
    /**
     * Register a controller factory
     * 
     * @param controllerName Name of the controller
     * @param factory Factory function that creates controller instances
     */
    void registerController(const std::string& controllerName,
                           std::function<std::shared_ptr<void>(
                               std::shared_ptr<void>,
                               std::shared_ptr<void>,
                               std::shared_ptr<ServiceContainer>)> factory);
    
    /**
     * Register an action method for a controller
     * 
     * @param controllerName Name of the controller
     * @param actionName Name of the action method
     * @param action Function that invokes the action method
     */
    void registerAction(const std::string& controllerName,
                       const std::string& actionName,
                       std::function<void(void*, const std::map<std::string, std::string>&)> action);
    
    /**
     * Start the HTTP server
     * Creates the Poco HTTPServer and begins listening for requests
     * This method blocks until stop() is called
     * 
     * Requirements: All (server lifecycle)
     */
    void start();
    
    /**
     * Stop the HTTP server
     * Gracefully shuts down the server and cleans up resources
     * 
     * Requirements: All (server lifecycle)
     */
    void stop();
    
    /**
     * Check if the server is running
     * 
     * @return true if server is running, false otherwise
     */
    bool isRunning() const;
    
    /**
     * Get the router instance
     * Allows direct access to the router for advanced configuration
     * 
     * @return Shared pointer to Router
     */
    std::shared_ptr<Router> getRouter() const;
    
    /**
     * Get the service container instance
     * Allows direct access to the service container for registering services
     * 
     * @return Shared pointer to ServiceContainer
     */
    std::shared_ptr<ServiceContainer> getServiceContainer() const;
    
    /**
     * Get the logger instance
     * 
     * @return Shared pointer to Logger
     */
    std::shared_ptr<PocoWebFramework::Logger> getLogger() const;
    
    /**
     * Get the error handler instance
     * 
     * @return Shared pointer to ErrorHandler
     */
    std::shared_ptr<PocoWebFramework::ErrorHandler> getErrorHandler() const;

private:
    /**
     * Set up core framework services in the service container
     * Registers Logger, ErrorHandler, ViewEngine, SessionManager, etc.
     */
    void setupServices();
    
    /**
     * Create the HTTP server with configured parameters
     * 
     * @return Unique pointer to Poco HTTPServer
     */
    std::unique_ptr<Poco::Net::HTTPServer> createServer();
    
    /**
     * Get server parameters from configuration
     * 
     * @return Poco HTTPServerParams with configured values
     */
    Poco::Net::HTTPServerParams::Ptr getServerParams();
    
    // Core components
    std::shared_ptr<Router> _router;
    std::shared_ptr<ServiceContainer> _container;
    std::shared_ptr<PocoWebFramework::Logger> _logger;
    std::shared_ptr<PocoWebFramework::ErrorHandler> _errorHandler;
    std::shared_ptr<PocoWebFramework::ViewEngine> _viewEngine;
    std::shared_ptr<PocoWebFramework::SessionManager> _sessionManager;
    
    // Server components
    std::unique_ptr<Poco::Net::ServerSocket> _serverSocket;
    std::unique_ptr<Poco::Net::HTTPServer> _httpServer;
    
    // Configuration
    std::string _environment;
    bool _initialized;
    bool _running;
    
    // Controller and action registries (stored for FrontController)
    std::shared_ptr<FrontController> _frontControllerTemplate;
};

#endif // APPLICATION_H
