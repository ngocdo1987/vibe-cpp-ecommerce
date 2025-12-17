#include <gtest/gtest.h>
#include "AuthConfig.h"
#include "ConfigLoader.h"
#include <fstream>
#include <filesystem>

using namespace PocoWebFramework;

class AuthConfigTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Clear any existing configuration
        ConfigLoader::instance().clear();
    }
    
    void TearDown() override {
        // Clean up test config files
        if (std::filesystem::exists("test_auth_config.yaml")) {
            std::filesystem::remove("test_auth_config.yaml");
        }
    }
    
    void createTestConfig(const std::string& content) {
        std::ofstream file("test_auth_config.yaml");
        file << content;
        file.close();
    }
};

// Test loading configuration from file
TEST_F(AuthConfigTest, LoadConfigurationFromFile) {
    // Create a test configuration file
    createTestConfig(R"(
authentication:
  session:
    key_name: "custom_user_id"
  cookie:
    remember_me_name: "custom_remember"
    remember_me_lifetime: 604800
    secure: false
    http_only: true
  password:
    algorithm: "argon2"
    cost: 10
  routes:
    login: "/auth/login"
    logout: "/auth/logout"
    post_login_redirect: "/home"
    post_logout_redirect: "/goodbye"
  rate_limiting:
    max_attempts: 3
    backoff_strategy: "linear"
    reset_timeout: 600
  account:
    soft_lock_duration: 900
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    
    // Verify session settings
    EXPECT_EQ(config.sessionKeyName, "custom_user_id");
    
    // Verify cookie settings
    EXPECT_EQ(config.rememberMeCookieName, "custom_remember");
    EXPECT_EQ(config.rememberMeLifetime, 604800);
    EXPECT_FALSE(config.rememberMeSecure);
    EXPECT_TRUE(config.rememberMeHttpOnly);
    
    // Verify password settings
    EXPECT_EQ(config.passwordAlgorithm, "argon2");
    EXPECT_EQ(config.passwordCost, 10);
    
    // Verify route settings
    EXPECT_EQ(config.loginRoute, "/auth/login");
    EXPECT_EQ(config.logoutRoute, "/auth/logout");
    EXPECT_EQ(config.postLoginRedirect, "/home");
    EXPECT_EQ(config.postLogoutRedirect, "/goodbye");
    
    // Verify rate limiting settings
    EXPECT_EQ(config.maxLoginAttempts, 3);
    EXPECT_EQ(config.backoffStrategy, "linear");
    EXPECT_EQ(config.rateLimitResetTimeout, 600);
    
    // Verify account settings
    EXPECT_EQ(config.softLockDuration, 900);
}

// Test default values when configuration is missing
TEST_F(AuthConfigTest, UsesDefaultValuesForMissingConfig) {
    // Create an empty configuration
    createTestConfig("authentication: {}");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    
    // Verify defaults
    EXPECT_EQ(config.sessionKeyName, "user_id");
    EXPECT_EQ(config.rememberMeCookieName, "remember_me");
    EXPECT_EQ(config.rememberMeLifetime, 2592000); // 30 days
    EXPECT_TRUE(config.rememberMeSecure);
    EXPECT_TRUE(config.rememberMeHttpOnly);
    EXPECT_EQ(config.passwordAlgorithm, "bcrypt");
    EXPECT_EQ(config.passwordCost, 12);
    EXPECT_EQ(config.loginRoute, "/login");
    EXPECT_EQ(config.logoutRoute, "/logout");
    EXPECT_EQ(config.postLoginRedirect, "/dashboard");
    EXPECT_EQ(config.postLogoutRedirect, "/");
    EXPECT_EQ(config.maxLoginAttempts, 5);
    EXPECT_EQ(config.backoffStrategy, "exponential");
    EXPECT_EQ(config.rateLimitResetTimeout, 900); // 15 minutes
    EXPECT_EQ(config.softLockDuration, 1800); // 30 minutes
}

// Test validation rejects invalid password algorithm
TEST_F(AuthConfigTest, ValidationRejectsInvalidPasswordAlgorithm) {
    createTestConfig(R"(
authentication:
  password:
    algorithm: "md5"
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    
    EXPECT_THROW({
        AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

// Test validation rejects invalid password cost
TEST_F(AuthConfigTest, ValidationRejectsInvalidPasswordCost) {
    createTestConfig(R"(
authentication:
  password:
    cost: 50
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    
    EXPECT_THROW({
        AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

// Test validation rejects invalid backoff strategy
TEST_F(AuthConfigTest, ValidationRejectsInvalidBackoffStrategy) {
    createTestConfig(R"(
authentication:
  rate_limiting:
    backoff_strategy: "quadratic"
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    
    EXPECT_THROW({
        AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

// Test validation rejects negative remember-me lifetime
TEST_F(AuthConfigTest, ValidationRejectsNegativeRememberMeLifetime) {
    createTestConfig(R"(
authentication:
  cookie:
    remember_me_lifetime: -100
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    
    EXPECT_THROW({
        AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

// Test validation rejects excessive remember-me lifetime
TEST_F(AuthConfigTest, ValidationRejectsExcessiveRememberMeLifetime) {
    createTestConfig(R"(
authentication:
  cookie:
    remember_me_lifetime: 99999999
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    
    EXPECT_THROW({
        AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

// Test validation rejects empty session key name
TEST_F(AuthConfigTest, ValidationRejectsEmptySessionKeyName) {
    createTestConfig(R"(
authentication:
  session:
    key_name: ""
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    
    EXPECT_THROW({
        AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

// Test validation rejects empty routes
TEST_F(AuthConfigTest, ValidationRejectsEmptyRoutes) {
    createTestConfig(R"(
authentication:
  routes:
    login: ""
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    
    EXPECT_THROW({
        AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

// Test validation rejects invalid max login attempts
TEST_F(AuthConfigTest, ValidationRejectsInvalidMaxLoginAttempts) {
    createTestConfig(R"(
authentication:
  rate_limiting:
    max_attempts: 0
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    
    EXPECT_THROW({
        AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

// Test validation rejects excessive max login attempts
TEST_F(AuthConfigTest, ValidationRejectsExcessiveMaxLoginAttempts) {
    createTestConfig(R"(
authentication:
  rate_limiting:
    max_attempts: 200
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    
    EXPECT_THROW({
        AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

// Test partial configuration with defaults
TEST_F(AuthConfigTest, PartialConfigurationWithDefaults) {
    createTestConfig(R"(
authentication:
  session:
    key_name: "my_user"
  password:
    cost: 14
)");
    
    ConfigLoader::instance().load("test_auth_config.yaml");
    AuthConfig config = AuthConfig::load(ConfigLoader::instance());
    
    // Verify custom values
    EXPECT_EQ(config.sessionKeyName, "my_user");
    EXPECT_EQ(config.passwordCost, 14);
    
    // Verify defaults for unspecified values
    EXPECT_EQ(config.rememberMeCookieName, "remember_me");
    EXPECT_EQ(config.passwordAlgorithm, "bcrypt");
    EXPECT_EQ(config.loginRoute, "/login");
}
