#ifndef FRONTCONTROLLER_H
#define FRONTCONTROLLER_H

#include <Poco/Net/HTTPRequestHandler.h>
#include <Poco/Net/HTTPServerRequest.h>
#include <Poco/Net/HTTPServerResponse.h>
#include <memory>
#include <string>
#include <map>
#include <functional>

// Forward declarations
class Router;
class ServiceContainer;

namespace PocoWebFramework {
    class ErrorHandler;
    class Request;
    class Response;
    class BaseController;
}

// Type alias for controller factory function
using ControllerFactory = std::function<std::shared_ptr<PocoWebFramework::BaseController>(
    std::shared_ptr<PocoWebFramework::Request>,
    std::shared_ptr<PocoWebFramework::Response>,
    std::shared_ptr<ServiceContainer>
)>;

// Type alias for action method function
using ActionMethod = std::function<void(
    PocoWebFramework::BaseController*,
    const std::map<std::string, std::string>&
)>;

/**
 * FrontController - Central entry point for all HTTP requests
 * 
 * Implements the Front Controller pattern where all HTTP requests flow through
 * a single handler that coordinates routing, controller invocation, and response
 * generation. This class:
 * - Receives all incoming HTTP requests from Poco HTTPServer
 * - Initializes request context (session, input, etc.)
 * - Delegates to Router for URL matching
 * - Instantiates and invokes matched controller actions
 * - Handles exceptions and error responses
 * - Sends HTTP response back to client
 * 
 * Requirements: 1.2, 1.3, 1.4, 1.5
 */
class FrontController : public Poco::Net::HTTPRequestHandler {
public:
    /**
     * Constructor
     * @param router Shared pointer to Router instance for URL matching
     * @param container Shared pointer to ServiceContainer for dependency injection
     */
    FrontController(std::shared_ptr<Router> router,
                   std::shared_ptr<ServiceContainer> container);
    
    /**
     * Virtual destructor for proper cleanup
     */
    virtual ~FrontController() = default;
    
    /**
     * Main request handling method (from Poco::Net::HTTPRequestHandler)
     * This is the entry point for all HTTP requests
     * 
     * @param request Poco HTTP server request
     * @param response Poco HTTP server response
     * 
     * Requirements: 1.2, 1.3, 1.4, 1.5
     */
    void handleRequest(Poco::Net::HTTPServerRequest& request,
                      Poco::Net::HTTPServerResponse& response) override;
    
    /**
     * Set the router instance
     * @param router Shared pointer to Router
     */
    void setRouter(std::shared_ptr<Router> router);
    
    /**
     * Set the service container instance
     * @param container Shared pointer to ServiceContainer
     */
    void setServiceContainer(std::shared_ptr<ServiceContainer> container);
    
    /**
     * Register a controller factory
     * Allows applications to register custom controllers
     * 
     * @param controllerName Name of the controller
     * @param factory Factory function that creates controller instances
     */
    void registerController(const std::string& controllerName, ControllerFactory factory);
    
    /**
     * Register an action method for a controller
     * Allows applications to register controller action methods
     * 
     * @param controllerName Name of the controller
     * @param actionName Name of the action method
     * @param action Function that invokes the action method
     */
    void registerAction(const std::string& controllerName,
                       const std::string& actionName,
                       ActionMethod action);

private:
    /**
     * Invoke a controller action method
     * Instantiates the controller and calls the specified action method
     * 
     * @param controllerName Name of the controller class
     * @param actionName Name of the action method
     * @param params Route parameters extracted from URL
     * @param request Wrapped request object
     * @param response Wrapped response object
     */
    void invokeController(const std::string& controllerName,
                         const std::string& actionName,
                         const std::map<std::string, std::string>& params,
                         std::shared_ptr<PocoWebFramework::Request> request,
                         std::shared_ptr<PocoWebFramework::Response> response);
    
    /**
     * Create a controller instance by name
     * This is a factory method that instantiates controllers based on their name
     * 
     * @param controllerName Name of the controller class
     * @param request Wrapped request object
     * @param response Wrapped response object
     * @return Shared pointer to the instantiated controller
     */
    std::shared_ptr<PocoWebFramework::BaseController> createController(
        const std::string& controllerName,
        std::shared_ptr<PocoWebFramework::Request> request,
        std::shared_ptr<PocoWebFramework::Response> response);
    
    std::shared_ptr<Router> _router;
    std::shared_ptr<ServiceContainer> _container;
    
    // Controller registry
    std::map<std::string, ControllerFactory> _controllerFactories;
    
    // Action method registry
    std::map<std::string, std::map<std::string, ActionMethod>> _actionMethods;
};

#endif // FRONTCONTROLLER_H
