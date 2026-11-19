#include <iostream>
#include <filesystem>
#include "file_scanner.hpp"

namespace fs = std::filesystem;

int main()
{
    std::cout << "========================================\n";
    std::cout << " Testing file_scanner Module\n";
    std::cout << "========================================\n\n";

    fs::path targetDir = "test_files";
    if (!fs::exists(targetDir))
    {
        targetDir = "../test_files";
    }

    std::string error;

    // -------------------------------------------------------------------------
    // TEST 1: scanDirectory on test_files
    // -------------------------------------------------------------------------
    std::cout << "[Test 1] Scanning directory: " << targetDir << "\n";
    std::vector<FileInfo> files;
    ScanOptions options;
    options.recursive = true;
    options.skipEmptyFiles = true;
    options.skipHidden = true;

    if (scanDirectory(targetDir, files, error, options))
    {
        std::cout << "  Status: SUCCESS\n";
        std::cout << "  Total files found: " << files.size() << "\n";
        for (const auto& file : files)
        {
            std::cout << "    - " << file.path.filename().string()
                      << " (" << file.size << " bytes)\n";
        }
        std::cout << "\n";
    }
    else
    {
        std::cerr << "  Status: FAILED. Error: " << error << "\n\n";
        return 1;
    }

    // -------------------------------------------------------------------------
    // TEST 2: groupCandidatesBySize (Filter unique sizes)
    // -------------------------------------------------------------------------
    std::cout << "[Test 2] Grouping files by size to identify duplicate candidates\n";
    auto candidates = groupCandidatesBySize(files);

    std::cout << "  Candidate groups (size matching >= 2 files): " << candidates.size() << "\n";
    for (const auto& [size, pathList] : candidates)
    {
        std::cout << "    Size " << size << " bytes (" << pathList.size() << " files):\n";
        for (const auto& p : pathList)
        {
            std::cout << "      * " << p.filename().string() << "\n";
        }
    }
    std::cout << "\n";

    // -------------------------------------------------------------------------
    // TEST 3: Error handling on non-existent directory
    // -------------------------------------------------------------------------
    std::cout << "[Test 3] Error handling on non-existent directory\n";
    std::vector<FileInfo> badFiles;
    if (!scanDirectory("non_existent_dir_xyz", badFiles, error, options))
    {
        std::cout << "  Status: SUCCESS (Expected failure handled correctly)\n";
        std::cout << "  Error reported: \"" << error << "\"\n\n";
    }
    else
    {
        std::cerr << "  Status: FAILED (Expected failure, but scanDirectory returned true)\n\n";
        return 1;
    }

    // -------------------------------------------------------------------------
    // TEST 4: FileScanner OOP Class Wrapper
    // -------------------------------------------------------------------------
    std::cout << "[Test 4] Testing FileScanner class wrapper\n";
    FileScanner scanner(options);
    auto groupResult = scanner.scanAndGroup(targetDir, error);
    std::cout << "  Status: SUCCESS (Retrieved " << groupResult.size() << " candidate size groups)\n\n";

    std::cout << "========================================\n";
    std::cout << " All file_scanner tests completed!\n";
    std::cout << "========================================\n";
    return 0;
}
