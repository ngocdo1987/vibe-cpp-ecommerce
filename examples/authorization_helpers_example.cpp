/**
 * Authorization Helpers Example
 * 
 * This example demonstrates how to use authorization helper utilities
 * in the Poco Web Framework. It shows:
 * 
 * 1. Using PermissionChecker for fluent permission checks
 * 2. Using RoutePermissionBuilder for route configuration
 * 3. Using helper functions for common patterns
 * 4. Combining helpers for clean, readable code
 */

#include "../src/Application.h"
#include "../src/BaseController.h"
#include "../src/Request.h"
#include "../src/Response.h"
#include "../src/ServiceContainer.h"
#include "../src/AuthenticationMiddleware.h"
#include "../src/AuthorizationMiddleware.h"
#include "../src/AuthorizationEngine.h"
#include "../src/AuthorizationHelpers.h"
#include "../src/UserIdentity.h"
#include <iostream>
#include <memory>

using namespace AuthorizationHelpers;

/**
 * Example controller using authorization helpers
 */
class BlogController : public BaseController {
public:
    BlogController(std::shared_ptr<Request> request,
                  std::shared_ptr<Response> response,
                  std::shared_ptr<ServiceContainer> container)
        : BaseController(request, response, container) {}
    
    /**
     * Create a new post - demonstrates PermissionChecker
     */
    void create(const std::map<std::string, std::string>& params) {
        auto user = AuthenticationMiddleware::getUser(*_request);
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        
        // Use PermissionChecker for clean permission checks
        auto checker = PermissionChecker::forUser(user, authzEngine);
        
        if (!checker.can("posts.create")) {
            _response->setStatus(403);
            _response->setBody("You don't have permission to create posts");
            return;
        }
        
        // Check if user can also publish (optional feature)
        bool canPublish = checker.can("posts.publish");
        
        _response->setContentType("application/json");
        _response->setBody(
            "{\"success\": true, \"message\": \"Post created\", "
            "\"can_publish\": " + std::string(canPublish ? "true" : "false") + "}"
        );
    }
    
    /**
     * Edit a post - demonstrates ownership checks
     */
    void edit(const std::map<std::string, std::string>& params) {
        auto user = AuthenticationMiddleware::getUser(*_request);
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto checker = PermissionChecker::forUser(user, authzEngine);
        
        int postId = std::stoi(params.at("id"));
        
        // Check ownership first
        if (!checker.owns("posts", postId)) {
            _response->setStatus(403);
            _response->setBody("You can only edit your own posts");
            return;
        }
        
        // Check permission
        if (!checker.can("posts.update")) {
            _response->setStatus(403);
            _response->setBody("You don't have permission to update posts");
            return;
        }
        
        _response->setContentType("application/json");
        _response->setBody("{\"success\": true, \"message\": \"Post updated\"}");
    }
    
    /**
     * Delete a post - demonstrates helper functions
     */
    void remove(const std::map<std::string, std::string>& params) {
        auto user = AuthenticationMiddleware::getUser(*_request);
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        
        int postId = std::stoi(params.at("id"));
        
        // Use helper function for cleaner code
        if (!canDelete(user->getId(), "posts", postId, authzEngine)) {
            _response->setStatus(403);
            _response->setBody("You cannot delete this post");
            return;
        }
        
        _response->setContentType("application/json");
        _response->setBody("{\"success\": true, \"message\": \"Post deleted\"}");
    }
    
    /**
     * Publish a post - demonstrates multiple checks
     */
    void publish(const std::map<std::string, std::string>& params) {
        auto user = AuthenticationMiddleware::getUser(*_request);
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto checker = PermissionChecker::forUser(user, authzEngine);
        
        int postId = std::stoi(params.at("id"));
        
        // Multiple checks with clear error messages
        if (!checker.owns("posts", postId)) {
            _response->setStatus(403);
            _response->setBody("You can only publish your own posts");
            return;
        }
        
        if (!checker.can("posts.publish")) {
            _response->setStatus(403);
            _response->setBody("You don't have permission to publish posts");
            return;
        }
        
        _response->setContentType("application/json");
        _response->setBody("{\"success\": true, \"message\": \"Post published\"}");
    }
};

/**
 * Admin controller using require* functions
 */
class AdminController : public BaseController {
public:
    AdminController(std::shared_ptr<Request> request,
                   std::shared_ptr<Response> response,
                   std::shared_ptr<ServiceContainer> container)
        : BaseController(request, response, container) {}
    
    /**
     * Delete user - demonstrates requireAdmin
     */
    void deleteUser(const std::map<std::string, std::string>& params) {
        auto user = AuthenticationMiddleware::getUser(*_request);
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        
        try {
            // Require admin access or throw
            requireAdmin(user->getId(), authzEngine);
            
            // Proceed with deletion
            int targetUserId = std::stoi(params.at("id"));
            
            _response->setContentType("application/json");
            _response->setBody(
                "{\"success\": true, \"message\": \"User " + 
                std::to_string(targetUserId) + " deleted\"}"
            );
            
        } catch (const InsufficientPermissionsException& e) {
            _response->setStatus(403);
            _response->setContentType("application/json");
            _response->setBody(
                "{\"success\": false, \"error\": \"Only administrators can delete users\"}"
            );
        }
    }
    
    /**
     * View sensitive data - demonstrates requirePermission
     */
    void viewSensitiveData(const std::map<std::string, std::string>& params) {
        auto user = AuthenticationMiddleware::getUser(*_request);
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        
        try {
            // Require specific permission or throw
            requirePermission(user->getId(), "data.sensitive.view", authzEngine);
            
            _response->setContentType("application/json");
            _response->setBody("{\"data\": \"Sensitive information here...\"}");
            
        } catch (const InsufficientPermissionsException& e) {
            _response->setStatus(403);
            _response->setContentType("application/json");
            _response->setBody(
                "{\"success\": false, \"error\": \"Insufficient permissions\"}"
            );
        }
    }
};

/**
 * Configure routes using RoutePermissionBuilder
 */
void configureRoutesWithBuilder(Application& app) {
    std::cout << "Configuring routes with RoutePermissionBuilder..." << std::endl;
    
    auto container = app.getServiceContainer();
    auto authzEngine = container->resolve<AuthorizationEngine>("authorizationEngine");
    auto authMiddleware = std::make_shared<AuthenticationMiddleware>(
        container->resolve<AuthenticationService>("authenticationService")
    );
    auto authzMiddleware = std::make_shared<AuthorizationMiddleware>(authzEngine);
    
    // ========== Simple Permission ==========
    
    auto createPerms = RoutePermissionBuilder()
        .require("posts.create")
        .build();
    
    authzMiddleware->setPermissions(createPerms);
    
    app.route("POST", "/posts", "BlogController", "create", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    // ========== Permission + Ownership ==========
    
    auto editPerms = RoutePermissionBuilder()
        .require("posts.update")
        .checkOwnership("posts", "id")
        .build();
    
    authzMiddleware->setPermissions(editPerms);
    
    app.route("PUT", "/posts/:id", "BlogController", "edit", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    // ========== Multiple Permissions (OR Logic) ==========
    
    auto moderatePerms = RoutePermissionBuilder()
        .requireAny({"admin.access", "moderator.access"})
        .build();
    
    authzMiddleware->setPermissions(moderatePerms);
    
    app.route("GET", "/moderate", "AdminController", "moderate", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    // ========== Permission + Policy ==========
    
    auto reportPerms = RoutePermissionBuilder()
        .require("reports.view")
        .withPolicy("business_hours")
        .build();
    
    authzMiddleware->setPermissions(reportPerms);
    
    app.route("GET", "/reports", "AdminController", "viewReports", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    // ========== Complex Configuration ==========
    
    auto complexPerms = RoutePermissionBuilder()
        .requireAny({"posts.publish", "admin.access"})
        .checkOwnership("posts", "id")
        .withPolicies({"business_hours", "ip_whitelist"})
        .build();
    
    authzMiddleware->setPermissions(complexPerms);
    
    app.route("POST", "/posts/:id/publish", "BlogController", "publish", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    std::cout << "Routes configured successfully!" << std::endl;
}

/**
 * Demonstrate PermissionChecker usage
 */
void demonstratePermissionChecker(Application& app) {
    std::cout << "\n=== PermissionChecker Demo ===" << std::endl;
    
    auto container = app.getServiceContainer();
    auto authzEngine = container->resolve<AuthorizationEngine>("authorizationEngine");
    
    // Create a checker for user 1
    int userId = 1;
    auto checker = PermissionChecker::forUserId(userId, authzEngine);
    
    // Simple permission check
    std::cout << "User " << userId << " can create posts: " 
              << (checker.can("posts.create") ? "YES" : "NO") << std::endl;
    
    // Permission check with resource
    std::cout << "User " << userId << " can update post 123: " 
              << (checker.can("posts.update", "posts", 123) ? "YES" : "NO") << std::endl;
    
    // Check any of multiple permissions
    std::cout << "User " << userId << " is admin or moderator: " 
              << (checker.canAny({"admin.access", "moderator.access"}) ? "YES" : "NO") << std::endl;
    
    // Check all of multiple permissions
    std::cout << "User " << userId << " can create and publish: " 
              << (checker.canAll({"posts.create", "posts.publish"}) ? "YES" : "NO") << std::endl;
    
    // Ownership check
    std::cout << "User " << userId << " owns post 123: " 
              << (checker.owns("posts", 123) ? "YES" : "NO") << std::endl;
}

/**
 * Demonstrate helper functions
 */
void demonstrateHelperFunctions(Application& app) {
    std::cout << "\n=== Helper Functions Demo ===" << std::endl;
    
    auto container = app.getServiceContainer();
    auto authzEngine = container->resolve<AuthorizationEngine>("authorizationEngine");
    
    int userId = 1;
    
    // Role checks
    std::cout << "User " << userId << " is admin: " 
              << (isAdmin(userId, authzEngine) ? "YES" : "NO") << std::endl;
    
    std::cout << "User " << userId << " is moderator: " 
              << (isModerator(userId, authzEngine) ? "YES" : "NO") << std::endl;
    
    // Resource management checks
    std::cout << "User " << userId << " can manage posts: " 
              << (canManage(userId, "posts", authzEngine) ? "YES" : "NO") << std::endl;
    
    std::cout << "User " << userId << " can view posts: " 
              << (canView(userId, "posts", authzEngine) ? "YES" : "NO") << std::endl;
    
    // Resource-specific checks
    int postId = 123;
    std::cout << "User " << userId << " can edit post " << postId << ": " 
              << (canEdit(userId, "posts", postId, authzEngine) ? "YES" : "NO") << std::endl;
    
    std::cout << "User " << userId << " can delete post " << postId << ": " 
              << (canDelete(userId, "posts", postId, authzEngine) ? "YES" : "NO") << std::endl;
}

/**
 * Demonstrate require functions
 */
void demonstrateRequireFunctions(Application& app) {
    std::cout << "\n=== Require Functions Demo ===" << std::endl;
    
    auto container = app.getServiceContainer();
    auto authzEngine = container->resolve<AuthorizationEngine>("authorizationEngine");
    
    int userId = 1;
    
    // Try requiring admin access
    try {
        requireAdmin(userId, authzEngine);
        std::cout << "User " << userId << " has admin access" << std::endl;
    } catch (const InsufficientPermissionsException& e) {
        std::cout << "User " << userId << " does NOT have admin access" << std::endl;
    }
    
    // Try requiring specific permission
    try {
        requirePermission(userId, "posts.create", authzEngine);
        std::cout << "User " << userId << " has posts.create permission" << std::endl;
    } catch (const InsufficientPermissionsException& e) {
        std::cout << "User " << userId << " does NOT have posts.create permission" << std::endl;
    }
    
    // Try requiring ownership
    int postId = 123;
    try {
        requireOwnership(userId, "posts", postId, authzEngine);
        std::cout << "User " << userId << " owns post " << postId << std::endl;
    } catch (const InsufficientPermissionsException& e) {
        std::cout << "User " << userId << " does NOT own post " << postId << std::endl;
    }
}

/**
 * Main function
 */
int main() {
    try {
        std::cout << "========================================" << std::endl;
        std::cout << "  Authorization Helpers Example" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << std::endl;
        
        // Create and initialize application
        Application app;
        app.initialize("examples/config/app.yaml", "development");
        
        // Configure routes using RoutePermissionBuilder
        configureRoutesWithBuilder(app);
        
        // Demonstrate PermissionChecker
        demonstratePermissionChecker(app);
        
        // Demonstrate helper functions
        demonstrateHelperFunctions(app);
        
        // Demonstrate require functions
        demonstrateRequireFunctions(app);
        
        std::cout << "\n========================================" << std::endl;
        std::cout << "  Key Features Demonstrated:" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "1. PermissionChecker fluent API" << std::endl;
        std::cout << "2. RoutePermissionBuilder for routes" << std::endl;
        std::cout << "3. Helper functions for common patterns" << std::endl;
        std::cout << "4. Require functions with exceptions" << std::endl;
        std::cout << "5. Clean, readable authorization code" << std::endl;
        std::cout << std::endl;
        
        std::cout << "Example completed successfully!" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
