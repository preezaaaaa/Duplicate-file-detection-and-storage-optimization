cmake_minimum_required(VERSION 3.16)

# Project name
project(DuplicateFileDetection LANGUAGES CXX)

# Use C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find OpenSSL library
find_package(OpenSSL REQUIRED)

# Create library for file operations
add_library(file_operations STATIC
    src/file_operations.cpp
)

# Locate header files
target_include_directories(file_operations PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link OpenSSL Crypto library
target_link_libraries(file_operations PUBLIC
    OpenSSL::Crypto
)

# Create library for file scanner
add_library(file_scanner STATIC
    src/file_scanner.cpp
)

target_include_directories(file_scanner PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Test executables
add_executable(test_deep_hash test_deep_hash.cpp)
target_link_libraries(test_deep_hash PRIVATE file_operations)

add_executable(test_read_file test_files/test_read_file.cpp)
target_link_libraries(test_read_file PRIVATE file_operations)

add_executable(test_delete_symlink test_delete_symlink.cpp)
target_link_libraries(test_delete_symlink PRIVATE file_operations)

add_executable(test_file_scanner test_file_scanner.cpp)
target_link_libraries(test_file_scanner PRIVATE file_scanner)

# Create library for duplicate finder
add_library(duplicate_finder STATIC
    src/duplicate_finder.cpp
)

target_include_directories(duplicate_finder PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(duplicate_finder PUBLIC
    file_operations
    file_scanner
)

add_executable(test_duplicate_finder test_duplicate_finder.cpp)
target_link_libraries(test_duplicate_finder PRIVATE duplicate_finder)

# Create library for UI
add_library(ui STATIC
    src/ui.cpp
)

target_include_directories(ui PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(ui PUBLIC
    duplicate_finder
)

# Main Application Executable
add_executable(DuplicateFileDetection main.cpp)
target_link_libraries(DuplicateFileDetection PRIVATE
    ui
    duplicate_finder
    file_scanner
    file_operations
)

# CTest Integration
enable_testing()
add_test(NAME DeepHash COMMAND test_deep_hash)
add_test(NAME ReadFile COMMAND test_read_file)
add_test(NAME DeleteSymlink COMMAND test_delete_symlink)
add_test(NAME FileScanner COMMAND test_file_scanner)
add_test(NAME DuplicateFinder COMMAND test_duplicate_finder)

set_tests_properties(DeepHash ReadFile DeleteSymlink FileScanner DuplicateFinder
    PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)






