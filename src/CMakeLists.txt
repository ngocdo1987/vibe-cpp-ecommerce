# Framework library source files
set(FRAMEWORK_SOURCES
    # Core
    Application.cpp
    FrontController.cpp
    Router.cpp
    
    # Configuration
    ConfigLoader.cpp
    
    # Service Container
    ServiceContainer.cpp
    
    # Controllers
    BaseController.cpp
    LoginController.cpp
    Request.cpp
    Response.cpp
    
    # Views
    ViewEngine.cpp
    
    # Models
    BaseModel.cpp
    QueryBuilder.cpp
    DatabaseConnection.cpp
    
    # Security
    InputHandler.cpp
    XSSFilter.cpp
    CSRFProtection.cpp
    PasswordHasher.cpp
    
    # Authentication
    AuthConfig.cpp
    UserIdentity.cpp
    UserRepository.cpp
    CredentialValidator.cpp
    RateLimiter.cpp
    RememberMeTokenRepository.cpp
    AuthEventDispatcher.cpp
    AuthenticationService.cpp
    AuthenticationMiddleware.cpp
    AuthErrorFormatter.cpp
    
    # Authorization
    AuthorizationConfig.cpp
    Permission.cpp
    Role.cpp
    PermissionRepository.cpp
    PolicyEngine.cpp
    AuthorizationCache.cpp
    AuthorizationAuditor.cpp
    AuthorizationEngine.cpp
    AuthorizationMiddleware.cpp
    
    # Session
    SessionManager.cpp
    FileSessionStorage.cpp
    DatabaseSessionStorage.cpp
    
    # Error Handling
    ErrorHandler.cpp
    FrameworkException.cpp
    
    # Logging
    Logger.cpp
    
    # File Upload
    FileUploadHandler.cpp
    
    # Helpers
    HelperRegistry.cpp
    
    # Ecommerce
    SlugService.cpp
    Product.cpp
    Category.cpp
)

# Create framework library
add_library(poco_web_framework STATIC ${FRAMEWORK_SOURCES})

# Link dependencies
target_link_libraries(poco_web_framework
    PUBLIC
        Poco::Foundation
        Poco::Net
        Poco::NetSSL
        Poco::Util
        Poco::Data
        Poco::DataSQLite
        Poco::JSON
        Poco::Crypto
        yaml-cpp
)

# Include directories
target_include_directories(poco_web_framework
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)
