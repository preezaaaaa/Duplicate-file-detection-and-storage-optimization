#ifndef UI_HPP
#define UI_HPP

#include <string>
#include <cstdint>
#include "duplicate_finder.hpp"

namespace UI
{
    // Display header and menu
    void printBanner();
    void printMenu();

    // Format byte count into human-readable representation (e.g. 1.25 MB)
    std::string formatBytes(std::uintmax_t bytes);

    // Display detailed duplicate detection report
    void displayReport(const DuplicateReport& report);

    // Display details for a single duplicate group
    void displayGroup(const DuplicateGroup& group, std::size_t index);

    // Interactive user prompts
    std::string promptInput(const std::string& prompt);
    int promptChoice(int minOption, int maxOption);
    bool promptConfirmation(const std::string& message);

    // Interactive storage optimization workflow
    void handleOptimization(DuplicateReport& report);
}

#endif // UI_HPP
