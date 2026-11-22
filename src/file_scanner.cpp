
#include "file_scanner.hpp"

#include <filesystem>
#include <iostream>
#include <system_error>

namespace fs = std::filesystem;

std::vector<std::string> scanDirectory(const std::string& rootPath)
{
    std::vector<std::string> filePaths;

    // Convert the given string into a filesystem path
    fs::path root(rootPath);

    std::error_code ec;

    // Check whether the path exists
    if (!fs::exists(root, ec) || ec)
    {
        std::cerr << "Error: Directory does not exist.\n";
        return filePaths;
    }

    // Check whether the given path is a directory
    if (!fs::is_directory(root, ec) || ec)
    {
        std::cerr << "Error: Given path is not a directory.\n";
        return filePaths;
    }

    // Create a recursive directory iterator
    fs::recursive_directory_iterator it(
        root,
        fs::directory_options::skip_permission_denied,
        ec
    );

    fs::recursive_directory_iterator end;

    // Traverse all directories and subdirectories
    while (!ec && it != end)
    {
        // Skip the .git directory
        if (it->is_directory() &&
            it->path().filename() == ".git")
        {
            it.disable_recursion_pending();
            it.increment(ec);
            continue;
        }

        // Check whether the current entry is a regular file
        std::error_code fileError;

        if (it->is_regular_file(fileError) && !fileError)
        {
            // Store the complete file path
            filePaths.push_back(it->path().string());
        }

        // Move to the next entry
        it.increment(ec);
    }

    // Display a warning if a filesystem error occurs
    if (ec)
    {
        std::cerr << "Warning: Some directories could not be scanned: "
                  << ec.message() << '\n';
    }

    return filePaths;
}
