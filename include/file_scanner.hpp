#ifndef FILE_SCANNER_HPP
#define FILE_SCANNER_HPP

#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>

// Represents metadata for a scanned file
struct FileInfo
{
    std::filesystem::path path;
    std::uintmax_t size{0};
};

// Configuration options for directory scanning
struct ScanOptions
{
    bool recursive{true};          // Recursively traverse subdirectories
    bool skipEmptyFiles{true};     // Skip 0-byte files
    bool skipHidden{true};         // Skip hidden files/directories (starting with '.')
};

// Recursively or non-recursively scan a directory and collect all regular files
bool scanDirectory(const std::filesystem::path& rootPath,
                   std::vector<FileInfo>& fileList,
                   std::string& error,
                   const ScanOptions& options = {});

// Group scanned files by size and retain only those with 2 or more files (candidates for duplicates)
std::unordered_map<std::uintmax_t, std::vector<std::filesystem::path>>
groupCandidatesBySize(const std::vector<FileInfo>& fileList);

// Class wrapper providing an object-oriented interface
class FileScanner
{
public:
    explicit FileScanner(ScanOptions options = {}) : options_(options) {}

    bool scan(const std::filesystem::path& rootPath,
              std::vector<FileInfo>& fileList,
              std::string& error) const;

    std::unordered_map<std::uintmax_t, std::vector<std::filesystem::path>>
    scanAndGroup(const std::filesystem::path& rootPath,
                 std::string& error) const;

    void setOptions(const ScanOptions& options) { options_ = options; }
    const ScanOptions& getOptions() const { return options_; }

private:
    ScanOptions options_;
};

#endif // FILE_SCANNER_HPP
