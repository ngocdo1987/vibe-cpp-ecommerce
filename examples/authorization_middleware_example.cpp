/**
 * Authorization Middleware Example
 * 
 * This example demonstrates how to configure authorization middleware with routes
 * in the Poco Web Framework. It shows:
 * 
 * 1. Applying AuthorizationMiddleware to protected routes
 * 2. Configuring route permissions with AND/OR logic
 * 3. Setting up ownership-based authorization
 * 4. Chaining authentication and authorization middleware
 * 5. Manual authorization checks in controllers
 * 
 * Requirements: 6.1, 6.2, 6.3, 7.1, 7.2
 */

#include "../src/Application.h"
#include "../src/BaseController.h"
#include "../src/Request.h"
#include "../src/Response.h"
#include "../src/ServiceContainer.h"
#include "../src/AuthenticationMiddleware.h"
#include "../src/AuthorizationMiddleware.h"
#include "../src/AuthorizationEngine.h"
#include "../src/RoutePermissions.h"
#include "../src/UserIdentity.h"
#include <iostream>
#include <memory>

/**
 * Example controller demonstrating authorization
 */
class AdminController : public BaseController {
public:
    AdminController(std::shared_ptr<Request> request,
                   std::shared_ptr<Response> response,
                   std::shared_ptr<ServiceContainer> container)
        : BaseController(request, response, container) {}
    
    /**
     * Admin dashboard - requires admin.access permission
     */
    void dashboard(const std::map<std::string, std::string>& params) {
        _response->setContentType("text/html");
        _response->setBody("<h1>Admin Dashboard</h1><p>Welcome to the admin area!</p>");
    }
    
    /**
     * User management - requires users.manage permission
     */
    void manageUsers(const std::map<std::string, std::string>& params) {
        _response->setContentType("text/html");
        _response->setBody("<h1>User Management</h1><p>Manage system users here.</p>");
    }
    
    /**
     * Moderate content - requires moderator.access OR admin.access (OR logic)
     */
    void moderate(const std::map<std::string, std::string>& params) {
        _response->setContentType("text/html");
        _response->setBody("<h1>Content Moderation</h1><p>Review and moderate content.</p>");
    }
};

/**
 * Example controller for post management with ownership
 */
class PostController : public BaseController {
public:
    PostController(std::shared_ptr<Request> request,
                  std::shared_ptr<Response> response,
                  std::shared_ptr<ServiceContainer> container)
        : BaseController(request, response, container) {}
    
    /**
     * View a post - requires posts.read permission
     */
    void show(const std::map<std::string, std::string>& params) {
        auto postId = params.at("id");
        _response->setContentType("text/html");
        _response->setBody("<h1>Post " + postId + "</h1><p>Post content here...</p>");
    }
    
    /**
     * Edit a post - requires posts.update permission AND ownership
     */
    void edit(const std::map<std::string, std::string>& params) {
        auto postId = params.at("id");
        
        // Manual authorization check example
        auto authzEngine = _container->resolve<AuthorizationEngine>("authorizationEngine");
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        if (!authzEngine->can(user->getId(), "posts.update", "posts", std::stoi(postId))) {
            _response->setStatus(403);
            _response->setContentType("application/json");
            _response->setBody(R"({"error": "You don't have permission to edit this post"})");
            return;
        }
        
        _response->setContentType("text/html");
        _response->setBody("<h1>Edit Post " + postId + "</h1><form>...</form>");
    }
    
    /**
     * Delete a post - requires posts.delete permission AND ownership
     */
    void remove(const std::map<std::string, std::string>& params) {
        auto postId = params.at("id");
        _response->setContentType("application/json");
        _response->setBody(R"({"success": true, "message": "Post deleted"})");
    }
};

/**
 * Configure authorization middleware for routes
 */
void configureAuthorizationRoutes(Application& app) {
    std::cout << "Configuring authorization middleware..." << std::endl;
    
    // Get the service container
    auto container = app.getServiceContainer();
    
    // Get the authorization engine
    auto authzEngine = container->resolve<AuthorizationEngine>("authorizationEngine");
    
    // Create authentication middleware (must come before authorization)
    auto authMiddleware = std::make_shared<AuthenticationMiddleware>(
        container->resolve<AuthenticationService>("authenticationService")
    );
    
    // Create authorization middleware
    auto authzMiddleware = std::make_shared<AuthorizationMiddleware>(authzEngine);
    
    // ========== Admin Routes (Single Permission) ==========
    
    // Admin dashboard - requires admin.access permission
    RoutePermissions adminDashboardPerms;
    adminDashboardPerms.requiredPermissions = {"admin.access"};
    adminDashboardPerms.requireAll = true;  // AND logic (only one permission, so doesn't matter)
    
    authzMiddleware->setPermissions(adminDashboardPerms);
    
    app.route("GET", "/admin/dashboard", "AdminController", "dashboard", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    // ========== User Management (Single Permission) ==========
    
    // User management - requires users.manage permission
    RoutePermissions userManagePerms;
    userManagePerms.requiredPermissions = {"users.manage"};
    
    authzMiddleware->setPermissions(userManagePerms);
    
    app.route("GET", "/admin/users", "AdminController", "manageUsers", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    // ========== Moderation (OR Logic - Multiple Permissions) ==========
    
    // Content moderation - requires moderator.access OR admin.access
    RoutePermissions moderatePerms;
    moderatePerms.requiredPermissions = {"moderator.access", "admin.access"};
    moderatePerms.requireAll = false;  // OR logic - user needs ANY ONE permission
    
    authzMiddleware->setPermissions(moderatePerms);
    
    app.route("GET", "/moderate", "AdminController", "moderate", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    // ========== Post Routes (Ownership-Based Authorization) ==========
    
    // View post - requires posts.read permission (no ownership check)
    RoutePermissions postReadPerms;
    postReadPerms.requiredPermissions = {"posts.read"};
    
    authzMiddleware->setPermissions(postReadPerms);
    
    app.route("GET", "/posts/:id", "PostController", "show", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    // Edit post - requires posts.update permission AND ownership
    RoutePermissions postEditPerms;
    postEditPerms.requiredPermissions = {"posts.update"};
    postEditPerms.checkOwnership = true;
    postEditPerms.ownershipResourceType = "posts";
    postEditPerms.ownershipResourceIdParam = "id";  // Extract from route parameter :id
    
    authzMiddleware->setPermissions(postEditPerms);
    
    app.route("PUT", "/posts/:id", "PostController", "edit", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    // Delete post - requires posts.delete permission AND ownership
    RoutePermissions postDeletePerms;
    postDeletePerms.requiredPermissions = {"posts.delete"};
    postDeletePerms.checkOwnership = true;
    postDeletePerms.ownershipResourceType = "posts";
    postDeletePerms.ownershipResourceIdParam = "id";
    
    authzMiddleware->setPermissions(postDeletePerms);
    
    app.route("DELETE", "/posts/:id", "PostController", "remove", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    // ========== Policy-Based Authorization ==========
    
    // Business hours only route - uses custom policy
    RoutePermissions businessHoursPerms;
    businessHoursPerms.requiredPermissions = {"reports.view"};
    businessHoursPerms.policies = {"business_hours"};  // Custom policy
    
    authzMiddleware->setPermissions(businessHoursPerms);
    
    app.route("GET", "/reports", "AdminController", "viewReports", {
        [authMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authMiddleware->handleRequest(req, res);
        },
        [authzMiddleware](PocoWebFramework::Request& req, PocoWebFramework::Response& res) {
            return authzMiddleware->handleRequest(req, res);
        }
    });
    
    std::cout << "Authorization middleware configured successfully." << std::endl;
}

/**
 * Example of manual authorization checks in a controller
 */
void manualAuthorizationExample(Application& app) {
    std::cout << "\n=== Manual Authorization Check Example ===" << std::endl;
    
    auto container = app.getServiceContainer();
    auto authzEngine = container->resolve<AuthorizationEngine>("authorizationEngine");
    
    // Example: Check if user 1 can create posts
    int userId = 1;
    bool canCreate = authzEngine->can(userId, "posts.create");
    std::cout << "User " << userId << " can create posts: " 
              << (canCreate ? "YES" : "NO") << std::endl;
    
    // Example: Check if user 1 can update post 123 (with ownership)
    bool canUpdate = authzEngine->can(userId, "posts.update", "posts", 123);
    std::cout << "User " << userId << " can update post 123: " 
              << (canUpdate ? "YES" : "NO") << std::endl;
    
    // Example: Check if user has ANY of multiple permissions (OR logic)
    std::vector<std::string> permissions = {"admin.access", "moderator.access"};
    bool hasAny = authzEngine->canAny(userId, permissions);
    std::cout << "User " << userId << " has admin OR moderator access: " 
              << (hasAny ? "YES" : "NO") << std::endl;
    
    // Example: Check if user has ALL of multiple permissions (AND logic)
    std::vector<std::string> requiredPerms = {"posts.create", "posts.publish"};
    bool hasAll = authzEngine->canAll(userId, requiredPerms);
    std::cout << "User " << userId << " has both create AND publish permissions: " 
              << (hasAll ? "YES" : "NO") << std::endl;
    
    // Example: Check resource ownership
    bool ownsPost = authzEngine->owns(userId, "posts", 123);
    std::cout << "User " << userId << " owns post 123: " 
              << (ownsPost ? "YES" : "NO") << std::endl;
}

/**
 * Main function demonstrating authorization middleware configuration
 */
int main() {
    try {
        std::cout << "========================================" << std::endl;
        std::cout << "  Authorization Middleware Example" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << std::endl;
        
        // Create and initialize application
        Application app;
        app.initialize("examples/config/app.yaml", "development");
        
        // Configure authorization routes
        configureAuthorizationRoutes(app);
        
        // Demonstrate manual authorization checks
        manualAuthorizationExample(app);
        
        std::cout << "\n========================================" << std::endl;
        std::cout << "  Key Concepts Demonstrated:" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "1. Middleware chaining (auth -> authz)" << std::endl;
        std::cout << "2. Single permission requirements" << std::endl;
        std::cout << "3. Multiple permissions with OR logic" << std::endl;
        std::cout << "4. Ownership-based authorization" << std::endl;
        std::cout << "5. Policy-based authorization" << std::endl;
        std::cout << "6. Manual authorization checks" << std::endl;
        std::cout << std::endl;
        
        std::cout << "Example completed successfully!" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
