#ifndef FILE_OPERATIONS_HPP
#define FILE_OPERATIONS_HPP

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

// ============================================================================
// Person 3 (Heena) - Core File Utilities
// ============================================================================

// Check whether a file exists
bool fileExists(const std::string& filePath);

// Get the size of a file in bytes
std::uintmax_t getFileSize(const std::string& filePath);

// Read the contents of a file into a string
std::string readFile(const std::string& filePath);

// Delete a file (simple boolean return)
bool deleteFile(const std::string& filePath);

// Move a file from one location to another (useful for Quarantine / Soft Delete)
bool moveFile(const std::string& sourcePath,
              const std::string& destinationPath);

// ============================================================================
// Person 4 (Janvi) - Deep Hashing & Advanced File Operations
// ============================================================================

// Deep hashing using SHA-256
std::string calculateDeepHash(const std::filesystem::path& filePath);

// Read complete file contents into a byte vector with error reporting
bool readFile(const std::filesystem::path& filePath,
              std::vector<unsigned char>& data,
              std::string& error);

// Delete a selected file with error reporting
bool deleteFile(const std::filesystem::path& filePath,
                std::string& error);

// Create a symbolic link pointing to a target
bool createSymlink(const std::filesystem::path& targetPath,
                   const std::filesystem::path& linkPath,
                   std::string& error);

#endif // FILE_OPERATIONS_HPP