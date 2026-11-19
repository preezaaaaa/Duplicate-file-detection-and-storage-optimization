#include <iostream>
#include <filesystem>
#include "file_operations.hpp"

int main()
{
    try
    {
        std::cout << "File 1 Hash: "
                  << calculateDeepHash("test_files/file1.txt")
                  << "\n\n";

        std::cout << "File 2 Hash: "
                  << calculateDeepHash("test_files/file2.txt")
                  << "\n\n";

        std::cout << "File 3 Hash: "
                  << calculateDeepHash("test_files/file3.txt")
                  << "\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}