#include "file_operations.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

// Check whether the file exists
bool fileExists(const std::string& filePath)
{
    std::error_code ec;

    return fs::exists(filePath, ec) &&
           fs::is_regular_file(filePath, ec);
}

// Get file size in bytes
std::uintmax_t getFileSize(const std::string& filePath)
{
    std::error_code ec;

    auto size = fs::file_size(filePath, ec);

    if (ec)
        return 0;

    return size;
}

// Read file contents
std::string readFile(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::binary);

    if (!file.is_open())
        return "";

    std::ostringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

// Delete a file
bool deleteFile(const std::string& filePath)
{
    std::error_code ec;

    bool deleted = fs::remove(filePath, ec);

    return deleted && !ec;
}

// Move a file
bool moveFile(const std::string& sourcePath,
              const std::string& destinationPath)
{
    std::error_code ec;

    fs::rename(sourcePath, destinationPath, ec);

    return !ec;
}