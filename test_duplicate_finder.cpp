#include <iostream>
#include <fstream>
#include <filesystem>
#include "duplicate_finder.hpp"

namespace fs = std::filesystem;

int main()
{
    std::cout << "========================================\n";
    std::cout << " Testing duplicate_finder Module\n";
    std::cout << "========================================\n\n";

    fs::path targetDir = "test_files";
    if (!fs::exists(targetDir))
    {
        targetDir = "../test_files";
    }

    // -------------------------------------------------------------------------
    // TEST 1: Detect duplicate files in test_files
    // -------------------------------------------------------------------------
    std::cout << "[Test 1] Scanning for duplicates in: " << targetDir << "\n";

    ScanOptions options;
    options.recursive = true;
    options.skipEmptyFiles = true;
    options.skipHidden = true;

    DuplicateReport report = findDuplicateFiles(targetDir, options);

    std::cout << "  Files scanned: " << report.totalFilesScanned << "\n";
    std::cout << "  Candidates considered (size matches): " << report.candidateFilesConsidered << "\n";
    std::cout << "  Duplicate groups found: " << report.duplicateGroups.size() << "\n";
    std::cout << "  Potential space savings: " << report.totalBytesWasted << " bytes\n\n";

    if (report.duplicateGroups.empty())
    {
        std::cerr << "  FAILED: Expected duplicate group between file1.txt and file2.txt\n";
        return 1;
    }

    for (std::size_t i = 0; i < report.duplicateGroups.size(); ++i)
    {
        const auto& group = report.duplicateGroups[i];
        std::cout << "  Group #" << (i + 1) << " [Hash: " << group.hash.substr(0, 16) << "...]\n";
        std::cout << "    Size per file: " << group.fileSize << " bytes\n";
        std::cout << "    Files in group (" << group.files.size() << "):\n";
        for (const auto& file : group.files)
        {
            std::cout << "      - " << file.filename().string() << "\n";
        }
    }
    std::cout << "\n";

    // -------------------------------------------------------------------------
    // TEST 2: Storage optimization with temporary duplicate
    // -------------------------------------------------------------------------
    std::cout << "[Test 2] Storage optimization (deleteDuplicates)\n";
    fs::path tempOriginal = targetDir / "temp_orig.txt";
    fs::path tempDuplicate = targetDir / "temp_dup.txt";

    {
        std::ofstream f1(tempOriginal);
        f1 << "Identical test content for storage optimization.";
        std::ofstream f2(tempDuplicate);
        f2 << "Identical test content for storage optimization.";
    }

    DuplicateReport tempReport = findDuplicateFiles(targetDir, options);
    bool foundTempGroup = false;
    DuplicateGroup tempGroup;

    for (const auto& grp : tempReport.duplicateGroups)
    {
        bool hasOrig = false, hasDup = false;
        for (const auto& f : grp.files)
        {
            if (f.filename() == "temp_orig.txt") hasOrig = true;
            if (f.filename() == "temp_dup.txt") hasDup = true;
        }
        if (hasOrig && hasDup)
        {
            foundTempGroup = true;
            tempGroup = grp;
            break;
        }
    }

    if (foundTempGroup)
    {
        std::cout << "  Identified temporary duplicate group successfully.\n";
        std::vector<std::string> errors;
        bool deleted = DuplicateFinder::deleteDuplicates(tempGroup, errors);

        if (deleted && fs::exists(tempGroup.files[0]) && !fs::exists(tempGroup.files[1]))
        {
            std::cout << "  Status: SUCCESS (Original preserved, duplicate safely deleted)\n\n";
        }
        else
        {
            std::cerr << "  Status: FAILED to properly delete duplicate.\n\n";
            return 1;
        }
    }

    // Clean up temp original
    std::error_code ec;
    fs::remove(tempOriginal, ec);
    fs::remove(tempDuplicate, ec);

    // -------------------------------------------------------------------------
    // TEST 3: Error handling on non-existent directory
    // -------------------------------------------------------------------------
    std::cout << "[Test 3] Error handling on invalid directory\n";
    DuplicateReport badReport = findDuplicateFiles("invalid_dir_987", options);
    if (!badReport.errors.empty())
    {
        std::cout << "  Status: SUCCESS (Reported error: " << badReport.errors[0] << ")\n\n";
    }
    else
    {
        std::cerr << "  Status: FAILED (Expected error was not recorded)\n\n";
        return 1;
    }

    std::cout << "========================================\n";
    std::cout << " All duplicate_finder tests completed!\n";
    std::cout << "========================================\n";
    return 0;
}
