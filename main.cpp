#include <iostream>
#include <filesystem>
#include <string>

#include "file_operations.hpp"
#include "file_scanner.hpp"
#include "duplicate_finder.hpp"
#include "ui.hpp"

namespace fs = std::filesystem;

void runInteractiveScan()
{
    std::string dirInput = UI::promptInput("\nEnter directory path to scan (or press Enter for current directory): ");
    fs::path targetDir = dirInput.empty() ? fs::current_path() : fs::path(dirInput);

    if (!fs::exists(targetDir) || !fs::is_directory(targetDir))
    {
        std::cerr << "Error: The path \"" << targetDir.string() << "\" is not a valid directory.\n";
        return;
    }

    ScanOptions options;
    options.recursive = UI::promptConfirmation("Include subdirectories (recursive scan)?");
    options.skipHidden = UI::promptConfirmation("Skip hidden files and directories (recommended)?");
    options.skipEmptyFiles = true;

    std::cout << "\nScanning \"" << targetDir.string() << "\" for duplicates...\n";

    DuplicateFinder finder(options);
    DuplicateReport report = finder.findDuplicates(targetDir);

    UI::displayReport(report);

    if (!report.duplicateGroups.empty())
    {
        UI::handleOptimization(report);
    }
}

void runSingleFileHash()
{
    std::string filePathStr = UI::promptInput("\nEnter file path to hash: ");
    fs::path filePath(filePathStr);

    if (!fs::exists(filePath) || !fs::is_regular_file(filePath))
    {
        std::cerr << "Error: The path \"" << filePath.string() << "\" is not a valid regular file.\n";
        return;
    }

    try
    {
        std::error_code ec;
        auto fileSize = fs::file_size(filePath, ec);
        std::string hash = calculateDeepHash(filePath);

        std::cout << "\nFile Details:\n";
        std::cout << "  Path     : " << filePath.string() << "\n";
        std::cout << "  Size     : " << UI::formatBytes(fileSize) << "\n";
        std::cout << "  SHA-256  : " << hash << "\n";
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Error computing hash: " << ex.what() << "\n";
    }
}

int main(int argc, char* argv[])
{
    UI::printBanner();

    // If directory path passed via command line, perform scan directly
    if (argc > 1)
    {
        std::string arg = argv[1];
        if (arg == "--help" || arg == "-h")
        {
            std::cout << "Usage: " << argv[0] << " [directory_path]\n";
            std::cout << "If no directory is specified, runs in interactive menu mode.\n";
            return 0;
        }

        fs::path targetDir(arg);
        if (!fs::exists(targetDir) || !fs::is_directory(targetDir))
        {
            std::cerr << "Error: Invalid directory: " << targetDir.string() << "\n";
            return 1;
        }

        std::cout << "\nScanning directory: " << targetDir.string() << "\n";
        ScanOptions options;
        options.recursive = true;
        options.skipHidden = true;
        options.skipEmptyFiles = true;

        DuplicateFinder finder(options);
        DuplicateReport report = finder.findDuplicates(targetDir);

        UI::displayReport(report);
        if (!report.duplicateGroups.empty())
        {
            UI::handleOptimization(report);
        }
        return 0;
    }

    // Interactive Menu Loop
    bool running = true;
    while (running)
    {
        UI::printMenu();
        int choice = UI::promptChoice(1, 3);

        switch (choice)
        {
            case 1:
                runInteractiveScan();
                break;
            case 2:
                runSingleFileHash();
                break;
            case 3:
                std::cout << "\nThank you for using Duplicate File Detection & Storage Optimization!\n";
                running = false;
                break;
        }
    }

    return 0;
}
