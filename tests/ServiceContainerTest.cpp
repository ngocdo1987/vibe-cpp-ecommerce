#include <gtest/gtest.h>
#include <rapidcheck/gtest.h>
#include "ServiceContainer.h"
#include <memory>
#include <string>
#include <atomic>

// Test service classes
class TestService {
public:
    TestService() : value(0) {}
    explicit TestService(int v) : value(v) {}
    int value;
    
    void setValue(int v) { value = v; }
    int getValue() const { return value; }
};

class AnotherService {
public:
    AnotherService() : name("default") {}
    explicit AnotherService(const std::string& n) : name(n) {}
    std::string name;
};

// Counter to track factory invocations
static std::atomic<int> factoryCallCount{0};

class CountedService {
public:
    CountedService() {
        factoryCallCount++;
    }
    int id;
};

// Test fixture for ServiceContainer tests
class ServiceContainerTest : public ::testing::Test {
protected:
    void SetUp() override {
        container = std::make_unique<ServiceContainer>();
        factoryCallCount = 0;
    }
    
    void TearDown() override {
        container.reset();
        factoryCallCount = 0;
    }
    
    std::unique_ptr<ServiceContainer> container;
};

// Unit test: Basic service registration and resolution
TEST_F(ServiceContainerTest, BasicRegistrationAndResolution) {
    container->registerService<TestService>("test", []() {
        return std::make_shared<TestService>(42);
    });
    
    auto service = container->resolve<TestService>("test");
    
    EXPECT_NE(service, nullptr);
    EXPECT_EQ(service->getValue(), 42);
}

// Unit test: Has method detects registered services
TEST_F(ServiceContainerTest, HasMethodDetectsRegisteredServices) {
    container->registerService<TestService>("test", []() {
        return std::make_shared<TestService>();
    });
    
    EXPECT_TRUE(container->has("test"));
    EXPECT_FALSE(container->has("nonexistent"));
}

// Unit test: Resolve throws for unregistered service
TEST_F(ServiceContainerTest, ResolveThrowsForUnregisteredService) {
    EXPECT_THROW({
        container->resolve<TestService>("nonexistent");
    }, std::runtime_error);
}

// Unit test: Multiple different services
TEST_F(ServiceContainerTest, MultipleDifferentServices) {
    container->registerService<TestService>("service1", []() {
        return std::make_shared<TestService>(100);
    });
    
    container->registerService<AnotherService>("service2", []() {
        return std::make_shared<AnotherService>("hello");
    });
    
    auto s1 = container->resolve<TestService>("service1");
    auto s2 = container->resolve<AnotherService>("service2");
    
    EXPECT_EQ(s1->getValue(), 100);
    EXPECT_EQ(s2->name, "hello");
}

// Unit test: Singleton behavior - same instance returned
TEST_F(ServiceContainerTest, SingletonBehaviorSameInstance) {
    container->registerService<TestService>("test", []() {
        return std::make_shared<TestService>(42);
    });
    
    auto service1 = container->resolve<TestService>("test");
    auto service2 = container->resolve<TestService>("test");
    
    EXPECT_EQ(service1.get(), service2.get());
}

// Unit test: Lazy loading - factory not called until resolve
TEST_F(ServiceContainerTest, LazyLoadingFactoryNotCalledUntilResolve) {
    factoryCallCount = 0;
    
    container->registerService<CountedService>("counted", []() {
        return std::make_shared<CountedService>();
    });
    
    EXPECT_EQ(factoryCallCount, 0);
    
    container->resolve<CountedService>("counted");
    
    EXPECT_EQ(factoryCallCount, 1);
}

// Unit test: Factory called only once (singleton + lazy loading)
TEST_F(ServiceContainerTest, FactoryCalledOnlyOnce) {
    factoryCallCount = 0;
    
    container->registerService<CountedService>("counted", []() {
        return std::make_shared<CountedService>();
    });
    
    container->resolve<CountedService>("counted");
    container->resolve<CountedService>("counted");
    container->resolve<CountedService>("counted");
    
    EXPECT_EQ(factoryCallCount, 1);
}

// Unit test: Clear instances resets cache
TEST_F(ServiceContainerTest, ClearInstancesResetsCache) {
    factoryCallCount = 0;
    
    container->registerService<CountedService>("counted", []() {
        return std::make_shared<CountedService>();
    });
    
    auto service1 = container->resolve<CountedService>("counted");
    EXPECT_EQ(factoryCallCount, 1);
    
    container->clearInstances();
    
    auto service2 = container->resolve<CountedService>("counted");
    EXPECT_EQ(factoryCallCount, 2);
    
    // After clear, we get a different instance
    EXPECT_NE(service1.get(), service2.get());
}

// Feature: poco-web-framework, Property 24: Service registration enables resolution
RC_GTEST_PROP(ServiceContainerPropertyTest, ServiceRegistrationEnablesResolution,
              (const std::string& serviceName, int serviceValue)) {
    // Skip empty service names
    RC_PRE(!serviceName.empty());
    
    ServiceContainer container;
    
    // Register service with the given name and value
    container.registerService<TestService>(serviceName, [serviceValue]() {
        return std::make_shared<TestService>(serviceValue);
    });
    
    // Service should be registered
    RC_ASSERT(container.has(serviceName));
    
    // Service should be resolvable
    auto service = container.resolve<TestService>(serviceName);
    RC_ASSERT(service != nullptr);
    
    // Service should have the correct value
    RC_ASSERT(service->getValue() == serviceValue);
}

// Feature: poco-web-framework, Property 25: Service lazy loading
RC_GTEST_PROP(ServiceContainerPropertyTest, ServiceLazyLoading,
              (const std::string& serviceName)) {
    // Skip empty service names
    RC_PRE(!serviceName.empty());
    
    ServiceContainer container;
    
    // Use a local counter to track factory calls for this test
    std::shared_ptr<std::atomic<int>> callCount = std::make_shared<std::atomic<int>>(0);
    
    // Register service with a factory that increments the counter
    container.registerService<TestService>(serviceName, [callCount]() {
        (*callCount)++;
        return std::make_shared<TestService>();
    });
    
    // Factory should not be called yet (lazy loading)
    RC_ASSERT(callCount->load() == 0);
    
    // Resolve the service
    auto service = container.resolve<TestService>(serviceName);
    
    // Factory should have been called exactly once
    RC_ASSERT(callCount->load() == 1);
    RC_ASSERT(service != nullptr);
}

// Feature: poco-web-framework, Property 26: Service singleton behavior
RC_GTEST_PROP(ServiceContainerPropertyTest, ServiceSingletonBehavior,
              (const std::string& serviceName, int resolveCount)) {
    // Skip empty service names and limit resolve count to reasonable range
    RC_PRE(!serviceName.empty());
    RC_PRE(resolveCount > 0 && resolveCount <= 100);
    
    ServiceContainer container;
    
    // Use a local counter to track factory calls
    std::shared_ptr<std::atomic<int>> callCount = std::make_shared<std::atomic<int>>(0);
    
    // Register service
    container.registerService<TestService>(serviceName, [callCount]() {
        (*callCount)++;
        return std::make_shared<TestService>();
    });
    
    // Resolve the service multiple times
    std::vector<std::shared_ptr<TestService>> instances;
    for (int i = 0; i < resolveCount; i++) {
        instances.push_back(container.resolve<TestService>(serviceName));
    }
    
    // Factory should have been called exactly once (singleton behavior)
    RC_ASSERT(callCount->load() == 1);
    
    // All instances should be the same pointer (singleton)
    for (int i = 1; i < resolveCount; i++) {
        RC_ASSERT(instances[0].get() == instances[i].get());
    }
}

// Additional property test: Thread safety of resolution
RC_GTEST_PROP(ServiceContainerPropertyTest, ThreadSafeResolution,
              (const std::string& serviceName)) {
    // Skip empty service names
    RC_PRE(!serviceName.empty());
    
    ServiceContainer container;
    
    // Use a local counter
    std::shared_ptr<std::atomic<int>> callCount = std::make_shared<std::atomic<int>>(0);
    
    // Register service
    container.registerService<TestService>(serviceName, [callCount]() {
        (*callCount)++;
        // Simulate some work
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        return std::make_shared<TestService>();
    });
    
    // Resolve from multiple threads simultaneously
    const int threadCount = 10;
    std::vector<std::thread> threads;
    std::vector<std::shared_ptr<TestService>> results(threadCount);
    
    for (int i = 0; i < threadCount; i++) {
        threads.emplace_back([&container, &serviceName, &results, i]() {
            results[i] = container.resolve<TestService>(serviceName);
        });
    }
    
    // Wait for all threads
    for (auto& thread : threads) {
        thread.join();
    }
    
    // Factory should have been called exactly once despite concurrent access
    RC_ASSERT(callCount->load() == 1);
    
    // All threads should have received the same instance
    for (int i = 1; i < threadCount; i++) {
        RC_ASSERT(results[0].get() == results[i].get());
    }
}
