#include "FrontController.h"
#include "Router.h"
#include "ServiceContainer.h"
#include "Request.h"
#include "Response.h"
#include "BaseController.h"
#include "ErrorHandler.h"
#include "SessionManager.h"
#include "InputHandler.h"
#include "Logger.h"
#include <Poco/URI.h>
#include <stdexcept>
#include <iostream>

using namespace PocoWebFramework;

FrontController::FrontController(std::shared_ptr<Router> router,
                                 std::shared_ptr<ServiceContainer> container)
    : _router(router), _container(container) {
}

void FrontController::handleRequest(Poco::Net::HTTPServerRequest& request,
                                   Poco::Net::HTTPServerResponse& response) {
    try {
        // Wrap Poco request and response objects
        auto wrappedRequest = std::make_shared<Request>(request);
        auto wrappedResponse = std::make_shared<Response>(response);
        
        // Initialize request context - InputHandler
        // InputHandler is created per-request and parses GET, POST, cookies, files
        auto inputHandler = std::make_shared<InputHandler>(request);
        
        // Initialize session manager if available
        // SessionManager should be registered in the service container
        if (_container->has("SessionManager")) {
            auto sessionManager = _container->resolve<SessionManager>("SessionManager");
            
            // Get session ID from cookie or start new session
            std::string sessionId = inputHandler->cookie("PHPSESSID", "");
            if (sessionId.empty()) {
                sessionId = sessionManager->start();
                wrappedResponse->setCookie("PHPSESSID", sessionId, 0, "/", "", false, true);
            }
        }
        
        // Delegate to Router for route matching
        // Extract URI path from request
        Poco::URI uri(request.getURI());
        std::string path = uri.getPath();
        std::string method = request.getMethod();
        
        RouteMatch match = _router->match(method, path);
        
        if (!match.matched) {
            // No route matched - return 404
            wrappedResponse->setStatus(404);
            wrappedResponse->sendHtml("<html><body><h1>404 Not Found</h1><p>The requested resource was not found.</p></body></html>");
            return;
        }
        
        // Store route parameters in request for middleware access
        wrappedRequest->setAttribute("route_params", match.params);
        
        // Execute middleware functions before controller
        for (const auto& middleware : match.middleware) {
            bool shouldContinue = middleware(*wrappedRequest, *wrappedResponse);
            if (!shouldContinue) {
                // Middleware rejected the request, stop processing
                return;
            }
        }
        
        // Instantiate and invoke matched controller action
        invokeController(match.controller, match.action, match.params,
                        wrappedRequest, wrappedResponse);
        
    } catch (const std::exception& e) {
        // Handle exceptions using ErrorHandler
        try {
            auto wrappedResponse = std::make_shared<Response>(response);
            
            if (_container->has("ErrorHandler")) {
                auto errorHandler = _container->resolve<ErrorHandler>("ErrorHandler");
                errorHandler->handleException(e, *wrappedResponse);
            } else {
                // Fallback error handling if ErrorHandler not available
                wrappedResponse->setStatus(500);
                wrappedResponse->sendHtml(
                    "<html><body><h1>500 Internal Server Error</h1><p>" +
                    std::string(e.what()) + "</p></body></html>"
                );
            }
        } catch (const std::exception& innerException) {
            // Last resort error handling
            std::cerr << "Error in error handler: " << innerException.what() << std::endl;
            response.setStatus(Poco::Net::HTTPResponse::HTTP_INTERNAL_SERVER_ERROR);
            response.setContentType("text/html");
            std::ostream& out = response.send();
            out << "<html><body><h1>500 Internal Server Error</h1></body></html>";
        }
    }
}

void FrontController::invokeController(const std::string& controllerName,
                                      const std::string& actionName,
                                      const std::map<std::string, std::string>& params,
                                      std::shared_ptr<Request> request,
                                      std::shared_ptr<Response> response) {
    // Create controller instance
    auto controller = createController(controllerName, request, response);
    
    if (!controller) {
        throw std::runtime_error("Failed to create controller: " + controllerName);
    }
    
    // Look up the action method
    auto controllerIt = _actionMethods.find(controllerName);
    if (controllerIt == _actionMethods.end()) {
        throw std::runtime_error("Controller not registered: " + controllerName);
    }
    
    auto actionIt = controllerIt->second.find(actionName);
    if (actionIt == controllerIt->second.end()) {
        throw std::runtime_error(
            "Action not registered: " + controllerName + "::" + actionName
        );
    }
    
    // Invoke the action method with route parameters
    ActionMethod action = actionIt->second;
    action(controller.get(), params);
}

std::shared_ptr<BaseController> FrontController::createController(
    const std::string& controllerName,
    std::shared_ptr<Request> request,
    std::shared_ptr<Response> response) {
    
    // Look up the controller factory
    auto it = _controllerFactories.find(controllerName);
    if (it != _controllerFactories.end()) {
        // Use registered factory
        return it->second(request, response, _container);
    }
    
    // Fallback: create a basic BaseController instance
    // This allows the framework to work even without explicit registration
    return std::make_shared<BaseController>(request, response, _container);
}

void FrontController::setRouter(std::shared_ptr<Router> router) {
    _router = router;
}

void FrontController::setServiceContainer(std::shared_ptr<ServiceContainer> container) {
    _container = container;
}

void FrontController::registerController(const std::string& controllerName,
                                         ControllerFactory factory) {
    _controllerFactories[controllerName] = factory;
}

void FrontController::registerAction(const std::string& controllerName,
                                     const std::string& actionName,
                                     ActionMethod action) {
    _actionMethods[controllerName][actionName] = action;
}
