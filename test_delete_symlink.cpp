#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include "file_operations.hpp"

namespace fs = std::filesystem;

// Helper to write a temporary test file
bool createDummyFile(const fs::path& path, const std::string& content)
{
    std::ofstream out(path);
    if (!out) return false;
    out << content;
    return true;
}

int main()
{
    std::cout << "========================================\n";
    std::cout << " Testing deleteFile & createSymlink\n";
    std::cout << "========================================\n\n";

    fs::path testDir = "test_files";
    if (!fs::exists(testDir))
    {
        testDir = ".";
    }

    std::string error;

    // -------------------------------------------------------------------------
    // TEST 1: deleteFile - Existing file
    // -------------------------------------------------------------------------
    std::cout << "[Test 1] deleteFile: Existing file\n";
    fs::path tempFile = testDir / "temp_to_delete.txt";
    createDummyFile(tempFile, "Temporary test data for deletion.");

    if (deleteFile(tempFile, error))
    {
        if (!fs::exists(tempFile))
        {
            std::cout << "  Status: SUCCESS (File created and successfully deleted)\n\n";
        }
        else
        {
            std::cerr << "  Status: FAILED (deleteFile returned true, but file still exists!)\n\n";
            return 1;
        }
    }
    else
    {
        std::cerr << "  Status: FAILED. Error: " << error << "\n\n";
        return 1;
    }

    // -------------------------------------------------------------------------
    // TEST 2: deleteFile - Non-existent file
    // -------------------------------------------------------------------------
    std::cout << "[Test 2] deleteFile: Non-existent file\n";
    fs::path nonExistent = testDir / "does_not_exist_12345.txt";
    if (!deleteFile(nonExistent, error))
    {
        std::cout << "  Status: SUCCESS (Expected failure handled correctly)\n";
        std::cout << "  Error reported: \"" << error << "\"\n\n";
    }
    else
    {
        std::cerr << "  Status: FAILED (deleteFile should not succeed on non-existent file)\n\n";
        return 1;
    }

    // -------------------------------------------------------------------------
    // TEST 3: deleteFile - Directory path rejection
    // -------------------------------------------------------------------------
    std::cout << "[Test 3] deleteFile: Directory path rejection\n";
    if (!deleteFile(testDir, error))
    {
        std::cout << "  Status: SUCCESS (Directory deletion safely rejected)\n";
        std::cout << "  Error reported: \"" << error << "\"\n\n";
    }
    else
    {
        std::cerr << "  Status: FAILED (deleteFile should not delete a directory)\n\n";
        return 1;
    }

    // -------------------------------------------------------------------------
    // TEST 4: createSymlink - Non-existent target
    // -------------------------------------------------------------------------
    std::cout << "[Test 4] createSymlink: Non-existent target\n";
    fs::path badTarget = testDir / "no_such_target.txt";
    fs::path linkPath = testDir / "temp_symlink.txt";
    if (!createSymlink(badTarget, linkPath, error))
    {
        std::cout << "  Status: SUCCESS (Expected failure handled correctly)\n";
        std::cout << "  Error reported: \"" << error << "\"\n\n";
    }
    else
    {
        std::cerr << "  Status: FAILED (Symlink created for non-existent target)\n\n";
        return 1;
    }

    // -------------------------------------------------------------------------
    // TEST 5: createSymlink - Valid target file
    // -------------------------------------------------------------------------
    std::cout << "[Test 5] createSymlink: Valid target file\n";
    fs::path validTarget = testDir / "symlink_original.txt";
    createDummyFile(validTarget, "Original content for symlink test.");

    // Clean up any stale link from previous runs
    std::error_code ec;
    fs::remove(linkPath, ec);

    if (createSymlink(validTarget, linkPath, error))
    {
        std::cout << "  Status: SUCCESS (Symlink created)\n";
        std::cout << "  Is symlink: " << std::boolalpha << fs::is_symlink(linkPath) << "\n";

        // TEST 6: createSymlink - Link already exists
        std::cout << "\n[Test 6] createSymlink: Destination path already exists\n";
        if (!createSymlink(validTarget, linkPath, error))
        {
            std::cout << "  Status: SUCCESS (Overwriting prevented)\n";
            std::cout << "  Error reported: \"" << error << "\"\n\n";
        }
        else
        {
            std::cerr << "  Status: FAILED (Should not overwrite existing link without error)\n\n";
        }

        // Clean up symlink and target
        deleteFile(linkPath, error);
        deleteFile(validTarget, error);
    }
    else
    {
        std::cout << "  Status: NOTE (createSymlink returned: " << error << ")\n";
        std::cout << "  (On Windows, symbolic links require Developer Mode or elevated privileges.)\n\n";
        // Clean up target
        deleteFile(validTarget, error);
    }

    std::cout << "========================================\n";
    std::cout << " All deleteFile & createSymlink tests completed!\n";
    std::cout << "========================================\n";
    return 0;
}
