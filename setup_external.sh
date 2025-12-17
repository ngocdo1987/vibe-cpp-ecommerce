#!/bin/bash
# Script to set up external dependencies

set -e

EXTERNAL_DIR="external"
mkdir -p "$EXTERNAL_DIR"

echo "Setting up external dependencies..."

# Clone cpptoml (header-only library)
if [ ! -d "$EXTERNAL_DIR/cpptoml" ]; then
    echo "Cloning cpptoml..."
    git clone https://github.com/skystrife/cpptoml.git "$EXTERNAL_DIR/cpptoml"
else
    echo "cpptoml already exists, skipping..."
fi

# Clone RapidCheck (property-based testing library)
if [ ! -d "$EXTERNAL_DIR/rapidcheck" ]; then
    echo "Cloning RapidCheck..."
    git clone https://github.com/emil-e/rapidcheck.git "$EXTERNAL_DIR/rapidcheck"
else
    echo "RapidCheck already exists, skipping..."
fi

echo "External dependencies setup complete!"
echo ""
echo "Next steps:"
echo "1. Install system dependencies (Poco, yaml-cpp, GTest)"
echo "2. mkdir build && cd build"
echo "3. cmake .."
echo "4. cmake --build ."
