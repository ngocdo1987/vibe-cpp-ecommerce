# Poco Web Framework - Project Structure

This document describes the complete project structure created for the Poco Web Framework.

## Directory Layout

```
poco-web-framework/
│
├── .kiro/                          # Kiro specification files
│   └── specs/
│       └── poco-web-framework/
│           ├── requirements.md     # Requirements specification
│           ├── design.md          # Design documentation
│           └── tasks.md           # Implementation task list
│
├── src/                           # Framework source code
│   ├── CMakeLists.txt            # Source build configuration
│   └── .gitkeep                  # Placeholder (files added per tasks)
│
├── tests/                         # Unit and property-based tests
│   ├── CMakeLists.txt            # Test build configuration
│   └── .gitkeep                  # Placeholder (files added per tasks)
│
├── examples/                      # Example application
│   ├── controllers/              # Example controllers
│   │   └── .gitkeep
│   ├── models/                   # Example models
│   │   └── .gitkeep
│   ├── views/                    # Example view templates
│   │   └── .gitkeep
│   ├── config/                   # Example configuration files
│   │   └── .gitkeep
│   └── CMakeLists.txt           # Example app build configuration
│
├── config/                        # Framework configuration
│   └── .gitkeep
│
├── external/                      # External dependencies
│   └── .gitkeep                  # cpptoml and rapidcheck cloned here
│
├── CMakeLists.txt                # Main CMake configuration
├── CMakePresets.json             # CMake preset configurations
├── .gitignore                    # Git ignore rules
├── README.md                     # Project overview and quick start
├── BUILDING.md                   # Detailed build instructions
├── PROJECT_STRUCTURE.md          # This file
├── setup_external.sh             # Linux/macOS dependency setup script
└── setup_external.bat            # Windows dependency setup script
```

## Build System Configuration

### Main CMakeLists.txt
- Sets C++17 standard requirement
- Configures compiler flags (-Wall, -Wextra, -Wpedantic, -Werror)
- Finds required packages: Poco, yaml-cpp, GTest
- Includes cpptoml and RapidCheck
- Defines subdirectories for src, tests, and examples

### src/CMakeLists.txt
- Defines framework source files (to be implemented)
- Creates static library: `poco_web_framework`
- Links Poco libraries and yaml-cpp
- Exports public include directories

### tests/CMakeLists.txt
- Defines test source files (to be implemented)
- Creates test executable: `framework_tests`
- Links framework library, GTest, and RapidCheck
- Integrates with CTest for test discovery

### examples/CMakeLists.txt
- Creates example application executable
- Links framework library
- Copies configuration and view files to build directory

## Dependencies

### System Dependencies (to be installed)
- **Poco C++ Libraries**: Foundation, Net, NetSSL, Util, Data, DataSQLite, JSON
- **yaml-cpp**: YAML parsing library
- **Google Test**: Unit testing framework
- **CMake**: Build system (3.15+)
- **C++17 Compiler**: GCC 7+, Clang 5+, or MSVC 2017+

### External Dependencies (cloned via setup scripts)
- **cpptoml**: Header-only TOML parsing library
- **RapidCheck**: Property-based testing framework

## Build Workflow

1. **Setup External Dependencies**:
   ```bash
   ./setup_external.sh  # Linux/macOS
   setup_external.bat   # Windows
   ```

2. **Configure Build**:
   ```bash
   mkdir build && cd build
   cmake ..
   ```

3. **Build Framework**:
   ```bash
   cmake --build .
   ```

4. **Run Tests**:
   ```bash
   ctest --output-on-failure
   ```

## Implementation Status

✅ **Task 1: Set up project structure and build system** - COMPLETE
- CMake configuration with all dependencies
- Directory structure (src/, tests/, examples/, config/)
- Build system for framework library, tests, and examples
- C++17 compiler flags configured
- Setup scripts for external dependencies
- Documentation (README, BUILDING, PROJECT_STRUCTURE)

⏳ **Next Tasks**: See `.kiro/specs/poco-web-framework/tasks.md` for remaining implementation tasks.

## Notes

- All source files are defined in CMakeLists.txt but will be created as implementation progresses
- The framework is built as a static library for easy linking
- Tests use both GTest (unit tests) and RapidCheck (property-based tests)
- Example application demonstrates framework usage
- Configuration files support YAML, JSON, and TOML formats
