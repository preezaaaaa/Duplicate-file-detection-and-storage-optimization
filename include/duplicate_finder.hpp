#ifndef DUPLICATE_FINDER_HPP
#define DUPLICATE_FINDER_HPP

#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>

#include "file_scanner.hpp"
#include "file_operations.hpp"

// Represents a group of identical files sharing the same SHA-256 hash
struct DuplicateGroup
{
    std::string hash;                                  // SHA-256 hash string
    std::uintmax_t fileSize{0};                        // Size in bytes of each file
    std::vector<std::filesystem::path> files;          // List of identical file paths

    // Total bytes that can be recovered by removing (files.size() - 1) duplicates
    std::uintmax_t potentialSavings() const
    {
        return (files.size() > 1) ? static_cast<std::uintmax_t>(files.size() - 1) * fileSize : 0;
    }
};

// Summary report produced after duplicate detection
struct DuplicateReport
{
    std::size_t totalFilesScanned{0};
    std::size_t candidateFilesConsidered{0};
    std::vector<DuplicateGroup> duplicateGroups;
    std::uintmax_t totalBytesWasted{0};
    std::vector<std::string> errors;
};

// Standalone function to find duplicates in a directory
DuplicateReport findDuplicateFiles(const std::filesystem::path& rootPath,
                                   const ScanOptions& options = {});

// Class to manage duplicate detection and storage optimization
class DuplicateFinder
{
public:
    explicit DuplicateFinder(ScanOptions scanOptions = {})
        : scanner_(scanOptions) {}

    // Find all duplicates in root directory
    DuplicateReport findDuplicates(const std::filesystem::path& rootPath);

    // Optimize storage by deleting duplicates (keeps files[0] as original)
    static bool deleteDuplicates(const DuplicateGroup& group,
                                 std::vector<std::string>& errors);

    // Optimize storage by replacing duplicates with symlinks pointing to files[0]
    static bool replaceWithSymlinks(const DuplicateGroup& group,
                                    std::vector<std::string>& errors);

    void setScanOptions(const ScanOptions& options) { scanner_.setOptions(options); }
    const ScanOptions& getScanOptions() const { return scanner_.getOptions(); }

private:
    FileScanner scanner_;
};

#endif // DUPLICATE_FINDER_HPP
