#include "ui.hpp"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <limits>
#include <algorithm>

namespace UI
{
    void printBanner()
    {
        std::cout << "============================================================\n";
        std::cout << "    Duplicate File Detection & Storage Optimization System  \n";
        std::cout << "============================================================\n";
    }

    void printMenu()
    {
        std::cout << "\n-------------------- MAIN MENU --------------------\n";
        std::cout << "  1. Scan a directory for duplicate files\n";
        std::cout << "  2. Compute SHA-256 hash of a single file\n";
        std::cout << "  3. Exit\n";
        std::cout << "---------------------------------------------------\n";
    }

    std::string formatBytes(std::uintmax_t bytes)
    {
        constexpr std::uintmax_t KB = 1024ULL;
        constexpr std::uintmax_t MB = 1024ULL * 1024ULL;
        constexpr std::uintmax_t GB = 1024ULL * 1024ULL * 1024ULL;

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);

        if (bytes >= GB)
        {
            oss << (static_cast<double>(bytes) / static_cast<double>(GB)) << " GB";
        }
        else if (bytes >= MB)
        {
            oss << (static_cast<double>(bytes) / static_cast<double>(MB)) << " MB";
        }
        else if (bytes >= KB)
        {
            oss << (static_cast<double>(bytes) / static_cast<double>(KB)) << " KB";
        }
        else
        {
            oss << bytes << " Bytes";
        }

        return oss.str();
    }

    void displayGroup(const DuplicateGroup& group, std::size_t index)
    {
        std::cout << "\n  [Duplicate Group #" << index << "]\n";
        std::cout << "    SHA-256 Hash : " << group.hash << "\n";
        std::cout << "    File Size    : " << formatBytes(group.fileSize) << "\n";
        std::cout << "    Copies Found : " << group.files.size() << "\n";
        std::cout << "    Recoverable  : " << formatBytes(group.potentialSavings()) << "\n";
        std::cout << "    Files:\n";

        for (std::size_t i = 0; i < group.files.size(); ++i)
        {
            if (i == 0)
            {
                std::cout << "      [Original]  " << group.files[i].string() << "\n";
            }
            else
            {
                std::cout << "      [Duplicate] " << group.files[i].string() << "\n";
            }
        }
    }

    void displayReport(const DuplicateReport& report)
    {
        std::cout << "\n==================== SCAN SUMMARY ====================\n";
        std::cout << "  Total Files Scanned      : " << report.totalFilesScanned << "\n";
        std::cout << "  Candidate Files Evaluated: " << report.candidateFilesConsidered << "\n";
        std::cout << "  Duplicate Groups Found   : " << report.duplicateGroups.size() << "\n";
        std::cout << "  Total Reclaimable Space  : " << formatBytes(report.totalBytesWasted) << "\n";
        std::cout << "======================================================\n";

        if (!report.errors.empty())
        {
            std::cout << "\nWarnings / Non-fatal Errors Encountered:\n";
            for (const auto& err : report.errors)
            {
                std::cout << "  ! " << err << "\n";
            }
        }

        if (report.duplicateGroups.empty())
        {
            std::cout << "\nNo duplicate files found! Your storage is already optimized.\n";
            return;
        }

        for (std::size_t i = 0; i < report.duplicateGroups.size(); ++i)
        {
            displayGroup(report.duplicateGroups[i], i + 1);
        }
    }

    std::string promptInput(const std::string& prompt)
    {
        std::cout << prompt;
        std::string input;
        std::getline(std::cin, input);

        // Trim leading and trailing whitespace
        auto start = input.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        auto end = input.find_last_not_of(" \t\r\n");

        std::string trimmed = input.substr(start, end - start + 1);
        // Strip quotes if user dragged/dropped a quoted path in terminal
        if (trimmed.size() >= 2 && trimmed.front() == '"' && trimmed.back() == '"')
        {
            trimmed = trimmed.substr(1, trimmed.size() - 2);
        }
        return trimmed;
    }

    int promptChoice(int minOption, int maxOption)
    {
        while (true)
        {
            std::cout << "Enter your choice (" << minOption << "-" << maxOption << "): ";
            int choice = 0;
            if (std::cin >> choice)
            {
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                if (choice >= minOption && choice <= maxOption)
                {
                    return choice;
                }
            }
            else
            {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            std::cout << "Invalid choice. Please try again.\n";
        }
    }

    bool promptConfirmation(const std::string& message)
    {
        std::cout << message << " [y/N]: ";
        std::string response;
        std::getline(std::cin, response);

        if (!response.empty() && (response[0] == 'y' || response[0] == 'Y'))
        {
            return true;
        }
        return false;
    }

    void handleOptimization(DuplicateReport& report)
    {
        if (report.duplicateGroups.empty())
        {
            return;
        }

        std::cout << "\n---------------- STORAGE OPTIMIZATION ----------------\n";
        std::cout << "  1. Delete duplicates (preserves 1 original per group)\n";
        std::cout << "  2. Replace duplicates with symbolic links\n";
        std::cout << "  3. Return to Main Menu (Do not modify files)\n";
        std::cout << "------------------------------------------------------\n";

        int choice = promptChoice(1, 3);
        if (choice == 3)
        {
            std::cout << "Optimization cancelled. No files were modified.\n";
            return;
        }

        if (choice == 1)
        {
            if (!promptConfirmation("WARNING: This will permanently delete duplicate files. Proceed?"))
            {
                std::cout << "Action aborted by user.\n";
                return;
            }

            std::size_t deletedCount = 0;
            std::uintmax_t freedBytes = 0;

            for (const auto& group : report.duplicateGroups)
            {
                std::vector<std::string> errors;
                if (DuplicateFinder::deleteDuplicates(group, errors))
                {
                    deletedCount += (group.files.size() - 1);
                    freedBytes += group.potentialSavings();
                }
                else
                {
                    for (const auto& err : errors)
                    {
                        std::cerr << "  Error: " << err << "\n";
                    }
                }
            }

            std::cout << "\nOptimization Complete!\n";
            std::cout << "  Deleted " << deletedCount << " duplicate files.\n";
            std::cout << "  Freed " << formatBytes(freedBytes) << " of disk space.\n";
        }
        else if (choice == 2)
        {
            if (!promptConfirmation("Replace duplicate files with symbolic links?"))
            {
                std::cout << "Action aborted by user.\n";
                return;
            }

            std::size_t linkCount = 0;

            for (const auto& group : report.duplicateGroups)
            {
                std::vector<std::string> errors;
                if (DuplicateFinder::replaceWithSymlinks(group, errors))
                {
                    linkCount += (group.files.size() - 1);
                }
                else
                {
                    for (const auto& err : errors)
                    {
                        std::cerr << "  Error: " << err << "\n";
                    }
                }
            }

            std::cout << "\nOptimization Complete!\n";
            std::cout << "  Created " << linkCount << " symbolic links pointing to original files.\n";
        }
    }
}
