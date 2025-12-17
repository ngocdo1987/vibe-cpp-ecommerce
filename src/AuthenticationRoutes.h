#ifndef AUTHENTICATIONROUTES_H
#define AUTHENTICATIONROUTES_H

#include "Application.h"
#include "LoginController.h"
#include "Request.h"
#include "Response.h"
#include "ServiceContainer.h"
#include <memory>
#include <map>
#include <string>

namespace PocoWebFramework {

/**
 * Register authentication routes with the application
 * 
 * This function registers the following routes:
 * - GET /login - Display login form (LoginController::showLoginForm)
 * - POST /login - Process login request (LoginController::processLogin)
 * - POST /logout - Process logout request (LoginController::processLogout)
 * 
 * Requirements: 3.1, 5.4
 * 
 * @param app Application instance to register routes with
 */
inline void registerAuthenticationRoutes(Application& app) {
    // Register authentication routes
    app.route("GET", "/login", "LoginController", "showLoginForm");
    app.route("POST", "/login", "LoginController", "processLogin");
    app.route("POST", "/logout", "LoginController", "processLogout");
}

/**
 * Register LoginController factory and actions with the application
 * 
 * This function registers the LoginController factory and all its action methods
 * so they can be invoked by the FrontController when routes are matched.
 * 
 * Requirements: 3.1, 5.4
 * 
 * @param app Application instance to register controller with
 */
inline void registerLoginController(Application& app) {
    // Register LoginController factory
    app.registerController("LoginController",
        [](std::shared_ptr<void> req, std::shared_ptr<void> res,
           std::shared_ptr<ServiceContainer> container) -> std::shared_ptr<void> {
            auto request = std::static_pointer_cast<Request>(req);
            auto response = std::static_pointer_cast<Response>(res);
            return std::make_shared<LoginController>(request, response, container);
        });
    
    // Register showLoginForm action
    app.registerAction("LoginController", "showLoginForm",
        [](void* controller, const std::map<std::string, std::string>& params) {
            static_cast<LoginController*>(controller)->showLoginForm(params);
        });
    
    // Register processLogin action
    app.registerAction("LoginController", "processLogin",
        [](void* controller, const std::map<std::string, std::string>& params) {
            static_cast<LoginController*>(controller)->processLogin(params);
        });
    
    // Register processLogout action
    app.registerAction("LoginController", "processLogout",
        [](void* controller, const std::map<std::string, std::string>& params) {
            static_cast<LoginController*>(controller)->processLogout(params);
        });
}

/**
 * Register all authentication components (routes and controllers)
 * 
 * This is a convenience function that calls both registerAuthenticationRoutes
 * and registerLoginController.
 * 
 * Requirements: 3.1, 5.4
 * 
 * @param app Application instance to register with
 */
inline void registerAuthentication(Application& app) {
    registerLoginController(app);
    registerAuthenticationRoutes(app);
}

} // namespace PocoWebFramework

#endif // AUTHENTICATIONROUTES_H
