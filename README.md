# Duplicate File Detection and Storage Optimization

A modern C++17 application for detecting duplicate files using multi-stage file scanning and SHA-256 cryptographic hashing, featuring automated storage optimization (file deletion or symbolic link substitution).

---

## Features

- **Fast Multi-Stage Detection**:
  - **Phase 1 (Directory Traversal)**: Recursively collects file metadata while skipping hidden files/dotfiles and unreadable paths safely.
  - **Phase 2 (Size Grouping)**: Immediately filters out files with unique sizes before hashing, drastically cutting down I/O overhead.
  - **Phase 3 (Deep SHA-256 Hashing)**: Computes cryptographic hashes only for files that share identical byte sizes using OpenSSL EVP.
- **Storage Optimization**:
  - **Deletion**: Keeps the original file and deletes duplicate copies to reclaim storage space.
  - **Symbolic Linking**: Replaces duplicates with symlinks pointing to the original file to save disk space while preserving file structure.
- **Dual Mode CLI**:
  - **Command-line mode**: Run directly by passing a directory path (`DuplicateFileDetection <directory_path>`).
  - **Interactive mode**: Run without arguments for an interactive menu with configuration options.
- **Modular Architecture**:
  - `file_operations`: Low-level file I/O, OpenSSL SHA-256 hashing, deletion, and symlink creation.
  - `file_scanner`: Recursive directory scanning and size-based candidate grouping.
  - `duplicate_finder`: High-level duplicate detection orchestrator and storage optimizer.
  - `ui`: Formatted CLI output, byte formatting, and interactive user prompts.

---

## Project Structure

```text
├── CMakeLists.txt              # CMake build configuration
├── README.md                   # Project documentation
├── main.cpp                    # Main application entry point
├── include/
│   ├── duplicate_finder.hpp    # Duplicate detection and optimization logic
│   ├── file_operations.hpp     # SHA-256 hashing, file deletion, symlinks
│   ├── file_scanner.hpp        # Directory traversal & candidate grouping
│   └── ui.hpp                  # CLI banners, menus, reports, and prompts
├── src/
│   ├── duplicate_finder.cpp    # Duplicate detection implementation
│   ├── file_operations.cpp     # File operations implementation
│   ├── file_scanner.cpp        # File scanner implementation
│   └── ui.cpp                  # UI & optimization workflow implementation
├── test_files/                 # Sample test files and tests
│   ├── file1.txt
│   ├── file2.txt               # Duplicate of file1.txt
│   ├── file3.txt
│   └── test_read_file.cpp
├── test_deep_hash.cpp          # Unit test for calculateDeepHash
├── test_delete_symlink.cpp     # Unit test for deleteFile & createSymlink
└── test_file_scanner.cpp       # Unit test for scanDirectory & size grouping
```

---

## Prerequisites

- **C++17 Compiler** (GCC 9+, Clang 10+, or MSVC 2019+)
- **CMake 3.16+**
- **OpenSSL** (libcrypto)

---

## Building the Project

```bash
# Configure the build directory
cmake -B build -S .

# Build all libraries, tests, and the main executable
cmake --build build
```

---

## Running the Application

### Interactive Menu Mode
```bash
./build/DuplicateFileDetection
```

### Direct CLI Scan
```bash
./build/DuplicateFileDetection test_files
```

---

## Running the Test Suite

```bash
# Test 1: SHA-256 Deep Hashing
./build/test_deep_hash

# Test 2: File Reading
./build/test_read_file

# Test 3: File Deletion & Symbolic Linking
./build/test_delete_symlink

# Test 4: Directory Scanning & Size Grouping
./build/test_file_scanner

# Test 5: Full Duplicate Detection & Optimization
./build/test_duplicate_finder
```
