#include <gtest/gtest.h>
#include <rapidcheck/gtest.h>
#include "HelperRegistry.h"
#include <Poco/Dynamic/Var.h>
#include <string>
#include <vector>

using namespace PocoWebFramework;

// Test fixture for HelperRegistry tests
class HelperRegistryTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Clear any previously registered helpers
        HelperRegistry::instance().clear();
    }
    
    void TearDown() override {
        // Clean up after tests
        HelperRegistry::instance().clear();
    }
};

// Unit test: Basic helper registration and invocation
TEST_F(HelperRegistryTest, BasicRegistrationAndInvocation) {
    auto& registry = HelperRegistry::instance();
    
    // Register a simple helper that adds two numbers
    registry.registerHelper("add", [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        if (args.size() != 2) {
            throw std::runtime_error("add requires 2 arguments");
        }
        int a = args[0].convert<int>();
        int b = args[1].convert<int>();
        return a + b;
    });
    
    // Call the helper
    auto result = registry.call("add", {5, 3});
    
    EXPECT_EQ(result.convert<int>(), 8);
}

// Unit test: Has method detects registered helpers
TEST_F(HelperRegistryTest, HasMethodDetectsRegisteredHelpers) {
    auto& registry = HelperRegistry::instance();
    
    registry.registerHelper("test", [](const std::vector<Poco::Dynamic::Var>& args) {
        return Poco::Dynamic::Var("result");
    });
    
    EXPECT_TRUE(registry.has("test"));
    EXPECT_FALSE(registry.has("nonexistent"));
}

// Unit test: Call throws for unregistered helper
TEST_F(HelperRegistryTest, CallThrowsForUnregisteredHelper) {
    auto& registry = HelperRegistry::instance();
    
    EXPECT_THROW({
        registry.call("nonexistent");
    }, std::runtime_error);
}

// Unit test: Register throws for duplicate helper name
TEST_F(HelperRegistryTest, RegisterThrowsForDuplicateHelperName) {
    auto& registry = HelperRegistry::instance();
    
    registry.registerHelper("duplicate", [](const std::vector<Poco::Dynamic::Var>& args) {
        return Poco::Dynamic::Var(1);
    });
    
    EXPECT_THROW({
        registry.registerHelper("duplicate", [](const std::vector<Poco::Dynamic::Var>& args) {
            return Poco::Dynamic::Var(2);
        });
    }, std::runtime_error);
}

// Unit test: Multiple different helpers
TEST_F(HelperRegistryTest, MultipleDifferentHelpers) {
    auto& registry = HelperRegistry::instance();
    
    registry.registerHelper("upper", [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        std::string str = args[0].convert<std::string>();
        std::transform(str.begin(), str.end(), str.begin(), ::toupper);
        return str;
    });
    
    registry.registerHelper("multiply", [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        int a = args[0].convert<int>();
        int b = args[1].convert<int>();
        return a * b;
    });
    
    auto result1 = registry.call("upper", {std::string("hello")});
    auto result2 = registry.call("multiply", {4, 5});
    
    EXPECT_EQ(result1.convert<std::string>(), "HELLO");
    EXPECT_EQ(result2.convert<int>(), 20);
}

// Unit test: Helper with no arguments
TEST_F(HelperRegistryTest, HelperWithNoArguments) {
    auto& registry = HelperRegistry::instance();
    
    registry.registerHelper("getConstant", [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        return 42;
    });
    
    auto result = registry.call("getConstant");
    
    EXPECT_EQ(result.convert<int>(), 42);
}

// Unit test: Helper with multiple arguments
TEST_F(HelperRegistryTest, HelperWithMultipleArguments) {
    auto& registry = HelperRegistry::instance();
    
    registry.registerHelper("concat", [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        std::string result;
        for (const auto& arg : args) {
            result += arg.convert<std::string>();
        }
        return result;
    });
    
    auto result = registry.call("concat", {
        std::string("Hello"),
        std::string(" "),
        std::string("World"),
        std::string("!")
    });
    
    EXPECT_EQ(result.convert<std::string>(), "Hello World!");
}

// Unit test: Remove helper
TEST_F(HelperRegistryTest, RemoveHelper) {
    auto& registry = HelperRegistry::instance();
    
    registry.registerHelper("test", [](const std::vector<Poco::Dynamic::Var>& args) {
        return Poco::Dynamic::Var(1);
    });
    
    EXPECT_TRUE(registry.has("test"));
    
    bool removed = registry.remove("test");
    
    EXPECT_TRUE(removed);
    EXPECT_FALSE(registry.has("test"));
}

// Unit test: Remove non-existent helper returns false
TEST_F(HelperRegistryTest, RemoveNonExistentHelperReturnsFalse) {
    auto& registry = HelperRegistry::instance();
    
    bool removed = registry.remove("nonexistent");
    
    EXPECT_FALSE(removed);
}

// Unit test: Get helper names
TEST_F(HelperRegistryTest, GetHelperNames) {
    auto& registry = HelperRegistry::instance();
    
    registry.registerHelper("helper1", [](const std::vector<Poco::Dynamic::Var>& args) {
        return Poco::Dynamic::Var(1);
    });
    
    registry.registerHelper("helper2", [](const std::vector<Poco::Dynamic::Var>& args) {
        return Poco::Dynamic::Var(2);
    });
    
    registry.registerHelper("helper3", [](const std::vector<Poco::Dynamic::Var>& args) {
        return Poco::Dynamic::Var(3);
    });
    
    auto names = registry.getHelperNames();
    
    EXPECT_EQ(names.size(), 3);
    EXPECT_TRUE(std::find(names.begin(), names.end(), "helper1") != names.end());
    EXPECT_TRUE(std::find(names.begin(), names.end(), "helper2") != names.end());
    EXPECT_TRUE(std::find(names.begin(), names.end(), "helper3") != names.end());
}

// Unit test: Clear removes all helpers
TEST_F(HelperRegistryTest, ClearRemovesAllHelpers) {
    auto& registry = HelperRegistry::instance();
    
    registry.registerHelper("helper1", [](const std::vector<Poco::Dynamic::Var>& args) {
        return Poco::Dynamic::Var(1);
    });
    
    registry.registerHelper("helper2", [](const std::vector<Poco::Dynamic::Var>& args) {
        return Poco::Dynamic::Var(2);
    });
    
    EXPECT_EQ(registry.getHelperNames().size(), 2);
    
    registry.clear();
    
    EXPECT_EQ(registry.getHelperNames().size(), 0);
    EXPECT_FALSE(registry.has("helper1"));
    EXPECT_FALSE(registry.has("helper2"));
}

// Unit test: Singleton behavior - same instance
TEST_F(HelperRegistryTest, SingletonBehaviorSameInstance) {
    auto& registry1 = HelperRegistry::instance();
    auto& registry2 = HelperRegistry::instance();
    
    EXPECT_EQ(&registry1, &registry2);
}

// Unit test: Helper registered in one access is available in another
TEST_F(HelperRegistryTest, HelperRegisteredInOneAccessAvailableInAnother) {
    auto& registry1 = HelperRegistry::instance();
    
    registry1.registerHelper("shared", [](const std::vector<Poco::Dynamic::Var>& args) {
        return Poco::Dynamic::Var(100);
    });
    
    auto& registry2 = HelperRegistry::instance();
    
    EXPECT_TRUE(registry2.has("shared"));
    auto result = registry2.call("shared");
    EXPECT_EQ(result.convert<int>(), 100);
}

// Feature: poco-web-framework, Property 23: Custom helper registration and invocation
RC_GTEST_PROP(HelperRegistryPropertyTest, CustomHelperRegistrationAndInvocation,
              (const std::string& helperName, int returnValue)) {
    // Skip empty helper names
    RC_PRE(!helperName.empty());
    
    // Clear registry for this test
    HelperRegistry::instance().clear();
    
    auto& registry = HelperRegistry::instance();
    
    // Register a helper that returns the given value
    registry.registerHelper(helperName, [returnValue](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        return returnValue;
    });
    
    // Helper should be registered
    RC_ASSERT(registry.has(helperName));
    
    // Helper should be callable
    auto result = registry.call(helperName);
    
    // Result should match the expected value
    RC_ASSERT(result.convert<int>() == returnValue);
}

// Additional property test: Helper with arguments
RC_GTEST_PROP(HelperRegistryPropertyTest, HelperWithArgumentsReturnsCorrectResult,
              (const std::string& helperName, int arg1, int arg2)) {
    // Skip empty helper names
    RC_PRE(!helperName.empty());
    
    // Clear registry for this test
    HelperRegistry::instance().clear();
    
    auto& registry = HelperRegistry::instance();
    
    // Register a helper that adds two arguments
    registry.registerHelper(helperName, [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        if (args.size() != 2) {
            return 0;
        }
        return args[0].convert<int>() + args[1].convert<int>();
    });
    
    // Call the helper with arguments
    auto result = registry.call(helperName, {arg1, arg2});
    
    // Result should be the sum of the arguments
    RC_ASSERT(result.convert<int>() == (arg1 + arg2));
}

// Additional property test: Multiple helpers don't interfere
RC_GTEST_PROP(HelperRegistryPropertyTest, MultipleHelpersDoNotInterfere,
              (const std::string& name1, const std::string& name2, int value1, int value2)) {
    // Skip empty names and ensure names are different
    RC_PRE(!name1.empty() && !name2.empty());
    RC_PRE(name1 != name2);
    
    // Clear registry for this test
    HelperRegistry::instance().clear();
    
    auto& registry = HelperRegistry::instance();
    
    // Register two different helpers
    registry.registerHelper(name1, [value1](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        return value1;
    });
    
    registry.registerHelper(name2, [value2](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        return value2;
    });
    
    // Both helpers should be registered
    RC_ASSERT(registry.has(name1));
    RC_ASSERT(registry.has(name2));
    
    // Each helper should return its own value
    auto result1 = registry.call(name1);
    auto result2 = registry.call(name2);
    
    RC_ASSERT(result1.convert<int>() == value1);
    RC_ASSERT(result2.convert<int>() == value2);
}

// Additional property test: Thread safety
RC_GTEST_PROP(HelperRegistryPropertyTest, ThreadSafeAccess,
              (const std::string& helperName, int returnValue)) {
    // Skip empty helper names
    RC_PRE(!helperName.empty());
    
    // Clear registry for this test
    HelperRegistry::instance().clear();
    
    auto& registry = HelperRegistry::instance();
    
    // Register a helper
    registry.registerHelper(helperName, [returnValue](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        return returnValue;
    });
    
    // Call from multiple threads simultaneously
    const int threadCount = 10;
    std::vector<std::thread> threads;
    std::vector<int> results(threadCount);
    
    for (int i = 0; i < threadCount; i++) {
        threads.emplace_back([&registry, &helperName, &results, i]() {
            auto result = registry.call(helperName);
            results[i] = result.convert<int>();
        });
    }
    
    // Wait for all threads
    for (auto& thread : threads) {
        thread.join();
    }
    
    // All threads should have received the same result
    for (int i = 0; i < threadCount; i++) {
        RC_ASSERT(results[i] == returnValue);
    }
}
