cmake_minimum_required(VERSION 3.14)
project(PersistentDatabaseEngine VERSION 1.0 LANGUAGES CXX)

# 1. Force Modern C++17 Standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 2. Strict Compiler Warnings (Helps catch bugs early in g++)
if(MSVC)
    add_compile_options(/W4)
else()
    # These flags turn on thorough warnings for g++ / GCC
    add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()

# 3. Define Global Include Path
# This allows you to write #include "json/json_lib.hpp" instead of relative paths
include_directories(include)
include_directories(tester)

# 4. Automatically Collect Source Files
# Gathers all .cpp files from your src/ directory
file(GLOB_RECURSE SRC_FILES 
    "src/*.cpp"
)

# Gathers all .cpp files from your tests/ directory
file(GLOB_RECURSE TEST_FILES 
    "tests/*.cpp"
)

# 5. Define the Final Executable Target
# This links your source files and tests together into one test runner binary
add_executable(db_test_runner 
    ${SRC_FILES}
    ${TEST_FILES}
)

# 6. Add System Thread Support (Backup helper for standard library components)
find_package(Threads REQUIRED)
target_link_libraries(db_test_runner PRIVATE Threads::Threads)