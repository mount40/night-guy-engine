#!/bin/bash

# Ensure the script exits on any error
set -e

# Define directories and variables
SRC_DIR="../src"
BUILD_DIR="./build"
INCLUDE_DIRS="-I${SRC_DIR}"
LIBS="-lGL -ldl -lX11 -lpthread"
CXX_FLAGS="-g -O2 -std=c++17 -fPIC"
OUTPUT="sleeve"

# Create build directory if it doesn't exist
if [ ! -d "$BUILD_DIR" ]; then
    echo "Creating build directory..."
    mkdir -p "$BUILD_DIR"
fi

# Change to the build directory
cd "$BUILD_DIR"

# Compile each source file into object files
echo "Compiling source files..."
g++ $CXX_FLAGS $INCLUDE_DIRS -c \
    "${SRC_DIR}/linux/linux_main.cpp" \
    "${SRC_DIR}/linux/linux_file.cpp" \
    "${SRC_DIR}/math/vec2.cpp" \
    "${SRC_DIR}/math/vec3.cpp" \
    "${SRC_DIR}/math/vec4.cpp" \
    "${SRC_DIR}/math/mat44.cpp" \
    "${SRC_DIR}/file/file.cpp" \
    "${SRC_DIR}/stitcher.cpp" \
    "${SRC_DIR}/renderer/renderer.cpp"

# Link object files into the final executable
echo "Linking object files..."
g++ *.o $LIBS -o "$OUTPUT"

# Notify user and execute the program
echo "Build successful. Running the application..."
./"$OUTPUT"
