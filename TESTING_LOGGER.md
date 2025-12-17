# Testing the Logger Implementation

This document describes the Logger implementation and how to test it.

## Implementation Summary

The Logger system has been implemented with the following components:

### Files Created
1. **src/Logger.h** - Logger class header with log level enumeration
2. **src/Logger.cpp** - Logger class implementation with file output
3. **tests/LoggerTest.cpp** - Unit tests and property-based tests

### Features Implemented

#### Logger Class (src/Logger.h, src/Logger.cpp)
- **Log Level Enumeration**: DEBUG, INFO, WARNING, ERROR, CRITICAL
- **Log Methods**: debug(), info(), warning(), error(), critical()
- **File Output**: Appends log messages to configured file path
- **Thread Safety**: Uses mutex protection for concurrent logging
- **Timestamp Formatting**: Includes millisecond precision timestamps
- **Level Filtering**: Only logs messages at or above configured minimum level

#### Log Message Format
Each log message follows this format:
```
[YYYY-MM-DD HH:MM:SS.mmm] [LEVEL] message
```

Example:
```
[2025-12-15 14:30:45.123] [INFO] Application started
[2025-12-15 14:30:45.456] [ERROR] Database connection failed
```

### Property-Based Tests

Three property-based tests were implemented to validate correctness properties:

#### Property 40: Log messages include required fields
**Validates**: Requirements 12.1

Tests that for any log message, the output includes:
- Timestamp in correct format (YYYY-MM-DD HH:MM:SS.mmm)
- Log level (DEBUG, INFO, WARNING, ERROR, CRITICAL)
- The message content

**Test Strategy**: Generates random messages and verifies the log format using regex pattern matching.

#### Property 41: Log level filtering
**Validates**: Requirements 12.2

Tests that for any configured minimum log level and any message log level:
- Messages at or above the minimum level are logged
- Messages below the minimum level are NOT logged

**Test Strategy**: Generates random log level combinations and verifies filtering behavior.

#### Property 42: File logging appends messages
**Validates**: Requirements 12.3

Tests that for any sequence of log messages:
- All messages are appended to the log file
- Messages appear in the correct order
- The number of logged lines matches the number of messages

**Test Strategy**: Generates random message sequences and verifies file contents.

### Unit Tests

Additional unit tests cover:
- Basic logging functionality
- Log level filtering with specific examples
- All log levels (DEBUG through CRITICAL)

## Building and Running Tests

### Prerequisites
Before building, ensure you have:
1. Set up external dependencies (cpptoml and RapidCheck)
2. Installed system dependencies (Poco, yaml-cpp, Google Test)

### Setup External Dependencies

**On Windows:**
```cmd
setup_external.bat
```

**On Linux/macOS:**
```bash
chmod +x setup_external.sh
./setup_external.sh
```

### Configure and Build

**On Windows:**
```cmd
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=[vcpkg root]\scripts\buildsystems\vcpkg.cmake
cmake --build . --config Release
```

**On Linux/macOS:**
```bash
mkdir build
cd build
cmake ..
cmake --build . -j$(nproc)
```

### Run Tests

**Run all tests:**
```bash
cd build
ctest --output-on-failure
```

**Run only Logger tests:**
```bash
cd build
./tests/framework_tests --gtest_filter="Logger*"
```

**Run with verbose output:**
```bash
cd build
./tests/framework_tests --gtest_filter="Logger*" --gtest_print_time=1
```

## Usage Example

```cpp
#include "Logger.h"

using namespace PocoWebFramework;

int main() {
    // Create logger with INFO level
    Logger logger("./logs/app.log", LogLevel::INFO);
    
    // These will be logged
    logger.info("Application started");
    logger.warning("Low memory warning");
    logger.error("Failed to connect to database");
    logger.critical("System shutdown initiated");
    
    // This will NOT be logged (below INFO level)
    logger.debug("Debug information");
    
    // Change log level at runtime
    logger.setLevel(LogLevel::DEBUG);
    
    // Now this will be logged
    logger.debug("Debug information");
    
    return 0;
}
```

## Implementation Notes

### Thread Safety
The Logger uses `std::mutex` to ensure thread-safe logging. Multiple threads can safely call log methods concurrently.

### File I/O
- Log files are opened in append mode
- Each log message is flushed immediately to ensure it's written to disk
- Parent directories are created automatically if they don't exist

### Performance Considerations
- Timestamp generation uses `std::chrono` for high precision
- File operations are protected by mutex, which may impact performance under high concurrency
- For high-throughput scenarios, consider implementing asynchronous logging

### Future Enhancements
The current implementation includes a placeholder `rotate()` method for future log rotation functionality based on:
- File size thresholds
- Time-based rotation (daily, weekly, etc.)
- Maximum number of log files to retain

## Verification

To verify the implementation is correct:

1. **Check file creation**: Ensure Logger.h and Logger.cpp exist in src/
2. **Check test file**: Ensure LoggerTest.cpp exists in tests/
3. **Run diagnostics**: Use your IDE's diagnostic tools to check for compilation errors
4. **Build the project**: Follow the build instructions above
5. **Run tests**: Execute the test suite and verify all tests pass

## Requirements Validation

This implementation satisfies the following requirements:

- **Requirement 12.1**: Log messages include timestamp, log level, and message content
- **Requirement 12.2**: Log level filtering works correctly (DEBUG < INFO < WARNING < ERROR < CRITICAL)
- **Requirement 12.3**: File logging appends messages to the configured log file
- **Requirement 12.5**: The design allows for custom logger implementations (extensible architecture)

## Next Steps

After verifying the Logger implementation:
1. Proceed to task 4: Implement service container
2. Integrate Logger with other framework components (ErrorHandler, etc.)
3. Add log rotation functionality if needed
4. Consider implementing asynchronous logging for high-performance scenarios
