@echo off
REM Script to set up external dependencies on Windows

setlocal enabledelayedexpansion

set EXTERNAL_DIR=external
if not exist "%EXTERNAL_DIR%" mkdir "%EXTERNAL_DIR%"

echo Setting up external dependencies...

REM Clone cpptoml (header-only library)
if not exist "%EXTERNAL_DIR%\cpptoml" (
    echo Cloning cpptoml...
    git clone https://github.com/skystrife/cpptoml.git "%EXTERNAL_DIR%\cpptoml"
) else (
    echo cpptoml already exists, skipping...
)

REM Clone RapidCheck (property-based testing library)
if not exist "%EXTERNAL_DIR%\rapidcheck" (
    echo Cloning RapidCheck...
    git clone https://github.com/emil-e/rapidcheck.git "%EXTERNAL_DIR%\rapidcheck"
) else (
    echo RapidCheck already exists, skipping...
)

echo.
echo External dependencies setup complete!
echo.
echo Next steps:
echo 1. Install system dependencies using vcpkg: vcpkg install poco yaml-cpp gtest
echo 2. mkdir build ^&^& cd build
echo 3. cmake .. -DCMAKE_TOOLCHAIN_FILE=[vcpkg root]\scripts\buildsystems\vcpkg.cmake
echo 4. cmake --build .

endlocal
