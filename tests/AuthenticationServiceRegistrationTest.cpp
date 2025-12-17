#include <gtest/gtest.h>
#include "Application.h"
#include "ServiceContainer.h"
#include "ConfigLoader.h"
#include "AuthConfig.h"
#include "PasswordHasher.h"
#include "UserRepository.h"
#include "CredentialValidator.h"
#include "RateLimiter.h"
#include "RememberMeTokenRepository.h"
#include "AuthEventDispatcher.h"
#include "AuthEvent.h"
#include "UserIdentity.h"
#include "AuthenticationService.h"
#include "CSRFProtection.h"
#include <filesystem>
#include <fstream>
#include <thread>
#include <chrono>

using namespace PocoWebFramework;

/**
 * Test suite for authentication service registration in the service container
 * 
 * Verifies that all authentication services are properly registered as singletons
 * and can be resolved from the service container.
 * 
 * Requirements: Task 16.1
 */
class AuthenticationServiceRegistrationTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test directories
        std::filesystem::create_directories("./test_storage/logs");
        std::filesystem::create_directories("./test_storage/sessions");
        
        // Create a minimal test configuration file
        std::ofstream configFile("./test_config.yaml");
        configFile << "app:\n";
        configFile << "  environment: test\n";
        configFile << "logging:\n";
        configFile << "  path: ./test_storage/logs/test.log\n";
        configFile << "  level: info\n";
        configFile << "session:\n";
        configFile << "  driver: file\n";
        configFile << "  path: ./test_storage/sessions\n";
        configFile << "  lifetime: 3600\n";
        configFile << "database:\n";
        configFile << "  driver: sqlite\n";
        configFile << "  database: :memory:\n";
        configFile << "authentication:\n";
        configFile << "  session:\n";
        configFile << "    key_name: user_id\n";
        configFile << "  cookie:\n";
        configFile << "    remember_me_name: remember_me\n";
        configFile << "    remember_me_lifetime: 2592000\n";
        configFile << "    secure: true\n";
        configFile << "    http_only: true\n";
        configFile << "  password:\n";
        configFile << "    algorithm: bcrypt\n";
        configFile << "    cost: 12\n";
        configFile << "  routes:\n";
        configFile << "    login: /login\n";
        configFile << "    logout: /logout\n";
        configFile << "    post_login_redirect: /dashboard\n";
        configFile << "    post_logout_redirect: /\n";
        configFile << "  rate_limiting:\n";
        configFile << "    max_attempts: 5\n";
        configFile << "    backoff_strategy: exponential\n";
        configFile << "    reset_timeout: 900\n";
        configFile << "  account:\n";
        configFile << "    soft_lock_duration: 1800\n";
        configFile.close();
        
        // Initialize application
        app = std::make_unique<Application>();
        app->initialize("./test_config.yaml", "test");
    }
    
    void TearDown() override {
        // Clean up test files
        std::filesystem::remove_all("./test_storage");
        std::filesystem::remove("./test_config.yaml");
    }
    
    std::unique_ptr<Application> app;
};

/**
 * Test that AuthConfig is registered and can be resolved
 */
TEST_F(AuthenticationServiceRegistrationTest, AuthConfigIsRegistered) {
    auto container = app->getServiceContainer();
    ASSERT_TRUE(container->has("authConfig"));
    
    auto authConfig = container->resolve<AuthConfig>("authConfig");
    ASSERT_NE(authConfig, nullptr);
    EXPECT_EQ(authConfig->sessionKeyName, "user_id");
    EXPECT_EQ(authConfig->passwordAlgorithm, "bcrypt");
    EXPECT_EQ(authConfig->passwordCost, 12);
}

/**
 * Test that PasswordHasher is registered and can be resolved
 */
TEST_F(AuthenticationServiceRegistrationTest, PasswordHasherIsRegistered) {
    auto container = app->getServiceContainer();
    ASSERT_TRUE(container->has("passwordHasher"));
    
    auto hasher = container->resolve<PasswordHasher>("passwordHasher");
    ASSERT_NE(hasher, nullptr);
    
    // Verify it works by hashing a password
    std::string hash = hasher->hash("testpassword");
    EXPECT_FALSE(hash.empty());
    EXPECT_TRUE(hasher->verify("testpassword", hash));
}

/**
 * Test that UserRepository is registered and can be resolved
 */
TEST_F(AuthenticationServiceRegistrationTest, UserRepositoryIsRegistered) {
    auto container = app->getServiceContainer();
    ASSERT_TRUE(container->has("userRepository"));
    
    auto userRepo = container->resolve<UserRepository>("userRepository");
    ASSERT_NE(userRepo, nullptr);
}

/**
 * Test that CredentialValidator is registered and can be resolved
 */
TEST_F(AuthenticationServiceRegistrationTest, CredentialValidatorIsRegistered) {
    auto container = app->getServiceContainer();
    ASSERT_TRUE(container->has("credentialValidator"));
    
    auto validator = container->resolve<CredentialValidator>("credentialValidator");
    ASSERT_NE(validator, nullptr);
}

/**
 * Test that RateLimiter is registered and can be resolved
 */
TEST_F(AuthenticationServiceRegistrationTest, RateLimiterIsRegistered) {
    auto container = app->getServiceContainer();
    ASSERT_TRUE(container->has("rateLimiter"));
    
    auto rateLimiter = container->resolve<RateLimiter>("rateLimiter");
    ASSERT_NE(rateLimiter, nullptr);
}

/**
 * Test that RememberMeTokenRepository is registered and can be resolved
 */
TEST_F(AuthenticationServiceRegistrationTest, RememberMeTokenRepositoryIsRegistered) {
    auto container = app->getServiceContainer();
    ASSERT_TRUE(container->has("rememberMeTokenRepository"));
    
    auto tokenRepo = container->resolve<RememberMeTokenRepository>("rememberMeTokenRepository");
    ASSERT_NE(tokenRepo, nullptr);
}

/**
 * Test that CSRFProtection is registered and can be resolved
 */
TEST_F(AuthenticationServiceRegistrationTest, CSRFProtectionIsRegistered) {
    auto container = app->getServiceContainer();
    ASSERT_TRUE(container->has("csrfProtection"));
    
    auto csrfProtection = container->resolve<CSRFProtection>("csrfProtection");
    ASSERT_NE(csrfProtection, nullptr);
}

/**
 * Test that AuthEventDispatcher is registered and can be resolved
 */
TEST_F(AuthenticationServiceRegistrationTest, AuthEventDispatcherIsRegistered) {
    auto container = app->getServiceContainer();
    ASSERT_TRUE(container->has("authEventDispatcher"));
    
    auto eventDispatcher = container->resolve<AuthEventDispatcher>("authEventDispatcher");
    ASSERT_NE(eventDispatcher, nullptr);
}

/**
 * Test that AuthenticationService is registered and can be resolved
 */
TEST_F(AuthenticationServiceRegistrationTest, AuthenticationServiceIsRegistered) {
    auto container = app->getServiceContainer();
    ASSERT_TRUE(container->has("authenticationService"));
    
    auto authService = container->resolve<AuthenticationService>("authenticationService");
    ASSERT_NE(authService, nullptr);
}

/**
 * Test that services are singletons (same instance returned on multiple resolves)
 */
TEST_F(AuthenticationServiceRegistrationTest, ServicesAreSingletons) {
    auto container = app->getServiceContainer();
    
    // Resolve PasswordHasher twice
    auto hasher1 = container->resolve<PasswordHasher>("passwordHasher");
    auto hasher2 = container->resolve<PasswordHasher>("passwordHasher");
    EXPECT_EQ(hasher1.get(), hasher2.get());
    
    // Resolve AuthenticationService twice
    auto authService1 = container->resolve<AuthenticationService>("authenticationService");
    auto authService2 = container->resolve<AuthenticationService>("authenticationService");
    EXPECT_EQ(authService1.get(), authService2.get());
}

/**
 * Test that all authentication services can be resolved together
 */
TEST_F(AuthenticationServiceRegistrationTest, AllServicesCanBeResolvedTogether) {
    auto container = app->getServiceContainer();
    
    // Resolve all services
    auto authConfig = container->resolve<AuthConfig>("authConfig");
    auto hasher = container->resolve<PasswordHasher>("passwordHasher");
    auto userRepo = container->resolve<UserRepository>("userRepository");
    auto validator = container->resolve<CredentialValidator>("credentialValidator");
    auto rateLimiter = container->resolve<RateLimiter>("rateLimiter");
    auto tokenRepo = container->resolve<RememberMeTokenRepository>("rememberMeTokenRepository");
    auto csrfProtection = container->resolve<CSRFProtection>("csrfProtection");
    auto eventDispatcher = container->resolve<AuthEventDispatcher>("authEventDispatcher");
    auto authService = container->resolve<AuthenticationService>("authenticationService");
    
    // Verify all are not null
    EXPECT_NE(authConfig, nullptr);
    EXPECT_NE(hasher, nullptr);
    EXPECT_NE(userRepo, nullptr);
    EXPECT_NE(validator, nullptr);
    EXPECT_NE(rateLimiter, nullptr);
    EXPECT_NE(tokenRepo, nullptr);
    EXPECT_NE(csrfProtection, nullptr);
    EXPECT_NE(eventDispatcher, nullptr);
    EXPECT_NE(authService, nullptr);
}

/**
 * Test that default authentication event handlers are registered
 * 
 * Verifies that the AuthEventDispatcher has default handlers registered for:
 * - LOGIN_SUCCESS (logs successful logins)
 * - LOGIN_FAILURE (logs failed login attempts)
 * - ACCOUNT_LOCKED (logs account locks)
 * 
 * Requirements: 11.1, 11.2, 11.4
 */
TEST_F(AuthenticationServiceRegistrationTest, DefaultEventHandlersAreRegistered) {
    auto container = app->getServiceContainer();
    auto eventDispatcher = container->resolve<AuthEventDispatcher>("authEventDispatcher");
    ASSERT_NE(eventDispatcher, nullptr);
    
    auto logger = app->getLogger();
    ASSERT_NE(logger, nullptr);
    
    // Get the log file path for verification
    std::string logPath = logger->getLogPath();
    
    // Create a test user identity
    auto user = std::make_shared<UserIdentity>(1, "testuser", "test@example.com");
    
    // Test LOGIN_SUCCESS handler
    {
        AuthEventData eventData(AuthEvent::LOGIN_SUCCESS, user);
        eventData.ipAddress = "192.168.1.1";
        eventData.userAgent = "TestAgent/1.0";
        
        // Dispatch should not throw
        EXPECT_NO_THROW(eventDispatcher->dispatch(eventData));
    }
    
    // Test LOGIN_FAILURE handler
    {
        AuthEventData eventData(AuthEvent::LOGIN_FAILURE);
        eventData.ipAddress = "192.168.1.2";
        eventData.userAgent = "TestAgent/1.0";
        eventData.metadata["username"] = "testuser";
        eventData.metadata["reason"] = "invalid_password";
        
        // Dispatch should not throw
        EXPECT_NO_THROW(eventDispatcher->dispatch(eventData));
    }
    
    // Test ACCOUNT_LOCKED handler
    {
        AuthEventData eventData(AuthEvent::ACCOUNT_LOCKED, user);
        eventData.ipAddress = "192.168.1.3";
        eventData.userAgent = "TestAgent/1.0";
        eventData.metadata["locked_until"] = "2024-12-17T10:30:00Z";
        eventData.metadata["reason"] = "too_many_attempts";
        
        // Dispatch should not throw
        EXPECT_NO_THROW(eventDispatcher->dispatch(eventData));
    }
    
    // Give the logger time to flush
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Verify that the log file contains the expected entries
    std::ifstream logFile(logPath);
    ASSERT_TRUE(logFile.is_open());
    
    std::string logContent((std::istreambuf_iterator<char>(logFile)),
                           std::istreambuf_iterator<char>());
    logFile.close();
    
    // Verify LOGIN_SUCCESS was logged
    EXPECT_TRUE(logContent.find("Successful login") != std::string::npos);
    EXPECT_TRUE(logContent.find("user=testuser") != std::string::npos);
    EXPECT_TRUE(logContent.find("ip=192.168.1.1") != std::string::npos);
    
    // Verify LOGIN_FAILURE was logged
    EXPECT_TRUE(logContent.find("Failed login attempt") != std::string::npos);
    EXPECT_TRUE(logContent.find("username=testuser") != std::string::npos);
    EXPECT_TRUE(logContent.find("reason=invalid_password") != std::string::npos);
    EXPECT_TRUE(logContent.find("ip=192.168.1.2") != std::string::npos);
    
    // Verify ACCOUNT_LOCKED was logged
    EXPECT_TRUE(logContent.find("Account locked") != std::string::npos);
    EXPECT_TRUE(logContent.find("user=testuser") != std::string::npos);
    EXPECT_TRUE(logContent.find("locked_until=2024-12-17T10:30:00Z") != std::string::npos);
    EXPECT_TRUE(logContent.find("ip=192.168.1.3") != std::string::npos);
}
