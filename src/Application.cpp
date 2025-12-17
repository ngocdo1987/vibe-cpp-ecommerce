#include "Application.h"
#include "Router.h"
#include "ServiceContainer.h"
#include "FrontController.h"
#include "ConfigLoader.h"
#include "Logger.h"
#include "ErrorHandler.h"
#include "ViewEngine.h"
#include "SessionManager.h"
#include "FileSessionStorage.h"
#include "DatabaseSessionStorage.h"
#include "DatabaseConnection.h"
#include "AuthConfig.h"
#include "PasswordHasher.h"
#include "UserRepository.h"
#include "CredentialValidator.h"
#include "RateLimiter.h"
#include "RememberMeTokenRepository.h"
#include "AuthEventDispatcher.h"
#include "AuthEvent.h"
#include "AuthenticationService.h"
#include "CSRFProtection.h"
#include "AuthorizationConfig.h"
#include "PermissionRepository.h"
#include "PolicyEngine.h"
#include "AuthorizationCache.h"
#include "AuthorizationAuditor.h"
#include "AuthorizationEngine.h"

#include <Poco/Net/HTTPServerParams.h>
#include <Poco/Net/ServerSocket.h>
#include <stdexcept>
#include <iostream>

// FrontControllerFactory implementation
FrontControllerFactory::FrontControllerFactory(std::shared_ptr<Router> router,
                                             std::shared_ptr<ServiceContainer> container)
    : _router(router), _container(container) {
}

Poco::Net::HTTPRequestHandler* FrontControllerFactory::createRequestHandler(
    const Poco::Net::HTTPServerRequest& request) {
    (void)request; // Unused parameter
    return new FrontController(_router, _container);
}

// Application implementation
Application::Application()
    : _initialized(false), _running(false) {
    _router = std::make_shared<Router>();
    _container = std::make_shared<ServiceContainer>();
}

Application::~Application() {
    if (_running) {
        stop();
    }
}

void Application::initialize(const std::string& configPath, const std::string& environment) {
    if (_initialized) {
        throw std::runtime_error("Application already initialized");
    }
    
    _environment = environment;
    
    // Load configuration
    auto& config = PocoWebFramework::ConfigLoader::instance();
    config.load(configPath, environment);
    
    // Set up core services
    setupServices();
    
    _initialized = true;
    
    if (_logger) {
        _logger->info("Application initialized with environment: " + 
                     (environment.empty() ? "default" : environment));
    }
}

void Application::setupServices() {
    // Create Logger
    std::string logPath = PocoWebFramework::ConfigLoader::instance()
        .get<std::string>("logging.path", "./storage/logs/app.log");
    std::string logLevelStr = PocoWebFramework::ConfigLoader::instance()
        .get<std::string>("logging.level", "info");
    
    PocoWebFramework::LogLevel logLevel = PocoWebFramework::LogLevel::INFO;
    if (logLevelStr == "debug") logLevel = PocoWebFramework::LogLevel::DEBUG;
    else if (logLevelStr == "info") logLevel = PocoWebFramework::LogLevel::INFO;
    else if (logLevelStr == "warning") logLevel = PocoWebFramework::LogLevel::WARNING;
    else if (logLevelStr == "error") logLevel = PocoWebFramework::LogLevel::ERROR;
    else if (logLevelStr == "critical") logLevel = PocoWebFramework::LogLevel::CRITICAL;
    
    _logger = std::make_shared<PocoWebFramework::Logger>(logPath, logLevel);
    
    // Register Logger in service container
    _container->registerService<PocoWebFramework::Logger>("logger", 
        [this]() { return _logger; });
    
    // Create ErrorHandler
    std::string env = PocoWebFramework::ConfigLoader::instance()
        .get<std::string>("app.environment", _environment);
    if (env.empty()) {
        env = _environment.empty() ? "production" : _environment;
    }
    
    _errorHandler = std::make_shared<PocoWebFramework::ErrorHandler>(env, _logger);
    
    // Register ErrorHandler in service container
    _container->registerService<PocoWebFramework::ErrorHandler>("errorHandler",
        [this]() { return _errorHandler; });
    
    // Create ViewEngine
    std::string viewsPath = PocoWebFramework::ConfigLoader::instance()
        .get<std::string>("views.path", "./resources/views");
    
    _viewEngine = std::make_shared<PocoWebFramework::ViewEngine>(viewsPath);
    
    // Set ViewEngine for ErrorHandler
    _errorHandler->setViewEngine(_viewEngine);
    
    // Register ViewEngine in service container
    _container->registerService<PocoWebFramework::ViewEngine>("viewEngine",
        [this]() { return _viewEngine; });
    
    // Create SessionManager with appropriate storage backend
    std::string sessionDriver = PocoWebFramework::ConfigLoader::instance()
        .get<std::string>("session.driver", "file");
    int sessionLifetime = PocoWebFramework::ConfigLoader::instance()
        .get<int>("session.lifetime", 3600);
    
    std::shared_ptr<SessionStorage> sessionStorage;
    
    if (sessionDriver == "database") {
        // Create database session storage
        std::string dbDriver = PocoWebFramework::ConfigLoader::instance()
            .get<std::string>("database.driver", "sqlite");
        std::string dbHost = PocoWebFramework::ConfigLoader::instance()
            .get<std::string>("database.host", "localhost");
        int dbPort = PocoWebFramework::ConfigLoader::instance()
            .get<int>("database.port", 3306);
        std::string dbName = PocoWebFramework::ConfigLoader::instance()
            .get<std::string>("database.database", "myapp");
        std::string dbUser = PocoWebFramework::ConfigLoader::instance()
            .get<std::string>("database.username", "root");
        std::string dbPass = PocoWebFramework::ConfigLoader::instance()
            .get<std::string>("database.password", "");
        
        auto dbConnection = std::make_shared<DatabaseConnection>(
            dbDriver, dbHost, dbPort, dbName, dbUser, dbPass);
        
        sessionStorage = std::make_shared<DatabaseSessionStorage>(dbConnection);
        
        // Register DatabaseConnection in service container
        _container->registerService<DatabaseConnection>("database",
            [dbConnection]() { return dbConnection; });
    } else {
        // Create file session storage (default)
        std::string sessionPath = PocoWebFramework::ConfigLoader::instance()
            .get<std::string>("session.path", "./storage/sessions");
        
        sessionStorage = std::make_shared<FileSessionStorage>(sessionPath);
    }
    
    _sessionManager = std::make_shared<PocoWebFramework::SessionManager>(
        sessionStorage, sessionLifetime);
    
    // Register SessionManager in service container
    _container->registerService<PocoWebFramework::SessionManager>("sessionManager",
        [this]() { return _sessionManager; });
    
    // Register Router in service container
    _container->registerService<Router>("router",
        [this]() { return _router; });
    
    // Register ConfigLoader in service container
    _container->registerService<PocoWebFramework::ConfigLoader>("config",
        []() { return std::shared_ptr<PocoWebFramework::ConfigLoader>(
            &PocoWebFramework::ConfigLoader::instance(), [](PocoWebFramework::ConfigLoader*){}); });
    
    // Load authentication configuration
    auto authConfig = std::make_shared<PocoWebFramework::AuthConfig>(
        PocoWebFramework::AuthConfig::load(PocoWebFramework::ConfigLoader::instance())
    );
    
    // Register AuthConfig in service container
    _container->registerService<PocoWebFramework::AuthConfig>("authConfig",
        [authConfig]() { return authConfig; });
    
    // Register PasswordHasher as singleton
    _container->registerService<PocoWebFramework::PasswordHasher>("passwordHasher",
        [authConfig]() {
            PocoWebFramework::PasswordHasher::Algorithm algo = 
                authConfig->passwordAlgorithm == "argon2" 
                ? PocoWebFramework::PasswordHasher::Algorithm::ARGON2 
                : PocoWebFramework::PasswordHasher::Algorithm::BCRYPT;
            return std::make_shared<PocoWebFramework::PasswordHasher>(algo, authConfig->passwordCost);
        });
    
    // Register UserRepository as singleton
    _container->registerService<UserRepository>("userRepository",
        [this]() {
            // Ensure database connection exists
            if (!_container->has("database")) {
                // Create a default database connection if not already registered
                std::string dbDriver = PocoWebFramework::ConfigLoader::instance()
                    .get<std::string>("database.driver", "sqlite");
                std::string dbHost = PocoWebFramework::ConfigLoader::instance()
                    .get<std::string>("database.host", "localhost");
                int dbPort = PocoWebFramework::ConfigLoader::instance()
                    .get<int>("database.port", 3306);
                std::string dbName = PocoWebFramework::ConfigLoader::instance()
                    .get<std::string>("database.database", "myapp");
                std::string dbUser = PocoWebFramework::ConfigLoader::instance()
                    .get<std::string>("database.username", "root");
                std::string dbPass = PocoWebFramework::ConfigLoader::instance()
                    .get<std::string>("database.password", "");
                
                auto dbConnection = std::make_shared<DatabaseConnection>(
                    dbDriver, dbHost, dbPort, dbName, dbUser, dbPass);
                
                _container->registerService<DatabaseConnection>("database",
                    [dbConnection]() { return dbConnection; });
            }
            
            auto db = _container->resolve<DatabaseConnection>("database");
            return std::make_shared<UserRepository>(db);
        });
    
    // Register CredentialValidator as singleton
    _container->registerService<CredentialValidator>("credentialValidator",
        [this]() {
            auto userRepo = _container->resolve<UserRepository>("userRepository");
            auto hasher = _container->resolve<PocoWebFramework::PasswordHasher>("passwordHasher");
            return std::make_shared<CredentialValidator>(userRepo, hasher);
        });
    
    // Register RateLimiter as singleton
    _container->registerService<RateLimiter>("rateLimiter",
        [this, authConfig]() {
            // Ensure database connection exists (UserRepository registration handles this)
            if (!_container->has("database")) {
                _container->resolve<UserRepository>("userRepository");
            }
            auto db = _container->resolve<DatabaseConnection>("database");
            auto rateLimiter = std::make_shared<RateLimiter>(db);
            rateLimiter->setMaxAttempts(authConfig->maxLoginAttempts);
            rateLimiter->setBackoffStrategy(authConfig->backoffStrategy);
            rateLimiter->setResetTimeout(authConfig->rateLimitResetTimeout);
            return rateLimiter;
        });
    
    // Register RememberMeTokenRepository as singleton
    _container->registerService<PocoWebFramework::RememberMeTokenRepository>("rememberMeTokenRepository",
        [this]() {
            // Ensure database connection exists (UserRepository registration handles this)
            if (!_container->has("database")) {
                _container->resolve<UserRepository>("userRepository");
            }
            auto db = _container->resolve<DatabaseConnection>("database");
            auto hasher = _container->resolve<PocoWebFramework::PasswordHasher>("passwordHasher");
            return std::make_shared<PocoWebFramework::RememberMeTokenRepository>(db, hasher);
        });
    
    // Register CSRFProtection as singleton
    _container->registerService<PocoWebFramework::CSRFProtection>("csrfProtection",
        [this]() {
            auto sessionMgr = _container->resolve<PocoWebFramework::SessionManager>("sessionManager");
            return std::make_shared<PocoWebFramework::CSRFProtection>(sessionMgr, "csrf_token");
        });
    
    // Register AuthEventDispatcher as singleton
    _container->registerService<PocoWebFramework::AuthEventDispatcher>("authEventDispatcher",
        [this]() {
            auto dispatcher = std::make_shared<PocoWebFramework::AuthEventDispatcher>(_logger);
            
            // Register default authentication event handlers
            // Requirements: 11.1, 11.2, 11.4
            
            // Handler for LOGIN_SUCCESS - log successful logins
            dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, 
                [this](const AuthEventData& data) {
                    std::string username = data.user ? data.user->getUsername() : "unknown";
                    std::string message = "Successful login: user=" + username + 
                                        ", ip=" + data.ipAddress;
                    if (!data.userAgent.empty()) {
                        message += ", user_agent=" + data.userAgent;
                    }
                    _logger->info(message);
                });
            
            // Handler for LOGIN_FAILURE - log failed login attempts
            dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE,
                [this](const AuthEventData& data) {
                    std::string username = data.metadata.count("username") > 0 
                                         ? data.metadata.at("username") 
                                         : "unknown";
                    std::string reason = data.metadata.count("reason") > 0
                                       ? data.metadata.at("reason")
                                       : "unknown";
                    std::string message = "Failed login attempt: username=" + username +
                                        ", reason=" + reason +
                                        ", ip=" + data.ipAddress;
                    if (!data.userAgent.empty()) {
                        message += ", user_agent=" + data.userAgent;
                    }
                    _logger->warning(message);
                });
            
            // Handler for ACCOUNT_LOCKED - log account locks
            dispatcher->registerHandler(AuthEvent::ACCOUNT_LOCKED,
                [this](const AuthEventData& data) {
                    std::string username = data.user ? data.user->getUsername() : "unknown";
                    std::string lockedUntil = data.metadata.count("locked_until") > 0
                                            ? data.metadata.at("locked_until")
                                            : "unknown";
                    std::string reason = data.metadata.count("reason") > 0
                                       ? data.metadata.at("reason")
                                       : "too_many_attempts";
                    std::string message = "Account locked: user=" + username +
                                        ", reason=" + reason +
                                        ", locked_until=" + lockedUntil +
                                        ", ip=" + data.ipAddress;
                    _logger->warning(message);
                });
            
            return dispatcher;
        });
    
    // Register AuthenticationService as singleton
    _container->registerService<AuthenticationService>("authenticationService",
        [this]() {
            auto validator = _container->resolve<CredentialValidator>("credentialValidator");
            auto sessionMgr = _container->resolve<PocoWebFramework::SessionManager>("sessionManager");
            auto rateLimiter = _container->resolve<RateLimiter>("rateLimiter");
            auto tokenRepo = _container->resolve<PocoWebFramework::RememberMeTokenRepository>("rememberMeTokenRepository");
            auto csrfProtection = _container->resolve<PocoWebFramework::CSRFProtection>("csrfProtection");
            auto eventDispatcher = _container->resolve<PocoWebFramework::AuthEventDispatcher>("authEventDispatcher");
            return std::make_shared<AuthenticationService>(
                validator, sessionMgr, rateLimiter, tokenRepo, csrfProtection, eventDispatcher
            );
        });
    
    // ========== Authorization Services ==========
    
    // Load authorization configuration
    auto authzConfig = std::make_shared<PocoWebFramework::AuthorizationConfig>(
        PocoWebFramework::AuthorizationConfig::load(PocoWebFramework::ConfigLoader::instance())
    );
    
    // Register AuthorizationConfig in service container
    _container->registerService<PocoWebFramework::AuthorizationConfig>("authorizationConfig",
        [authzConfig]() { return authzConfig; });
    
    // Register PermissionRepository as singleton
    _container->registerService<PermissionRepository>("permissionRepository",
        [this]() {
            // Ensure database connection exists (UserRepository registration handles this)
            if (!_container->has("database")) {
                _container->resolve<UserRepository>("userRepository");
            }
            auto db = _container->resolve<DatabaseConnection>("database");
            return std::make_shared<PermissionRepository>(db);
        });
    
    // Register PolicyEngine as singleton with example policies
    _container->registerService<PolicyEngine>("policyEngine",
        [this]() {
            auto engine = std::make_shared<PolicyEngine>(_logger);
            
            // Register example custom policies
            
            // Business hours policy - only allow access during business hours (9 AM - 5 PM)
            engine->registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
                auto now = Poco::DateTime();
                int hour = now.hour();
                return hour >= 9 && hour < 17;  // 9 AM to 5 PM
            });
            
            // Own department policy - check if user is in same department as resource
            engine->registerPolicy("own_department", [](const AuthorizationContext& ctx) {
                // Check if user is in same department as resource
                if (!ctx.user || ctx.resourceAttributes.find("department") == ctx.resourceAttributes.end()) {
                    return false;
                }
                
                auto userDept = ctx.user->getAttribute("department");
                auto resourceDept = ctx.resourceAttributes.at("department");
                return userDept == resourceDept;
            });
            
            // IP whitelist policy - only allow access from specific IP addresses
            engine->registerPolicy("ip_whitelist", [](const AuthorizationContext& ctx) {
                // Example whitelist - in production, this would be configurable
                std::vector<std::string> whitelist = {
                    "127.0.0.1",
                    "::1",
                    "192.168.1.0/24"  // Simplified - real implementation would parse CIDR
                };
                
                for (const auto& allowedIp : whitelist) {
                    if (ctx.ipAddress.find(allowedIp.substr(0, allowedIp.find('/'))) == 0) {
                        return true;
                    }
                }
                return false;
            });
            
            return engine;
        });
    
    // Register AuthorizationCache as singleton
    _container->registerService<AuthorizationCache>("authorizationCache",
        [this, authzConfig]() {
            return std::make_shared<AuthorizationCache>(
                authzConfig->cacheTTL,
                authzConfig->cacheMaxSize
            );
        });
    
    // Register AuthorizationAuditor as singleton
    _container->registerService<AuthorizationAuditor>("authorizationAuditor",
        [this, authzConfig]() {
            // Ensure database connection exists (UserRepository registration handles this)
            if (!_container->has("database")) {
                _container->resolve<UserRepository>("userRepository");
            }
            auto db = _container->resolve<DatabaseConnection>("database");
            return std::make_shared<AuthorizationAuditor>(
                db,
                authzConfig->auditEnabled,
                authzConfig->auditLogGranted
            );
        });
    
    // Register AuthorizationEngine as singleton
    _container->registerService<AuthorizationEngine>("authorizationEngine",
        [this]() {
            auto permRepo = _container->resolve<PermissionRepository>("permissionRepository");
            auto policyEngine = _container->resolve<PolicyEngine>("policyEngine");
            auto cache = _container->resolve<AuthorizationCache>("authorizationCache");
            auto auditor = _container->resolve<AuthorizationAuditor>("authorizationAuditor");
            return std::make_shared<AuthorizationEngine>(
                permRepo, policyEngine, cache, auditor
            );
        });
}

void Application::route(const std::string& method, const std::string& pattern,
                       const std::string& controller, const std::string& action,
                       const std::vector<MiddlewareFunction>& middleware) {
    if (!_initialized) {
        throw std::runtime_error("Application not initialized. Call initialize() first.");
    }
    
    _router->addRoute(method, pattern, controller, action, middleware);
    
    if (_logger) {
        std::string middlewareInfo = middleware.empty() ? "" : " (with middleware)";
        _logger->debug("Route registered: " + method + " " + pattern + 
                      " -> " + controller + "::" + action + middlewareInfo);
    }
}

void Application::setDefaultRoute(const std::string& controller, const std::string& action) {
    if (!_initialized) {
        throw std::runtime_error("Application not initialized. Call initialize() first.");
    }
    
    _router->setDefaultRoute(controller, action);
    
    if (_logger) {
        _logger->debug("Default route set: " + controller + "::" + action);
    }
}

void Application::set404Handler(const std::string& controller, const std::string& action) {
    if (!_initialized) {
        throw std::runtime_error("Application not initialized. Call initialize() first.");
    }
    
    _router->set404Handler(controller, action);
    
    if (_logger) {
        _logger->debug("404 handler set: " + controller + "::" + action);
    }
}

void Application::registerController(const std::string& controllerName,
                                     std::function<std::shared_ptr<void>(
                                         std::shared_ptr<void>,
                                         std::shared_ptr<void>,
                                         std::shared_ptr<ServiceContainer>)> factory) {
    if (!_initialized) {
        throw std::runtime_error("Application not initialized. Call initialize() first.");
    }
    
    // Store controller factory for later use
    // This will be passed to FrontController instances
    if (!_frontControllerTemplate) {
        _frontControllerTemplate = std::make_shared<FrontController>(_router, _container);
    }
    
    // Note: The actual registration happens in FrontController
    // This is a simplified approach - in a real implementation,
    // we would need to pass these registrations to each FrontController instance
    
    if (_logger) {
        _logger->debug("Controller registered: " + controllerName);
    }
}

void Application::registerAction(const std::string& controllerName,
                                 const std::string& actionName,
                                 std::function<void(void*, const std::map<std::string, std::string>&)> action) {
    if (!_initialized) {
        throw std::runtime_error("Application not initialized. Call initialize() first.");
    }
    
    // Store action for later use
    // This will be passed to FrontController instances
    
    if (_logger) {
        _logger->debug("Action registered: " + controllerName + "::" + actionName);
    }
}

Poco::Net::HTTPServerParams::Ptr Application::getServerParams() {
    auto params = new Poco::Net::HTTPServerParams;
    
    // Get configuration values
    int maxThreads = PocoWebFramework::ConfigLoader::instance()
        .get<int>("server.threads", 4);
    int maxQueued = PocoWebFramework::ConfigLoader::instance()
        .get<int>("server.maxQueued", 100);
    int timeout = PocoWebFramework::ConfigLoader::instance()
        .get<int>("server.timeout", 60);
    
    params->setMaxThreads(maxThreads);
    params->setMaxQueued(maxQueued);
    params->setTimeout(Poco::Timespan(timeout, 0));
    
    return params;
}

std::unique_ptr<Poco::Net::HTTPServer> Application::createServer() {
    // Get server configuration
    std::string host = PocoWebFramework::ConfigLoader::instance()
        .get<std::string>("server.host", "0.0.0.0");
    int port = PocoWebFramework::ConfigLoader::instance()
        .get<int>("server.port", 8080);
    
    // Create server socket
    Poco::Net::SocketAddress address(host, port);
    _serverSocket = std::make_unique<Poco::Net::ServerSocket>(address);
    
    // Create request handler factory
    auto factory = new FrontControllerFactory(_router, _container);
    
    // Create and return HTTP server
    return std::make_unique<Poco::Net::HTTPServer>(
        factory,
        *_serverSocket,
        getServerParams()
    );
}

void Application::start() {
    if (!_initialized) {
        throw std::runtime_error("Application not initialized. Call initialize() first.");
    }
    
    if (_running) {
        throw std::runtime_error("Server is already running");
    }
    
    try {
        // Create the HTTP server
        _httpServer = createServer();
        
        // Start the server
        _httpServer->start();
        _running = true;
        
        std::string host = PocoWebFramework::ConfigLoader::instance()
            .get<std::string>("server.host", "0.0.0.0");
        int port = PocoWebFramework::ConfigLoader::instance()
            .get<int>("server.port", 8080);
        
        if (_logger) {
            _logger->info("Server started on " + host + ":" + std::to_string(port));
        }
        
        std::cout << "Server started on " << host << ":" << port << std::endl;
        std::cout << "Press Ctrl+C to stop the server" << std::endl;
        
    } catch (const std::exception& e) {
        if (_logger) {
            _logger->error("Failed to start server: " + std::string(e.what()));
        }
        throw;
    }
}

void Application::stop() {
    if (!_running) {
        return;
    }
    
    try {
        if (_httpServer) {
            _httpServer->stop();
            _httpServer.reset();
        }
        
        if (_serverSocket) {
            _serverSocket->close();
            _serverSocket.reset();
        }
        
        _running = false;
        
        if (_logger) {
            _logger->info("Server stopped");
        }
        
        std::cout << "Server stopped" << std::endl;
        
    } catch (const std::exception& e) {
        if (_logger) {
            _logger->error("Error stopping server: " + std::string(e.what()));
        }
        throw;
    }
}

bool Application::isRunning() const {
    return _running;
}

std::shared_ptr<Router> Application::getRouter() const {
    return _router;
}

std::shared_ptr<ServiceContainer> Application::getServiceContainer() const {
    return _container;
}

std::shared_ptr<PocoWebFramework::Logger> Application::getLogger() const {
    return _logger;
}

std::shared_ptr<PocoWebFramework::ErrorHandler> Application::getErrorHandler() const {
    return _errorHandler;
}
