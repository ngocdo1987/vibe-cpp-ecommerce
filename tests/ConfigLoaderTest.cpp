#include <gtest/gtest.h>
#include <rapidcheck/gtest.h>
#include "ConfigLoader.h"
#include <fstream>
#include <filesystem>
#include <Poco/JSON/Object.h>

using namespace PocoWebFramework;

// Test fixture for ConfigLoader tests
class ConfigLoaderTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test directory
        testDir = "test_config_" + std::to_string(std::time(nullptr));
        std::filesystem::create_directories(testDir);
        
        // Clear any existing config
        ConfigLoader::instance().clear();
    }
    
    void TearDown() override {
        // Clean up test files
        if (std::filesystem::exists(testDir)) {
            std::filesystem::remove_all(testDir);
        }
        
        // Clear config
        ConfigLoader::instance().clear();
    }
    
    std::string testDir;
    
    // Helper to create a JSON config file
    void createJSONFile(const std::string& filename, const std::string& content) {
        std::string path = testDir + "/" + filename;
        std::ofstream file(path);
        file << content;
        file.close();
    }
    
    // Helper to create a YAML config file
    void createYAMLFile(const std::string& filename, const std::string& content) {
        std::string path = testDir + "/" + filename;
        std::ofstream file(path);
        file << content;
        file.close();
    }
    
    // Helper to create a TOML config file
    void createTOMLFile(const std::string& filename, const std::string& content) {
        std::string path = testDir + "/" + filename;
        std::ofstream file(path);
        file << content;
        file.close();
    }
};

// Unit test: Basic singleton behavior
TEST_F(ConfigLoaderTest, SingletonReturnsS ameInstance) {
    ConfigLoader& instance1 = ConfigLoader::instance();
    ConfigLoader& instance2 = ConfigLoader::instance();
    
    EXPECT_EQ(&instance1, &instance2);
}

// Unit test: Load JSON configuration
TEST_F(ConfigLoaderTest, LoadJSONConfiguration) {
    createJSONFile("config.json", R"({
        "app": {
            "name": "TestApp",
            "port": 8080
        }
    })");
    
    ConfigLoader::instance().load(testDir + "/config.json");
    
    EXPECT_EQ(ConfigLoader::instance().get<std::string>("app.name"), "TestApp");
    EXPECT_EQ(ConfigLoader::instance().get<int>("app.port"), 8080);
}

// Unit test: Load YAML configuration
TEST_F(ConfigLoaderTest, LoadYAMLConfiguration) {
    createYAMLFile("config.yaml", R"(
app:
  name: TestApp
  port: 8080
)");
    
    ConfigLoader::instance().load(testDir + "/config.yaml");
    
    EXPECT_EQ(ConfigLoader::instance().get<std::string>("app.name"), "TestApp");
    EXPECT_EQ(ConfigLoader::instance().get<int>("app.port"), 8080);
}

// Unit test: Load TOML configuration
TEST_F(ConfigLoaderTest, LoadTOMLConfiguration) {
    createTOMLFile("config.toml", R"(
[app]
name = "TestApp"
port = 8080
)");
    
    ConfigLoader::instance().load(testDir + "/config.toml");
    
    EXPECT_EQ(ConfigLoader::instance().get<std::string>("app.name"), "TestApp");
    EXPECT_EQ(ConfigLoader::instance().get<int>("app.port"), 8080);
}

// Unit test: Has method
TEST_F(ConfigLoaderTest, HasMethodDetectsKeys) {
    createJSONFile("config.json", R"({
        "app": {
            "name": "TestApp"
        }
    })");
    
    ConfigLoader::instance().load(testDir + "/config.json");
    
    EXPECT_TRUE(ConfigLoader::instance().has("app.name"));
    EXPECT_FALSE(ConfigLoader::instance().has("app.missing"));
    EXPECT_FALSE(ConfigLoader::instance().has("missing.key"));
}

// Unit test: Default values
TEST_F(ConfigLoaderTest, ReturnsDefaultForMissingKeys) {
    createJSONFile("config.json", R"({
        "app": {
            "name": "TestApp"
        }
    })");
    
    ConfigLoader::instance().load(testDir + "/config.json");
    
    EXPECT_EQ(ConfigLoader::instance().get<std::string>("missing.key", "default"), "default");
    EXPECT_EQ(ConfigLoader::instance().get<int>("missing.number", 42), 42);
}

// Feature: poco-web-framework, Property 19: Environment config overrides base config
RC_GTEST_PROP(ConfigLoaderPropertyTest, EnvironmentConfigOverridesBase, 
              (const std::string& key, const std::string& baseValue, const std::string& envValue)) {
    // Generate valid config key (alphanumeric, no special chars except dots)
    std::string cleanKey;
    for (char c : key) {
        if (std::isalnum(c)) {
            cleanKey += c;
        }
    }
    if (cleanKey.empty()) {
        cleanKey = "testkey";
    }
    
    // Ensure values are different
    RC_PRE(baseValue != envValue);
    
    // Create test directory
    std::string testDir = "test_prop19_" + std::to_string(std::time(nullptr)) + "_" + 
                          std::to_string(rand());
    std::filesystem::create_directories(testDir);
    
    // Create base config
    std::string baseConfig = "{\n  \"" + cleanKey + "\": \"" + baseValue + "\"\n}";
    std::ofstream baseFile(testDir + "/config.json");
    baseFile << baseConfig;
    baseFile.close();
    
    // Create environment config
    std::string envConfig = "{\n  \"" + cleanKey + "\": \"" + envValue + "\"\n}";
    std::ofstream envFile(testDir + "/config.development.json");
    envFile << envConfig;
    envFile.close();
    
    // Clear and load config
    ConfigLoader::instance().clear();
    ConfigLoader::instance().load(testDir + "/config.json", "development");
    
    // Verify environment value overrides base value
    std::string result = ConfigLoader::instance().get<std::string>(cleanKey, "");
    
    // Cleanup
    std::filesystem::remove_all(testDir);
    ConfigLoader::instance().clear();
    
    RC_ASSERT(result == envValue);
}

// Feature: poco-web-framework, Property 20: Dot notation config access
RC_GTEST_PROP(ConfigLoaderPropertyTest, DotNotationConfigAccess,
              (const std::string& section, const std::string& key, const std::string& value)) {
    // Generate valid keys (alphanumeric only)
    std::string cleanSection;
    for (char c : section) {
        if (std::isalnum(c)) {
            cleanSection += c;
        }
    }
    if (cleanSection.empty()) {
        cleanSection = "section";
    }
    
    std::string cleanKey;
    for (char c : key) {
        if (std::isalnum(c)) {
            cleanKey += c;
        }
    }
    if (cleanKey.empty()) {
        cleanKey = "key";
    }
    
    // Create test directory
    std::string testDir = "test_prop20_" + std::to_string(std::time(nullptr)) + "_" + 
                          std::to_string(rand());
    std::filesystem::create_directories(testDir);
    
    // Create nested config
    std::string config = "{\n  \"" + cleanSection + "\": {\n    \"" + cleanKey + 
                        "\": \"" + value + "\"\n  }\n}";
    std::ofstream file(testDir + "/config.json");
    file << config;
    file.close();
    
    // Load config
    ConfigLoader::instance().clear();
    ConfigLoader::instance().load(testDir + "/config.json");
    
    // Access using dot notation
    std::string dotKey = cleanSection + "." + cleanKey;
    std::string result = ConfigLoader::instance().get<std::string>(dotKey, "");
    
    // Cleanup
    std::filesystem::remove_all(testDir);
    ConfigLoader::instance().clear();
    
    RC_ASSERT(result == value);
}

// Feature: poco-web-framework, Property 21: Config Loader singleton
RC_GTEST_PROP(ConfigLoaderPropertyTest, ConfigLoaderSingleton, ()) {
    // Get multiple references to the singleton
    ConfigLoader& instance1 = ConfigLoader::instance();
    ConfigLoader& instance2 = ConfigLoader::instance();
    ConfigLoader& instance3 = ConfigLoader::instance();
    
    // All references should point to the same object
    RC_ASSERT(&instance1 == &instance2);
    RC_ASSERT(&instance2 == &instance3);
    RC_ASSERT(&instance1 == &instance3);
}

// Feature: poco-web-framework, Property 22: Config format parsing round-trip
RC_GTEST_PROP(ConfigLoaderPropertyTest, ConfigFormatParsingRoundTrip,
              (const std::string& key, int value)) {
    // Generate valid key
    std::string cleanKey;
    for (char c : key) {
        if (std::isalnum(c)) {
            cleanKey += c;
        }
    }
    if (cleanKey.empty()) {
        cleanKey = "testkey";
    }
    
    // Create test directory
    std::string testDir = "test_prop22_" + std::to_string(std::time(nullptr)) + "_" + 
                          std::to_string(rand());
    std::filesystem::create_directories(testDir);
    
    // Test JSON format
    {
        std::string jsonConfig = "{\n  \"" + cleanKey + "\": " + std::to_string(value) + "\n}";
        std::ofstream file(testDir + "/config.json");
        file << jsonConfig;
        file.close();
        
        ConfigLoader::instance().clear();
        ConfigLoader::instance().load(testDir + "/config.json");
        int jsonResult = ConfigLoader::instance().get<int>(cleanKey, 0);
        RC_ASSERT(jsonResult == value);
    }
    
    // Test YAML format
    {
        std::string yamlConfig = cleanKey + ": " + std::to_string(value) + "\n";
        std::ofstream file(testDir + "/config.yaml");
        file << yamlConfig;
        file.close();
        
        ConfigLoader::instance().clear();
        ConfigLoader::instance().load(testDir + "/config.yaml");
        int yamlResult = ConfigLoader::instance().get<int>(cleanKey, 0);
        RC_ASSERT(yamlResult == value);
    }
    
    // Test TOML format
    {
        std::string tomlConfig = cleanKey + " = " + std::to_string(value) + "\n";
        std::ofstream file(testDir + "/config.toml");
        file << tomlConfig;
        file.close();
        
        ConfigLoader::instance().clear();
        ConfigLoader::instance().load(testDir + "/config.toml");
        int tomlResult = ConfigLoader::instance().get<int>(cleanKey, 0);
        RC_ASSERT(tomlResult == value);
    }
    
    // Cleanup
    std::filesystem::remove_all(testDir);
    ConfigLoader::instance().clear();
}
