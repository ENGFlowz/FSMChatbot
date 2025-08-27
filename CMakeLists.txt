cmake_minimum_required(VERSION 3.16)
project(FSMChatBotEnhanced VERSION 3.0.0 LANGUAGES CXX)

# Modern C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enhanced features support
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Include directories
include_directories(src)

# Collect all source files
file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "src/*.hpp")

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Compiler-specific options
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -O2)
endif()

# Find and link threading library (needed for advanced features)
find_package(Threads REQUIRED)
target_link_libraries(${PROJECT_NAME} Threads::Threads)

# Optional: Find external NLP libraries (will be added incrementally)
# find_package(PkgConfig QUIET)
# if(PkgConfig_FOUND)
#     pkg_check_modules(SPACY QUIET spacy-cpp)
# endif()

# Copy config files to build directory
configure_file(${CMAKE_SOURCE_DIR}/config/default_config.json 
               ${CMAKE_BINARY_DIR}/config/default_config.json COPYONLY)
