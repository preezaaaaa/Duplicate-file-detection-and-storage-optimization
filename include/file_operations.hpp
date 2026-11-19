#ifndef FILE_OPERATIONS_HPP
#define FILE_OPERATIONS_HPP

#include <string>
#include <vector>
#include <filesystem>

// Deep hashing using SHA-256
std::string calculateDeepHash(const std::filesystem::path& filePath);

// Read complete file contents
bool readFile(const std::filesystem::path& filePath,
              std::vector<unsigned char>& data,
              std::string& error);

// Delete a selected file
bool deleteFile(const std::filesystem::path& filePath,
                std::string& error);

// Create a symbolic link
bool createSymlink(const std::filesystem::path& targetPath,
                   const std::filesystem::path& linkPath,
                   std::string& error);

#endif

