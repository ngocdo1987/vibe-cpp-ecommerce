# ConfigLoader Implementation - Testing Guide

## What Was Implemented

Task 2 "Implement core configuration management" has been completed, including:

### 2.1 ConfigLoader Singleton Class
- **Location**: `src/ConfigLoader.h` and `src/ConfigLoader.cpp`
- **Features**:
  - Thread-safe singleton pattern using Meyer's singleton
  - Support for YAML, JSON, and TOML configuration files
  - Environment-based configuration merging (e.g., `config.json` + `config.development.json`)
  - Dot notation access for nested configuration values (e.g., `"database.host"`)
  - Type-safe configuration value retrieval with default values

### 2.2-2.5 Property-Based Tests
- **Location**: `tests/ConfigLoaderTest.cpp`
- **Tests Implemented**:
  - **Property 19**: Environment config overrides base config (Requirements 6.3)
  - **Property 20**: Dot notation config access (Requirements 6.4)
  - **Property 21**: Config Loader singleton behavior (Requirements 6.5)
  - **Property 22**: Config format parsing round-trip (Requirements 6.6)

## How to Build and Test

### Prerequisites
Before building, you need to set up external dependencies:

**On Windows:**
```cmd
setup_external.bat
```

**On Linux/macOS:**
```bash
chmod +x setup_external.sh
./setup_external.sh
```

This will clone:
- `cpptoml` (header-only TOML parser)
- `RapidCheck` (property-based testing library)

### Build Instructions

1. **Create build directory:**
   ```bash
   mkdir build
   cd build
   ```

2. **Configure with CMake:**
   
   **On Windows (with vcpkg):**
   ```cmd
   cmake .. -DCMAKE_TOOLCHAIN_FILE=[path-to-vcpkg]\scripts\buildsystems\vcpkg.cmake
   ```
   
   **On Linux/macOS:**
   ```bash
   cmake ..
   ```

3. **Build:**
   ```bash
   cmake --build .
   ```

4. **Run tests:**
   ```bash
   ctest --output-on-failure
   ```
   
   Or run the test executable directly:
   ```bash
   ./tests/framework_tests --gtest_filter="ConfigLoader*"
   ```

## Test Coverage

### Unit Tests
- Singleton instance verification
- JSON configuration loading
- YAML configuration loading
- TOML configuration loading
- Key existence checking (`has()` method)
- Default value handling for missing keys

### Property-Based Tests
Each property test runs **100+ iterations** with randomly generated inputs:

1. **EnvironmentConfigOverridesBase**: Verifies that environment-specific config values override base config values for any key-value pairs
2. **DotNotationConfigAccess**: Verifies that nested configuration values can be accessed using dot notation for any valid nested structure
3. **ConfigLoaderSingleton**: Verifies that multiple calls to `instance()` always return the same object
4. **ConfigFormatParsingRoundTrip**: Verifies that configuration values are preserved correctly when parsing from JSON, YAML, and TOML formats

## Example Usage

```cpp
#include "ConfigLoader.h"

// Load base configuration
ConfigLoader::instance().load("config/app.yaml");

// Load with environment override
ConfigLoader::instance().load("config/app.yaml", "development");

// Access configuration values
std::string dbHost = ConfigLoader::instance().get<std::string>("database.host", "localhost");
int dbPort = ConfigLoader::instance().get<int>("database.port", 3306);
bool debugMode = ConfigLoader::instance().get<bool>("app.debug", false);

// Check if key exists
if (ConfigLoader::instance().has("cache.enabled")) {
    // Use cache configuration
}
```

## Configuration File Examples

### JSON (config.json)
```json
{
  "app": {
    "name": "MyApp",
    "port": 8080
  },
  "database": {
    "host": "localhost",
    "port": 3306
  }
}
```

### YAML (config.yaml)
```yaml
app:
  name: MyApp
  port: 8080
database:
  host: localhost
  port: 3306
```

### TOML (config.toml)
```toml
[app]
name = "MyApp"
port = 8080

[database]
host = "localhost"
port = 3306
```

### Environment Override (config.development.json)
```json
{
  "app": {
    "debug": true
  },
  "database": {
    "host": "dev-db-server"
  }
}
```

When loaded with environment "development", the final configuration will have:
- `app.name` = "MyApp" (from base)
- `app.port` = 8080 (from base)
- `app.debug` = true (from environment)
- `database.host` = "dev-db-server" (from environment, overrides base)
- `database.port` = 3306 (from base)

## Implementation Notes

### Thread Safety
The ConfigLoader uses a mutex to ensure thread-safe access to configuration data. Multiple threads can safely call `get()`, `has()`, and `load()` methods concurrently.

### Memory Management
The implementation uses Poco's smart pointers (`Poco::JSON::Object::Ptr`) for automatic memory management.

### Error Handling
- Throws `std::runtime_error` if configuration file cannot be opened
- Throws `std::runtime_error` for unsupported file formats
- Returns default values for missing keys (no exceptions)

## Next Steps

After verifying the ConfigLoader implementation works correctly:
1. Proceed to Task 3: Implement logging system
2. Integrate ConfigLoader into other framework components
3. Create example configuration files for the example application

## Troubleshooting

### Build Errors

**"Cannot find Poco"**: Ensure Poco is installed and CMake can find it:
```bash
cmake -DPoco_DIR=/path/to/poco/lib/cmake/Poco ..
```

**"Cannot find yaml-cpp"**: Install yaml-cpp or specify its location:
```bash
cmake -Dyaml-cpp_DIR=/path/to/yaml-cpp/lib/cmake/yaml-cpp ..
```

**"cpptoml not found"**: Run the setup script to clone external dependencies.

### Test Failures

If property tests fail, check:
1. File system permissions for creating test directories
2. Sufficient disk space for temporary test files
3. No conflicting processes holding file locks

The tests create temporary directories with names like `test_prop19_<timestamp>_<random>` and clean them up after each test.
