#ifndef FILE_OPERATIONS_HPP
#define FILE_OPERATIONS_HPP

#include <string>
#include <cstdint>

// Check whether a file exists
bool fileExists(const std::string& filePath);

// Get the size of a file in bytes
std::uintmax_t getFileSize(const std::string& filePath);

// Read the contents of a file
std::string readFile(const std::string& filePath);

// Delete a file
bool deleteFile(const std::string& filePath);

// Move a file from one location to another
bool moveFile(const std::string& sourcePath,
               const std::string& destinationPath);

#endif