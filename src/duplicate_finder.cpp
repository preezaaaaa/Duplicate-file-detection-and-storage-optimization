#include "duplicate_finder.hpp"

#include <iostream>
#include <unordered_map>
#include <utility>

// Standalone function to find duplicates
DuplicateReport findDuplicateFiles(const std::filesystem::path& rootPath,
                                   const ScanOptions& options)
{
    DuplicateFinder finder(options);
    return finder.findDuplicates(rootPath);
}

// Find all duplicates in root directory
DuplicateReport DuplicateFinder::findDuplicates(const std::filesystem::path& rootPath)
{
    DuplicateReport report;

    // Step 1: Scan directory to retrieve all matching regular files
    std::vector<FileInfo> scannedFiles;
    std::string scanError;

    if (!scanner_.scan(rootPath, scannedFiles, scanError))
    {
        report.errors.push_back(scanError);
        return report;
    }

    report.totalFilesScanned = scannedFiles.size();

    // Step 2: Group files by byte size (filter out unique sizes)
    auto sizeCandidates = groupCandidatesBySize(scannedFiles);

    for (const auto& [size, paths] : sizeCandidates)
    {
        report.candidateFilesConsidered += paths.size();
    }

    // Step 3: Compute SHA-256 deep hash only for candidate files sharing a size
    for (const auto& [size, paths] : sizeCandidates)
    {
        std::unordered_map<std::string, std::vector<std::filesystem::path>> hashGroups;

        for (const auto& filePath : paths)
        {
            try
            {
                std::string hash = calculateDeepHash(filePath);
                hashGroups[hash].push_back(filePath);
            }
            catch (const std::exception& ex)
            {
                report.errors.push_back("Failed to hash " + filePath.string() + ": " + ex.what());
            }
        }

        // Step 4: Add groups with 2 or more matching hashes to duplicate report
        for (auto& [hash, matchingFiles] : hashGroups)
        {
            if (matchingFiles.size() >= 2)
            {
                DuplicateGroup group;
                group.hash = hash;
                group.fileSize = size;
                group.files = std::move(matchingFiles);

                report.totalBytesWasted += group.potentialSavings();
                report.duplicateGroups.push_back(std::move(group));
            }
        }
    }

    return report;
}

// Storage optimization: delete duplicate files, keeping files[0] as original
bool DuplicateFinder::deleteDuplicates(const DuplicateGroup& group,
                                       std::vector<std::string>& errors)
{
    if (group.files.size() <= 1)
    {
        return true;
    }

    bool allSuccess = true;

    // Retain group.files[0], remove the rest
    for (std::size_t i = 1; i < group.files.size(); ++i)
    {
        std::string err;
        if (!deleteFile(group.files[i], err))
        {
            errors.push_back(err);
            allSuccess = false;
        }
    }

    return allSuccess;
}

// Storage optimization: replace duplicate files with symbolic links to files[0]
bool DuplicateFinder::replaceWithSymlinks(const DuplicateGroup& group,
                                         std::vector<std::string>& errors)
{
    if (group.files.size() <= 1)
    {
        return true;
    }

    bool allSuccess = true;
    const auto& original = group.files[0];

    // For every duplicate, delete the file and create a symlink to original
    for (std::size_t i = 1; i < group.files.size(); ++i)
    {
        const auto& duplicate = group.files[i];
        std::string err;

        // Step 1: Remove existing duplicate file
        if (!deleteFile(duplicate, err))
        {
            errors.push_back("Failed to remove duplicate before linking: " + err);
            allSuccess = false;
            continue;
        }

        // Step 2: Create symlink pointing to original
        if (!createSymlink(original, duplicate, err))
        {
            errors.push_back("Failed to create symlink: " + err);
            allSuccess = false;
        }
    }

    return allSuccess;
}
