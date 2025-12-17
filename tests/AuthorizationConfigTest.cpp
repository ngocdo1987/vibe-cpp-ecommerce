#include <gtest/gtest.h>
#include "../src/AuthorizationConfig.h"
#include "../src/ConfigLoader.h"
#include <fstream>
#include <filesystem>

using namespace PocoWebFramework;

class AuthorizationConfigTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create a temporary config directory
        std::filesystem::create_directories("test_config");
    }
    
    void TearDown() override {
        // Clean up temporary config files
        std::filesystem::remove_all("test_config");
        ConfigLoader::instance().clear();
    }
    
    void createConfigFile(const std::string& filename, const std::string& content) {
        std::ofstream file("test_config/" + filename);
        file << content;
        file.close();
    }
};

TEST_F(AuthorizationConfigTest, LoadDefaultValues) {
    // Create minimal config file
    createConfigFile("config.yaml", "app:\n  name: test\n");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    auto config = AuthorizationConfig::load(ConfigLoader::instance());
    
    // Verify default values
    EXPECT_TRUE(config.cacheEnabled);
    EXPECT_EQ(300, config.cacheTTL);
    EXPECT_EQ(10000, config.cacheMaxSize);
    EXPECT_TRUE(config.auditEnabled);
    EXPECT_FALSE(config.auditLogGranted);
    EXPECT_EQ(90, config.auditRetentionDays);
    EXPECT_EQ(".", config.permissionSeparator);
    EXPECT_TRUE(config.defaultPermissions.empty());
    EXPECT_FALSE(config.verboseErrors);
}

TEST_F(AuthorizationConfigTest, LoadCustomCacheSettings) {
    createConfigFile("config.yaml", R"(
authorization:
  cache:
    enabled: false
    ttl: 600
    max_size: 5000
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    auto config = AuthorizationConfig::load(ConfigLoader::instance());
    
    EXPECT_FALSE(config.cacheEnabled);
    EXPECT_EQ(600, config.cacheTTL);
    EXPECT_EQ(5000, config.cacheMaxSize);
}

TEST_F(AuthorizationConfigTest, LoadCustomAuditSettings) {
    createConfigFile("config.yaml", R"(
authorization:
  audit:
    enabled: false
    log_granted: true
    retention_days: 180
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    auto config = AuthorizationConfig::load(ConfigLoader::instance());
    
    EXPECT_FALSE(config.auditEnabled);
    EXPECT_TRUE(config.auditLogGranted);
    EXPECT_EQ(180, config.auditRetentionDays);
}

TEST_F(AuthorizationConfigTest, LoadCustomPermissionSettings) {
    createConfigFile("config.yaml", R"(
authorization:
  permissions:
    separator: ":"
    default_permissions: "profile.read, profile.update"
  errors:
    verbose: true
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    auto config = AuthorizationConfig::load(ConfigLoader::instance());
    
    EXPECT_EQ(":", config.permissionSeparator);
    EXPECT_EQ(2, config.defaultPermissions.size());
    EXPECT_EQ("profile.read", config.defaultPermissions[0]);
    EXPECT_EQ("profile.update", config.defaultPermissions[1]);
    EXPECT_TRUE(config.verboseErrors);
}

TEST_F(AuthorizationConfigTest, ValidateNegativeCacheTTL) {
    createConfigFile("config.yaml", R"(
authorization:
  cache:
    ttl: -1
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    
    EXPECT_THROW({
        auto config = AuthorizationConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

TEST_F(AuthorizationConfigTest, ValidateExcessiveCacheTTL) {
    createConfigFile("config.yaml", R"(
authorization:
  cache:
    ttl: 90000
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    
    EXPECT_THROW({
        auto config = AuthorizationConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

TEST_F(AuthorizationConfigTest, ValidateZeroCacheMaxSize) {
    createConfigFile("config.yaml", R"(
authorization:
  cache:
    max_size: 0
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    
    EXPECT_THROW({
        auto config = AuthorizationConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

TEST_F(AuthorizationConfigTest, ValidateExcessiveCacheMaxSize) {
    createConfigFile("config.yaml", R"(
authorization:
  cache:
    max_size: 2000000
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    
    EXPECT_THROW({
        auto config = AuthorizationConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

TEST_F(AuthorizationConfigTest, ValidateNegativeAuditRetention) {
    createConfigFile("config.yaml", R"(
authorization:
  audit:
    retention_days: -10
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    
    EXPECT_THROW({
        auto config = AuthorizationConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

TEST_F(AuthorizationConfigTest, ValidateExcessiveAuditRetention) {
    createConfigFile("config.yaml", R"(
authorization:
  audit:
    retention_days: 5000
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    
    EXPECT_THROW({
        auto config = AuthorizationConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

TEST_F(AuthorizationConfigTest, ValidateEmptyPermissionSeparator) {
    createConfigFile("config.yaml", R"(
authorization:
  permissions:
    separator: ""
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    
    EXPECT_THROW({
        auto config = AuthorizationConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

TEST_F(AuthorizationConfigTest, ValidateMultiCharPermissionSeparator) {
    createConfigFile("config.yaml", R"(
authorization:
  permissions:
    separator: "::"
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    
    EXPECT_THROW({
        auto config = AuthorizationConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

TEST_F(AuthorizationConfigTest, ValidateInvalidDefaultPermissionFormat) {
    createConfigFile("config.yaml", R"(
authorization:
  permissions:
    separator: "."
    default_permissions: "invalidpermission"
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    
    EXPECT_THROW({
        auto config = AuthorizationConfig::load(ConfigLoader::instance());
    }, std::invalid_argument);
}

TEST_F(AuthorizationConfigTest, ValidateValidDefaultPermissionFormat) {
    createConfigFile("config.yaml", R"(
authorization:
  permissions:
    separator: "."
    default_permissions: "profile.read, posts.create"
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    
    EXPECT_NO_THROW({
        auto config = AuthorizationConfig::load(ConfigLoader::instance());
        EXPECT_EQ(2, config.defaultPermissions.size());
    });
}

TEST_F(AuthorizationConfigTest, LoadCompleteConfiguration) {
    createConfigFile("config.yaml", R"(
authorization:
  cache:
    enabled: true
    ttl: 450
    max_size: 15000
  audit:
    enabled: true
    log_granted: true
    retention_days: 120
  permissions:
    separator: "."
    default_permissions: "profile.read, profile.update, dashboard.view"
  errors:
    verbose: false
)");
    
    ConfigLoader::instance().load("test_config/config.yaml");
    auto config = AuthorizationConfig::load(ConfigLoader::instance());
    
    // Verify all settings
    EXPECT_TRUE(config.cacheEnabled);
    EXPECT_EQ(450, config.cacheTTL);
    EXPECT_EQ(15000, config.cacheMaxSize);
    EXPECT_TRUE(config.auditEnabled);
    EXPECT_TRUE(config.auditLogGranted);
    EXPECT_EQ(120, config.auditRetentionDays);
    EXPECT_EQ(".", config.permissionSeparator);
    EXPECT_EQ(3, config.defaultPermissions.size());
    EXPECT_EQ("profile.read", config.defaultPermissions[0]);
    EXPECT_EQ("profile.update", config.defaultPermissions[1]);
    EXPECT_EQ("dashboard.view", config.defaultPermissions[2]);
    EXPECT_FALSE(config.verboseErrors);
}

TEST_F(AuthorizationConfigTest, ValidateMethodCallsValidation) {
    AuthorizationConfig config;
    config.cacheTTL = -100;
    
    EXPECT_THROW(config.validate(), std::invalid_argument);
}

// Task 12.4: Test that configuration is loaded from file on initialization
// Validates Requirement 11.1
TEST_F(AuthorizationConfigTest, LoadConfigurationFromFileOnInitialization) {
    // Create a config file with authorization settings
    createConfigFile("authorization_config.yaml", R"(
authorization:
  cache:
    enabled: false
    ttl: 600
    max_size: 5000
  audit:
    enabled: false
    log_granted: true
    retention_days: 180
  permissions:
    separator: ":"
    default_permissions: "profile.read, profile.update"
  errors:
    verbose: true
)");
    
    // Initialize ConfigLoader with the file
    ConfigLoader::instance().load("test_config/authorization_config.yaml");
    
    // Load authorization configuration - this should read from the file
    auto config = AuthorizationConfig::load(ConfigLoader::instance());
    
    // Verify that values were loaded from the file, not defaults
    // Cache settings
    EXPECT_FALSE(config.cacheEnabled) << "Cache enabled should be loaded from file (false), not default (true)";
    EXPECT_EQ(600, config.cacheTTL) << "Cache TTL should be loaded from file (600), not default (300)";
    EXPECT_EQ(5000, config.cacheMaxSize) << "Cache max size should be loaded from file (5000), not default (10000)";
    
    // Audit settings
    EXPECT_FALSE(config.auditEnabled) << "Audit enabled should be loaded from file (false), not default (true)";
    EXPECT_TRUE(config.auditLogGranted) << "Audit log granted should be loaded from file (true), not default (false)";
    EXPECT_EQ(180, config.auditRetentionDays) << "Audit retention should be loaded from file (180), not default (90)";
    
    // Permission settings
    EXPECT_EQ(":", config.permissionSeparator) << "Permission separator should be loaded from file (:), not default (.)";
    EXPECT_EQ(2, config.defaultPermissions.size()) << "Default permissions should be loaded from file";
    EXPECT_EQ("profile.read", config.defaultPermissions[0]);
    EXPECT_EQ("profile.update", config.defaultPermissions[1]);
    
    // Error settings
    EXPECT_TRUE(config.verboseErrors) << "Verbose errors should be loaded from file (true), not default (false)";
}

// Task 12.4: Test that missing configuration file uses defaults
// Validates Requirement 11.1 (fallback behavior)
TEST_F(AuthorizationConfigTest, LoadConfigurationWithMissingFile) {
    // Create a minimal config file without authorization section
    createConfigFile("minimal_config.yaml", R"(
app:
  name: test_app
)");
    
    // Initialize ConfigLoader with the file
    ConfigLoader::instance().load("test_config/minimal_config.yaml");
    
    // Load authorization configuration - should use defaults since no authorization section exists
    auto config = AuthorizationConfig::load(ConfigLoader::instance());
    
    // Verify that default values are used
    EXPECT_TRUE(config.cacheEnabled) << "Should use default cache enabled (true)";
    EXPECT_EQ(300, config.cacheTTL) << "Should use default cache TTL (300)";
    EXPECT_EQ(10000, config.cacheMaxSize) << "Should use default cache max size (10000)";
    EXPECT_TRUE(config.auditEnabled) << "Should use default audit enabled (true)";
    EXPECT_FALSE(config.auditLogGranted) << "Should use default audit log granted (false)";
    EXPECT_EQ(90, config.auditRetentionDays) << "Should use default audit retention (90)";
    EXPECT_EQ(".", config.permissionSeparator) << "Should use default permission separator (.)";
    EXPECT_TRUE(config.defaultPermissions.empty()) << "Should use default empty permissions list";
    EXPECT_FALSE(config.verboseErrors) << "Should use default verbose errors (false)";
}

// Task 12.4: Test that partial configuration merges with defaults
// Validates Requirement 11.1 (partial configuration behavior)
TEST_F(AuthorizationConfigTest, LoadPartialConfigurationMergesWithDefaults) {
    // Create a config file with only some authorization settings
    createConfigFile("partial_config.yaml", R"(
authorization:
  cache:
    enabled: false
  permissions:
    separator: "-"
)");
    
    // Initialize ConfigLoader with the file
    ConfigLoader::instance().load("test_config/partial_config.yaml");
    
    // Load authorization configuration
    auto config = AuthorizationConfig::load(ConfigLoader::instance());
    
    // Verify that specified values are loaded from file
    EXPECT_FALSE(config.cacheEnabled) << "Cache enabled should be loaded from file (false)";
    EXPECT_EQ("-", config.permissionSeparator) << "Permission separator should be loaded from file (-)";
    
    // Verify that unspecified values use defaults
    EXPECT_EQ(300, config.cacheTTL) << "Cache TTL should use default (300) since not in file";
    EXPECT_EQ(10000, config.cacheMaxSize) << "Cache max size should use default (10000) since not in file";
    EXPECT_TRUE(config.auditEnabled) << "Audit enabled should use default (true) since not in file";
    EXPECT_FALSE(config.auditLogGranted) << "Audit log granted should use default (false) since not in file";
    EXPECT_EQ(90, config.auditRetentionDays) << "Audit retention should use default (90) since not in file";
    EXPECT_TRUE(config.defaultPermissions.empty()) << "Default permissions should use default (empty) since not in file";
    EXPECT_FALSE(config.verboseErrors) << "Verbose errors should use default (false) since not in file";
}
