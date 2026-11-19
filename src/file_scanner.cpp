#include "file_scanner.hpp"

#include <system_error>
#include <algorithm>

namespace
{
    // Helper function to check if any part of the path is hidden (starts with '.')
    bool isPathHidden(const std::filesystem::path& path)
    {
        for (const auto& part : path)
        {
            std::string name = part.string();
            if (name.size() > 1 && name[0] == '.' && name != "." && name != "..")
            {
                return true;
            }
        }
        return false;
    }
}

// Recursively or non-recursively scan a directory and collect all regular files
bool scanDirectory(const std::filesystem::path& rootPath,
                   std::vector<FileInfo>& fileList,
                   std::string& error,
                   const ScanOptions& options)
{
    // Step 1: Clear previous results and errors
    fileList.clear();
    error.clear();

    std::error_code ec;

    // Step 2: Validate root path exists
    if (!std::filesystem::exists(rootPath, ec))
    {
        error = "Directory does not exist: " + rootPath.string();
        return false;
    }

    // Step 3: Validate that root path is indeed a directory
    if (!std::filesystem::is_directory(rootPath, ec))
    {
        error = "Path is not a directory: " + rootPath.string();
        return false;
    }

    // Step 4: Traverse directory based on options
    if (options.recursive)
    {
        auto it = std::filesystem::recursive_directory_iterator(
            rootPath,
            std::filesystem::directory_options::skip_permission_denied,
            ec
        );

        if (ec)
        {
            error = "Failed to open directory for traversal: " + ec.message();
            return false;
        }

        auto endIt = std::filesystem::recursive_directory_iterator();

        while (it != endIt)
        {
            const auto& entry = *it;

            // Skip hidden directories and their subtrees
            if (options.skipHidden && isPathHidden(entry.path()))
            {
                if (entry.is_directory(ec))
                {
                    it.disable_recursion_pending();
                }
                it.increment(ec);
                if (ec) ec.clear();
                continue;
            }

            // Check if regular file
            if (entry.is_regular_file(ec))
            {
                auto fileSize = entry.file_size(ec);
                if (!ec)
                {
                    if (!options.skipEmptyFiles || fileSize > 0)
                    {
                        fileList.push_back({entry.path(), fileSize});
                    }
                }
            }

            // Move to next entry, handling permission errors gracefully
            it.increment(ec);
            if (ec)
            {
                ec.clear();
            }
        }
    }
    else
    {
        auto it = std::filesystem::directory_iterator(
            rootPath,
            std::filesystem::directory_options::skip_permission_denied,
            ec
        );

        if (ec)
        {
            error = "Failed to open directory for traversal: " + ec.message();
            return false;
        }

        auto endIt = std::filesystem::directory_iterator();

        while (it != endIt)
        {
            const auto& entry = *it;

            // Skip hidden files if configured
            if (options.skipHidden && isPathHidden(entry.path()))
            {
                it.increment(ec);
                if (ec) ec.clear();
                continue;
            }

            // Check if regular file
            if (entry.is_regular_file(ec))
            {
                auto fileSize = entry.file_size(ec);
                if (!ec)
                {
                    if (!options.skipEmptyFiles || fileSize > 0)
                    {
                        fileList.push_back({entry.path(), fileSize});
                    }
                }
            }

            it.increment(ec);
            if (ec)
            {
                ec.clear();
            }
        }
    }

    // Step 5: Traversal completed successfully
    return true;
}

// Group scanned files by size and retain only those with 2 or more files (candidates for duplicates)
std::unordered_map<std::uintmax_t, std::vector<std::filesystem::path>>
groupCandidatesBySize(const std::vector<FileInfo>& fileList)
{
    // Step 1: Map all files by their size
    std::unordered_map<std::uintmax_t, std::vector<std::filesystem::path>> allSizeGroups;
    for (const auto& file : fileList)
    {
        allSizeGroups[file.size].push_back(file.path);
    }

    // Step 2: Retain only groups with 2 or more files
    std::unordered_map<std::uintmax_t, std::vector<std::filesystem::path>> candidateGroups;
    for (auto& [size, paths] : allSizeGroups)
    {
        if (paths.size() >= 2)
        {
            candidateGroups.emplace(size, std::move(paths));
        }
    }

    // Step 3: Return filtered candidates
    return candidateGroups;
}

// Object-oriented FileScanner wrapper implementations
bool FileScanner::scan(const std::filesystem::path& rootPath,
                       std::vector<FileInfo>& fileList,
                       std::string& error) const
{
    return scanDirectory(rootPath, fileList, error, options_);
}

std::unordered_map<std::uintmax_t, std::vector<std::filesystem::path>>
FileScanner::scanAndGroup(const std::filesystem::path& rootPath,
                          std::string& error) const
{
    std::vector<FileInfo> files;
    if (!scanDirectory(rootPath, files, error, options_))
    {
        return {};
    }
    return groupCandidatesBySize(files);
}
