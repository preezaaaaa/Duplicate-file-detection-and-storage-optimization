#include <iostream>
#include <vector>
#include <string>
#include <filesystem>
#include "file_operations.hpp"

namespace fs = std::filesystem;

int main()
{
    std::cout << "=== Testing readFile Function ===\n\n";

    // Locate test file (supports running from root, build folder, or test_files folder)
    fs::path targetFile = "test_files/file1.txt";
    if (!fs::exists(targetFile))
    {
        if (fs::exists("file1.txt"))
        {
            targetFile = "file1.txt";
        }
        else if (fs::exists("../test_files/file1.txt"))
        {
            targetFile = "../test_files/file1.txt";
        }
    }

    // Test Case 1: Read an existing valid file
    std::cout << "[Test 1] Reading existing file: " << targetFile << "\n";
    std::vector<unsigned char> data;
    std::string error;

    if (readFile(targetFile, data, error))
    {
        std::string content(data.begin(), data.end());
        std::cout << "  Status: SUCCESS\n";
        std::cout << "  Bytes read: " << data.size() << "\n";
        std::cout << "  Content: \"" << content << "\"\n\n";
    }
    else
    {
        std::cerr << "  Status: FAILED\n";
        std::cerr << "  Error: " << error << "\n\n";
        return 1;
    }

    // Test Case 2: Attempt to read a non-existent file
    fs::path nonExistentFile = "test_files/does_not_exist.txt";
    std::cout << "[Test 2] Reading non-existent file: " << nonExistentFile << "\n";
    std::vector<unsigned char> emptyData;
    std::string expectedError;

    if (!readFile(nonExistentFile, emptyData, expectedError))
    {
        std::cout << "  Status: SUCCESS (Expected failure handled correctly)\n";
        std::cout << "  Error reported: \"" << expectedError << "\"\n\n";
    }
    else
    {
        std::cerr << "  Status: FAILED (Expected failure, but function returned true)\n\n";
        return 1;
    }

    std::cout << "=== All readFile tests passed! ===\n";
    return 0;
}
