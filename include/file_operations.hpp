#ifndef FILE_OPERATIONS_HPP
#define FILE_OPERATIONS_HPP

#include <string>
#include <vector>
#include <filesystem>

// Deep hashing using SHA-256 (Person 4 - Deep Diver)
std::string calculateDeepHash(const std::filesystem::path& filePath);

// Read complete file contents (Person 4 - Deep Diver)
bool readFile(const std::filesystem::path& filePath,
              std::vector<unsigned char>& data,
              std::string& error);

// Delete a selected file (Person 4 - Deep Diver)
bool deleteFile(const std::filesystem::path& filePath,
                std::string& error);

// Create a symbolic link (Person 4 - Deep Diver)
bool createSymlink(const std::filesystem::path& targetPath,
                   const std::filesystem::path& linkPath,
                   std::string& error);

#endif // FILE_OPERATIONS_HPP
