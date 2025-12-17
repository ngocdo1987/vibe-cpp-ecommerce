#include "../src/Application.h"
#include "../src/BaseController.h"
#include "../src/Request.h"
#include "../src/Response.h"
#include "../src/ServiceContainer.h"
#include "controllers/HomeController.cpp"
#include "controllers/HomeController_impl.cpp"
#include <iostream>
#include <csignal>
#include <memory>

// Global application instance for signal handling
Application* g_app = nullptr;

// Signal handler for graceful shutdown
void signalHandler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\nShutting down server..." << std::endl;
        if (g_app) {
            g_app->stop();
        }
        exit(0);
    }
}

/**
 * Register all application routes
 */
void registerRoutes(Application& app) {
    std::cout << "Registering routes..." << std::endl;
    
    // Home routes
    app.route("GET", "/", "HomeController", "index");
    app.route("GET", "/about", "HomeController", "about");
    app.route("GET", "/contact", "HomeController", "contact");
    app.route("POST", "/contact/submit", "HomeController", "submitContact");
    
    // API routes
    app.route("GET", "/api/info", "HomeController", "apiInfo");
    
    // Set 404 handler
    app.set404Handler("HomeController", "notFound");
    
    std::cout << "Routes registered successfully." << std::endl;
}

/**
 * Register controller factories
 */
void registerControllers(Application& app) {
    std::cout << "Registering controllers..." << std::endl;
    
    // Register HomeController factory
    app.registerController("HomeController", 
        [](std::shared_ptr<void> req, std::shared_ptr<void> res, 
           std::shared_ptr<ServiceContainer> container) -> std::shared_ptr<void> {
            auto request = std::static_pointer_cast<Request>(req);
            auto response = std::static_pointer_cast<Response>(res);
            return std::make_shared<HomeController>(request, response, container);
        });
    
    // Register action methods for HomeController
    app.registerAction("HomeController", "index",
        [](void* controller, const std::map<std::string, std::string>& params) {
            static_cast<HomeController*>(controller)->index(params);
        });
    
    app.registerAction("HomeController", "about",
        [](void* controller, const std::map<std::string, std::string>& params) {
            static_cast<HomeController*>(controller)->about(params);
        });
    
    app.registerAction("HomeController", "contact",
        [](void* controller, const std::map<std::string, std::string>& params) {
            static_cast<HomeController*>(controller)->contact(params);
        });
    
    app.registerAction("HomeController", "submitContact",
        [](void* controller, const std::map<std::string, std::string>& params) {
            static_cast<HomeController*>(controller)->submitContact(params);
        });
    
    app.registerAction("HomeController", "apiInfo",
        [](void* controller, const std::map<std::string, std::string>& params) {
            static_cast<HomeController*>(controller)->apiInfo(params);
        });
    
    app.registerAction("HomeController", "notFound",
        [](void* controller, const std::map<std::string, std::string>& params) {
            static_cast<HomeController*>(controller)->notFound(params);
        });
    
    std::cout << "Controllers registered successfully." << std::endl;
}

/**
 * Main application entry point
 */
int main(int argc, char** argv) {
    try {
        std::cout << "========================================" << std::endl;
        std::cout << "  Poco Web Framework Example App" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << std::endl;
        
        // Create application instance
        Application app;
        g_app = &app;
        
        // Set up signal handlers for graceful shutdown
        std::signal(SIGINT, signalHandler);
        std::signal(SIGTERM, signalHandler);
        
        // Determine environment from command line or default to development
        std::string environment = "development";
        if (argc > 1) {
            environment = argv[1];
        }
        
        std::cout << "Environment: " << environment << std::endl;
        std::cout << std::endl;
        
        // Initialize the application with configuration
        std::cout << "Initializing application..." << std::endl;
        app.initialize("examples/config/app.yaml", environment);
        std::cout << "Application initialized successfully." << std::endl;
        std::cout << std::endl;
        
        // Register routes
        registerRoutes(app);
        std::cout << std::endl;
        
        // Register controllers
        registerControllers(app);
        std::cout << std::endl;
        
        // Get configuration info
        auto logger = app.getLogger();
        if (logger) {
            logger->info("Application starting...");
        }
        
        std::cout << "========================================" << std::endl;
        std::cout << "  Server Starting" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << std::endl;
        std::cout << "Server will be available at:" << std::endl;
        std::cout << "  http://localhost:8080" << std::endl;
        std::cout << std::endl;
        std::cout << "Available routes:" << std::endl;
        std::cout << "  GET  /              - Home page" << std::endl;
        std::cout << "  GET  /about         - About page" << std::endl;
        std::cout << "  GET  /contact       - Contact form" << std::endl;
        std::cout << "  POST /contact/submit - Submit contact form" << std::endl;
        std::cout << "  GET  /api/info      - API information (JSON)" << std::endl;
        std::cout << std::endl;
        std::cout << "Press Ctrl+C to stop the server." << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << std::endl;
        
        // Start the server (this blocks)
        app.start();
        
        // Keep the server running
        while (app.isRunning()) {
            Poco::Thread::sleep(1000);
        }
        
        std::cout << std::endl;
        std::cout << "Server stopped." << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << std::endl;
        std::cerr << "========================================" << std::endl;
        std::cerr << "  ERROR" << std::endl;
        std::cerr << "========================================" << std::endl;
        std::cerr << e.what() << std::endl;
        std::cerr << std::endl;
        return 1;
    }
    
    return 0;
}
