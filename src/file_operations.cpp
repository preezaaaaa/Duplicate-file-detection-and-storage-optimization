#include "file_operations.hpp"

#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <system_error>

#include <openssl/evp.h>

namespace fs = std::filesystem;

// ============================================================================
// Person 3 (Heena) Implementations
// ============================================================================

bool fileExists(const std::string& filePath)
{
    std::error_code ec;
    return fs::exists(filePath, ec) && fs::is_regular_file(filePath, ec);
}

std::uintmax_t getFileSize(const std::string& filePath)
{
    std::error_code ec;
    auto size = fs::file_size(filePath, ec);
    if (ec)
        return 0;
    return size;
}

std::string readFile(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open())
        return "";

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

bool deleteFile(const std::string& filePath)
{
    std::error_code ec;
    bool deleted = fs::remove(filePath, ec);
    return deleted && !ec;
}

bool moveFile(const std::string& sourcePath,
              const std::string& destinationPath)
{
    std::error_code ec;
    fs::rename(sourcePath, destinationPath, ec);
    return !ec;
}

// ============================================================================
// Person 4 (Janvi) Implementations
// ============================================================================

std::string calculateDeepHash(const std::filesystem::path& filePath)
{
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open())
    {
        throw std::runtime_error("Unable to open file: " + filePath.string());
    }

    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>
        context(EVP_MD_CTX_new(), EVP_MD_CTX_free);

    if (!context)
    {
        throw std::runtime_error("Unable to create hash context");
    }

    if (EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1)
    {
        throw std::runtime_error("SHA-256 initialization failed");
    }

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

    if (file.bad())
    {
        throw std::runtime_error("Error while reading file");
    }

    std::array<unsigned char, EVP_MAX_MD_SIZE> hash{};
    unsigned int hashLength = 0;

    if (EVP_DigestFinal_ex(context.get(), hash.data(), &hashLength) != 1)
    {
        throw std::runtime_error("Hash finalization failed");
    }

    std::ostringstream result;
    for (unsigned int i = 0; i < hashLength; i++)
    {
        result << std::hex
               << std::setw(2)
               << std::setfill('0')
               << static_cast<int>(hash[i]);
    }

    return result.str();
}

bool readFile(const std::filesystem::path& filePath,
              std::vector<unsigned char>& data,
              std::string& error)
{
    data.clear();
    error.clear();

    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open())
    {
        error = "Unable to open file: " + filePath.string();
        return false;
    }

    std::array<unsigned char, 65536> buffer{};

    while (file)
    {
        file.read(reinterpret_cast<char*>(buffer.data()),
                  static_cast<std::streamsize>(buffer.size()));
        std::streamsize bytesRead = file.gcount();

        if (bytesRead > 0)
        {
            data.insert(data.end(), buffer.begin(), buffer.begin() + bytesRead);
        }
    }

    if (file.bad())
    {
        data.clear();
        error = "Error while reading file: " + filePath.string();
        return false;
    }

    return true;
}

bool deleteFile(const std::filesystem::path& filePath,
                std::string& error)
{
    error.clear();
    std::error_code ec;

    fs::file_status status = fs::symlink_status(filePath, ec);
    if (ec || !fs::exists(status))
    {
        error = "File does not exist: " + filePath.string();
        return false;
    }

    if (fs::is_directory(status))
    {
        error = "Target path is a directory, not a file: " + filePath.string();
        return false;
    }

    if (!fs::remove(filePath, ec))
    {
        error = "Failed to delete file: " + (ec ? ec.message() : filePath.string());
        return false;
    }

    return true;
}

bool createSymlink(const std::filesystem::path& targetPath,
                   const std::filesystem::path& linkPath,
                   std::string& error)
{
    error.clear();
    std::error_code ec;

    if (!fs::exists(targetPath, ec))
    {
        error = "Target does not exist: " + targetPath.string();
        return false;
    }

    fs::file_status linkStatus = fs::symlink_status(linkPath, ec);
    if (fs::exists(linkStatus))
    {
        error = "Link path already exists: " + linkPath.string();
        return false;
    }

    if (fs::is_directory(targetPath, ec))
    {
        fs::create_directory_symlink(targetPath, linkPath, ec);
    }
    else
    {
        fs::create_symlink(targetPath, linkPath, ec);
    }

    if (ec)
    {
        error = "Failed to create symlink: " + ec.message();
        return false;
    }

    return true;
}