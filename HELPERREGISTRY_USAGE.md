# HelperRegistry Usage Guide

The `HelperRegistry` class provides a global registry for custom helper functions that can be used across your application. It implements the singleton pattern for easy global access.

## Basic Usage

### Registering a Helper

```cpp
#include "HelperRegistry.h"
#include <Poco/Dynamic/Var.h>

using namespace PocoWebFramework;

// Register a simple helper that converts text to uppercase
HelperRegistry::instance().registerHelper("upper", 
    [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        if (args.empty()) {
            return std::string("");
        }
        std::string str = args[0].convert<std::string>();
        std::transform(str.begin(), str.end(), str.begin(), ::toupper);
        return str;
    });
```

### Calling a Helper

```cpp
// Call the helper with arguments
auto result = HelperRegistry::instance().call("upper", {std::string("hello world")});
std::string upperText = result.convert<std::string>();
// upperText is now "HELLO WORLD"
```

### Checking if a Helper Exists

```cpp
if (HelperRegistry::instance().has("upper")) {
    // Helper is registered
}
```

## Common Helper Examples

### String Manipulation

```cpp
// Concatenate strings
HelperRegistry::instance().registerHelper("concat", 
    [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        std::string result;
        for (const auto& arg : args) {
            result += arg.convert<std::string>();
        }
        return result;
    });

// Usage
auto result = HelperRegistry::instance().call("concat", {
    std::string("Hello"),
    std::string(" "),
    std::string("World")
});
```

### Mathematical Operations

```cpp
// Add numbers
HelperRegistry::instance().registerHelper("add", 
    [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        if (args.size() < 2) {
            throw std::runtime_error("add requires at least 2 arguments");
        }
        int sum = 0;
        for (const auto& arg : args) {
            sum += arg.convert<int>();
        }
        return sum;
    });

// Usage
auto result = HelperRegistry::instance().call("add", {5, 10, 15});
int sum = result.convert<int>(); // sum is 30
```

### Date/Time Formatting

```cpp
// Format current timestamp
HelperRegistry::instance().registerHelper("now", 
    [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        Poco::DateTime now;
        Poco::DateTimeFormatter formatter;
        std::string format = args.empty() ? "%Y-%m-%d %H:%M:%S" : args[0].convert<std::string>();
        return formatter.format(now, format);
    });

// Usage
auto result = HelperRegistry::instance().call("now");
std::string timestamp = result.convert<std::string>();
```

### URL Encoding

```cpp
// URL encode a string
HelperRegistry::instance().registerHelper("urlencode", 
    [](const std::vector<Poco::Dynamic::Var>& args) -> Poco::Dynamic::Var {
        if (args.empty()) {
            return std::string("");
        }
        std::string str = args[0].convert<std::string>();
        std::string encoded;
        Poco::URI::encode(str, "", encoded);
        return encoded;
    });

// Usage
auto result = HelperRegistry::instance().call("urlencode", {std::string("hello world")});
std::string encoded = result.convert<std::string>(); // "hello%20world"
```

## Advanced Usage

### Removing a Helper

```cpp
// Remove a registered helper
bool removed = HelperRegistry::instance().remove("upper");
```

### Getting All Helper Names

```cpp
// Get list of all registered helpers
auto names = HelperRegistry::instance().getHelperNames();
for (const auto& name : names) {
    std::cout << "Helper: " << name << std::endl;
}
```

### Clearing All Helpers

```cpp
// Clear all registered helpers (useful for testing)
HelperRegistry::instance().clear();
```

## Using Helpers in Controllers

You can easily use helpers within your controller actions:

```cpp
class MyController : public BaseController {
public:
    void index() {
        // Use a helper to format data
        auto formattedDate = HelperRegistry::instance().call("now");
        
        ViewData data;
        data["current_time"] = formattedDate.convert<std::string>();
        
        render("index", data);
    }
};
```

## Thread Safety

The `HelperRegistry` is thread-safe. All operations (register, call, has, remove, clear) are protected by a mutex, making it safe to use from multiple threads.

## Best Practices

1. **Register helpers at application startup**: Register all your helpers during application initialization before handling requests.

2. **Use descriptive names**: Choose clear, descriptive names for your helpers that indicate their purpose.

3. **Validate arguments**: Always validate the number and types of arguments in your helper functions.

4. **Handle errors gracefully**: Throw meaningful exceptions when helpers receive invalid input.

5. **Keep helpers simple**: Helpers should perform simple, reusable operations. Complex logic belongs in services or models.

6. **Document your helpers**: Maintain documentation of all custom helpers in your application.

## Requirements Satisfied

This implementation satisfies the following requirements:

- **Requirement 7.1**: Helper functions can be called and execute utility functions
- **Requirement 7.2**: Helper functions are globally accessible through the singleton instance
- **Requirement 7.3**: Custom helper functions can be registered by users

## Property Validation

The implementation validates **Property 23** from the design document:

> *For any* custom helper function registered with the Framework, the helper should be callable and return the expected result.

This is verified through property-based tests that ensure:
- Any registered helper can be called
- The helper returns the expected result
- Multiple helpers don't interfere with each other
- Thread-safe access is maintained
