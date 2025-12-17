# Testing ServiceContainer

This document describes how to test the ServiceContainer implementation.

## Overview

The ServiceContainer has been implemented with the following features:
- Service registration with factory functions (Requirement 8.1)
- Lazy loading mechanism (Requirement 8.2)
- Singleton instance caching (Requirement 8.3)
- Thread-safe resolution with mutex protection (Requirement 8.4)

## Implementation Files

- `src/ServiceContainer.h` - Header file with template implementation
- `src/ServiceContainer.cpp` - Empty implementation file (header-only due to templates)
- `tests/ServiceContainerTest.cpp` - Unit tests and property-based tests

## Running Tests

### Prerequisites

Before running tests, ensure external dependencies are set up:

**Linux/macOS:**
```bash
./setup_external.sh
```

**Windows:**
```cmd
setup_external.bat
```

### Build and Test

```bash
# Configure
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug

# Build
cmake --build build --config Debug

# Run all tests
cd build
ctest --output-on-failure

# Run only ServiceContainer tests
./tests/framework_tests --gtest_filter="ServiceContainer*"
```

## Test Coverage

### Unit Tests

1. **BasicRegistrationAndResolution** - Tests basic service registration and resolution
2. **HasMethodDetectsRegisteredServices** - Tests the `has()` method
3. **ResolveThrowsForUnregisteredService** - Tests exception handling
4. **MultipleDifferentServices** - Tests multiple services with different types
5. **SingletonBehaviorSameInstance** - Tests that same instance is returned
6. **LazyLoadingFactoryNotCalledUntilResolve** - Tests lazy loading
7. **FactoryCalledOnlyOnce** - Tests factory is called only once
8. **ClearInstancesResetsCache** - Tests cache clearing

### Property-Based Tests

1. **Property 24: Service registration enables resolution**
   - For any service name and value, registration should enable resolution
   - Validates Requirements 8.1

2. **Property 25: Service lazy loading**
   - For any service name, factory should not be called until first resolve
   - Validates Requirements 8.2

3. **Property 26: Service singleton behavior**
   - For any service name and number of resolve calls, factory should be called exactly once
   - All resolved instances should be the same pointer
   - Validates Requirements 8.3

4. **Thread safety property**
   - For any service name, concurrent resolution from multiple threads should:
     - Call factory exactly once
     - Return the same instance to all threads
   - Validates Requirements 8.4

## Expected Results

All tests should pass. The property-based tests run 100 iterations each with randomly generated inputs to verify the properties hold across all valid inputs.

## Manual Testing

You can manually test the ServiceContainer with this example:

```cpp
#include "ServiceContainer.h"
#include <iostream>

class MyService {
public:
    MyService(int value) : _value(value) {}
    int getValue() const { return _value; }
private:
    int _value;
};

int main() {
    ServiceContainer container;
    
    // Register a service
    container.registerService<MyService>("myservice", []() {
        std::cout << "Factory called!" << std::endl;
        return std::make_shared<MyService>(42);
    });
    
    // Check if registered
    std::cout << "Has myservice: " << container.has("myservice") << std::endl;
    
    // Resolve (factory will be called here)
    auto service1 = container.resolve<MyService>("myservice");
    std::cout << "Service1 value: " << service1->getValue() << std::endl;
    
    // Resolve again (factory will NOT be called, returns cached instance)
    auto service2 = container.resolve<MyService>("myservice");
    std::cout << "Service2 value: " << service2->getValue() << std::endl;
    
    // Verify singleton behavior
    std::cout << "Same instance: " << (service1.get() == service2.get()) << std::endl;
    
    return 0;
}
```

Expected output:
```
Has myservice: 1
Factory called!
Service1 value: 42
Service2 value: 42
Same instance: 1
```

## Troubleshooting

### Build Errors

If you encounter build errors:
1. Ensure C++17 compiler is available
2. Verify Poco libraries are installed
3. Check that external dependencies (RapidCheck) are set up

### Test Failures

If property-based tests fail:
1. Check the counterexample provided by RapidCheck
2. Verify thread-safety with thread sanitizer: `cmake -DCMAKE_CXX_FLAGS="-fsanitize=thread" ..`
3. Review the test output for specific assertion failures

## Next Steps

After verifying the ServiceContainer implementation:
1. Proceed to task 4.2: Write property test for service registration and resolution
2. Proceed to task 4.3: Write property test for lazy loading
3. Proceed to task 4.4: Write property test for singleton behavior

Note: The property tests have already been implemented in ServiceContainerTest.cpp as part of this task.
