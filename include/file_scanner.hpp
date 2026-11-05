
#ifndef FILE_SCANNER_HPP
#define FILE_SCANNER_HPP

#include <string>
#include <vector>

// Scans a directory and returns the paths of all files
std::vector<std::string> scanDirectory(const std::string& rootPath);

#endif
