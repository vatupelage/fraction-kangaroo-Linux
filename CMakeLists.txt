cmake_minimum_required(VERSION 3.16)
project(FractionKangaroo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler options
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -O3 -march=native)
endif()

# Optional: Use GMP for big integer arithmetic
option(USE_GMP "Use GMP library for big integer arithmetic" OFF)

# Source files
set(SOURCES
    src/main.cpp
    src/BigInt256.cpp
    src/Secp256k1.cpp
    src/FractionKangaroo.cpp
    src/CommandLine.cpp
    src/Checkpoint.cpp
    src/Utils.cpp
)

set(HEADERS
    src/BigInt256.h
    src/Secp256k1.h
    src/FractionKangaroo.h
    src/CommandLine.h
    src/Checkpoint.h
    src/Utils.h
)

# Find dependencies
find_package(OpenSSL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SECP256K1 REQUIRED libsecp256k1)
pkg_check_modules(GMP REQUIRED gmp)

# Executable
add_executable(FractionKangaroo ${SOURCES} ${HEADERS})

# Link libraries
target_link_libraries(FractionKangaroo
    OpenSSL::Crypto
    ${SECP256K1_LIBRARIES}
    ${GMP_LIBRARIES}
    pthread
)

target_include_directories(FractionKangaroo PRIVATE
    ${SECP256K1_INCLUDE_DIRS}
    ${GMP_INCLUDE_DIRS}
)

# Link GMP if enabled
if(USE_GMP)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GMP REQUIRED gmp)
    target_compile_definitions(FractionKangaroo PRIVATE USE_GMP)
    target_include_directories(FractionKangaroo PRIVATE ${GMP_INCLUDE_DIRS})
    target_link_libraries(FractionKangaroo ${GMP_LIBRARIES})
endif()

# Install target
install(TARGETS FractionKangaroo DESTINATION bin)

# Tests (optional)
option(BUILD_TESTS "Build unit tests" OFF)
if(BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests")
    enable_testing()
    add_subdirectory(tests)
endif()
