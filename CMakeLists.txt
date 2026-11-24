cmake_minimum_required(VERSION 3.16)
project(DuplicateFileDetection LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

add_executable(DuplicateFileDetection
    main.cpp
    src/file_scanner.cpp
    src/duplicate_finder.cpp
    src/file_operations.cpp
    src/ui.cpp
)

target_include_directories(DuplicateFileDetection PRIVATE include)

target_link_libraries(DuplicateFileDetection PRIVATE
    OpenSSL::Crypto
    Threads::Threads
)

if(WIN32)
    target_link_libraries(DuplicateFileDetection PRIVATE ws2_32 ole32 uuid)
endif()