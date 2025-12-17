# Building Poco Web Framework

This document provides detailed instructions for building the Poco Web Framework on various platforms.

## Prerequisites

### Required Tools
- CMake 3.15 or later
- C++17 compatible compiler:
  - GCC 7+ (Linux)
  - Clang 5+ (macOS/Linux)
  - MSVC 2017+ (Windows)
- Git

### Required Libraries
- Poco C++ Libraries (1.9.0 or later)
  - Foundation
  - Net
  - NetSSL
  - Util
  - Data
  - DataSQLite
  - JSON
- yaml-cpp (0.6.0 or later)
- Google Test (1.10.0 or later)

### External Dependencies (Included)
- cpptoml (header-only, cloned via setup script)
- RapidCheck (cloned via setup script)

## Platform-Specific Instructions

### Linux (Ubuntu/Debian)

1. Install system dependencies:
```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    git \
    libpoco-dev \
    libyaml-cpp-dev \
    libgtest-dev
```

2. Set up external dependencies:
```bash
chmod +x setup_external.sh
./setup_external.sh
```

3. Build the framework:
```bash
mkdir build
cd build
cmake ..
cmake --build . -j$(nproc)
```

4. Run tests:
```bash
ctest --output-on-failure
```

### macOS

1. Install Homebrew (if not already installed):
```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

2. Install dependencies:
```bash
brew install cmake poco yaml-cpp googletest
```

3. Set up external dependencies:
```bash
chmod +x setup_external.sh
./setup_external.sh
```

4. Build the framework:
```bash
mkdir build
cd build
cmake ..
cmake --build . -j$(sysctl -n hw.ncpu)
```

5. Run tests:
```bash
ctest --output-on-failure
```

### Windows

1. Install vcpkg (if not already installed):
```cmd
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
bootstrap-vcpkg.bat
```

2. Install dependencies via vcpkg:
```cmd
vcpkg install poco:x64-windows yaml-cpp:x64-windows gtest:x64-windows
```

3. Set up external dependencies:
```cmd
setup_external.bat
```

4. Build the framework:
```cmd
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=[path-to-vcpkg]\scripts\buildsystems\vcpkg.cmake
cmake --build . --config Release
```

5. Run tests:
```cmd
ctest -C Release --output-on-failure
```

## Build Options

### Build Types

- **Debug**: Includes debug symbols, no optimization
  ```bash
  cmake -DCMAKE_BUILD_TYPE=Debug ..
  ```

- **Release**: Optimized build, no debug symbols
  ```bash
  cmake -DCMAKE_BUILD_TYPE=Release ..
  ```

- **RelWithDebInfo**: Optimized with debug symbols
  ```bash
  cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo ..
  ```

### Using CMake Presets

The project includes CMake presets for common configurations:

```bash
# Configure with default preset
cmake --preset=default

# Build
cmake --build --preset=default

# Test
ctest --preset=default
```

## Troubleshooting

### Poco Not Found

If CMake cannot find Poco, specify the installation path:
```bash
cmake -DPoco_DIR=/path/to/poco/lib/cmake/Poco ..
```

### yaml-cpp Not Found

Specify the yaml-cpp installation path:
```bash
cmake -Dyaml-cpp_DIR=/path/to/yaml-cpp/lib/cmake/yaml-cpp ..
```

### RapidCheck Build Issues

If RapidCheck fails to build, ensure you have a C++14 compatible compiler and try:
```bash
cd external/rapidcheck
mkdir build
cd build
cmake ..
cmake --build .
```

## Verifying the Build

After a successful build, you should have:
- `build/src/libpoco_web_framework.a` (or `.lib` on Windows)
- `build/tests/framework_tests` (or `.exe` on Windows)
- `build/examples/example_app` (or `.exe` on Windows)

Run the tests to verify everything works:
```bash
cd build
ctest --output-on-failure
```

## Next Steps

After building successfully:
1. Review the example application in `examples/`
2. Read the design documentation in `.kiro/specs/poco-web-framework/design.md`
3. Start implementing your web application!
