cmake_minimum_required(VERSION 3.12)
project(EngineSimulator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(MSVC)
    add_compile_options(/W4)
endif()

# Source files
set(SOURCES
    src/main.cpp
    src/Engine.cpp
    src/EnginePhysics.cpp
    src/ForcedInduction.cpp
)

# Header files
set(HEADERS
    include/Engine.h
    include/EnginePhysics.h
    include/EngineConfig.h
    include/ForcedInduction.h
    include/Constants.h
)

# Include directories
include_directories(include)

# Create executable
add_executable(engine_simulator ${SOURCES} ${HEADERS})

# Enable optimizations for release builds
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(engine_simulator PRIVATE -O3 -march=native)
    endif()
endif()

# Installation
install(TARGETS engine_simulator DESTINATION bin)
