#!/bin/bash

set -e

echo "FractionKangaroo Build Script"
echo "=============================="
echo ""

# Create build directory
if [ ! -d "build" ]; then
    echo "Creating build directory..."
    mkdir build
fi

cd build

# Run CMake
echo "Running CMake..."
cmake ..

# Build
echo "Building..."
make -j$(nproc)

echo ""
echo "Build complete!"
echo "Executable: build/FractionKangaroo"
echo ""
echo "To run:"
echo "  cd build"
echo "  ./FractionKangaroo -h"
