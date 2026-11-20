#include "file_operations.hpp"

#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <memory>
#include <array>
#include <system_error>

#include <openssl/evp.h>

// ============================================================================
// Person 4 (Deep Diver) Implementations
// ============================================================================

// Function to calculate SHA-256 hash of a complete file
std::string calculateDeepHash(const std::filesystem::path& filePath)
{
    // Step 1: Open file in binary mode
    std::ifstream file(filePath, std::ios::binary);

    if (!file.is_open())
    {
        throw std::runtime_error("Unable to open file: " + filePath.string());
    }

    // Step 2: Create SHA-256 hashing context
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>
        context(EVP_MD_CTX_new(), EVP_MD_CTX_free);

    if (!context)
    {
        throw std::runtime_error("Unable to create hash context");
    }

    // Step 3: Initialize SHA-256 algorithm
    if (EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1)
    {
        throw std::runtime_error("SHA-256 initialization failed");
    }

    // Step 4: Read file in 64 KB chunks
    unsigned char buffer[65536];

    while (file)
    {
        file.read(reinterpret_cast<char*>(buffer), sizeof(buffer));

        std::streamsize bytesRead = file.gcount();

        if (bytesRead > 0)
        {
            if (EVP_DigestUpdate(context.get(), buffer,
                                 static_cast<size_t>(bytesRead)) != 1)
            {
                throw std::runtime_error("Hash calculation failed");
            }
        }
    }

    // Step 5: Check for file reading errors
    if (file.bad())
    {
        throw std::runtime_error("Error while reading file");
    }

    // Step 6: Generate final SHA-256 hash
    std::array<unsigned char, EVP_MAX_MD_SIZE> hash{};
    unsigned int hashLength = 0;

    if (EVP_DigestFinal_ex(context.get(), hash.data(), &hashLength) != 1)
    {
        throw std::runtime_error("Hash finalization failed");
    }

    // Step 7: Convert hash into hexadecimal string
    std::ostringstream result;

    for (unsigned int i = 0; i < hashLength; i++)
    {
        result << std::hex
               << std::setw(2)
               << std::setfill('0')
               << static_cast<int>(hash[i]);
    }

    // Step 8: Return final hash
    return result.str();
}

// Function to read the complete contents of a file
bool readFile(const std::filesystem::path& filePath,
              std::vector<unsigned char>& data,
              std::string& error)
{
    // Step 1: Clear previous data and errors
    data.clear();
    error.clear();

    // Step 2: Open file in binary mode
    std::ifstream file(filePath, std::ios::binary);

    if (!file.is_open())
    {
        error = "Unable to open file: " + filePath.string();
        return false;
    }

    // Step 3: Create a buffer of 64 KB
    std::array<unsigned char, 65536> buffer{};

    // Step 4: Read file in chunks
    while (file)
    {
        file.read(reinterpret_cast<char*>(buffer.data()),
                  static_cast<std::streamsize>(buffer.size()));

        std::streamsize bytesRead = file.gcount();

        // Step 5: Store the read data in vector
        if (bytesRead > 0)
        {
            data.insert(data.end(),
                        buffer.begin(),
                        buffer.begin() + bytesRead);
        }
    }

    // Step 6: Check for reading errors
    if (file.bad())
    {
        data.clear();
        error = "Error while reading file: " + filePath.string();
        return false;
    }

    // Step 7: Reading successful
    return true;
}

// Function to delete a selected file
bool deleteFile(const std::filesystem::path& filePath,
                std::string& error)
{
    // Step 1: Clear previous error
    error.clear();

    std::error_code ec;

    // Step 2: Check if file exists (using symlink_status to handle symlinks safely)
    std::filesystem::file_status status = std::filesystem::symlink_status(filePath, ec);
    if (ec || !std::filesystem::exists(status))
    {
        error = "File does not exist: " + filePath.string();
        return false;
    }

    // Step 3: Ensure it is not a directory
    if (std::filesystem::is_directory(status))
    {
        error = "Target path is a directory, not a file: " + filePath.string();
        return false;
    }

    // Step 4: Delete the file
    if (!std::filesystem::remove(filePath, ec))
    {
        error = "Failed to delete file: " + (ec ? ec.message() : filePath.string());
        return false;
    }

    // Step 5: Deletion successful
    return true;
}

// Function to create a symbolic link pointing to a target
bool createSymlink(const std::filesystem::path& targetPath,
                   const std::filesystem::path& linkPath,
                   std::string& error)
{
    // Step 1: Clear previous error
    error.clear();

    std::error_code ec;

    // Step 2: Verify that target path exists
    if (!std::filesystem::exists(targetPath, ec))
    {
        error = "Target does not exist: " + targetPath.string();
        return false;
    }

    // Step 3: Check if the link path already exists
    std::filesystem::file_status linkStatus = std::filesystem::symlink_status(linkPath, ec);
    if (std::filesystem::exists(linkStatus))
    {
        error = "Link path already exists: " + linkPath.string();
        return false;
    }

    // Step 4: Create symlink based on target type
    if (std::filesystem::is_directory(targetPath, ec))
    {
        std::filesystem::create_directory_symlink(targetPath, linkPath, ec);
    }
    else
    {
        std::filesystem::create_symlink(targetPath, linkPath, ec);
    }

    // Step 5: Check for creation errors
    if (ec)
    {
        error = "Failed to create symlink: " + ec.message();
        return false;
    }

    // Step 6: Symlink creation successful
    return true;
}
