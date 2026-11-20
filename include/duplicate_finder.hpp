// ============================================================================
//  HashTable.hpp
//  C++ Duplicate File Detector  -  Person 2 : Data Architect
//
//  A thread-safe "hash -> list of file paths" table.
//
//      KEY   : file hash, e.g. "FAST:ABC123", "DEEP_IMAGE:XYZ789"
//      VALUE : every file path that produced that hash
//
//  Any group that holds 2 or more paths is a group of duplicate files.
//
//  This module has NO dependency on the crawler, the scan engines or the UI.
//  Only the C++17 standard library is used.
// ============================================================================

#pragma once

#include <cstddef>   // std::size_t
#include <iosfwd>    // std::ostream (forward declaration only)
#include <mutex>     // std::mutex
#include <string>    // std::string
#include <unordered_map>
#include <vector>

class ThreadSafeHashTable
{
public:
    // Convenience name for the container type that is handed to other modules.
    // It is EXACTLY std::unordered_map<std::string, std::vector<std::string>>,
    // so `auto duplicates = table.getDuplicateGroups();` works as expected.
    using FileGroups = std::unordered_map<std::string, std::vector<std::string>>;

    ThreadSafeHashTable() = default;
    ~ThreadSafeHashTable() = default;

    // A mutex cannot be copied, so the table must never be copied either.
    // Pass it to other modules by REFERENCE:  void scan(ThreadSafeHashTable& table)
    ThreadSafeHashTable(const ThreadSafeHashTable&) = delete;
    ThreadSafeHashTable& operator=(const ThreadSafeHashTable&) = delete;

    // ------------------------------------------------------------------
    // Writing
    // ------------------------------------------------------------------

    // Store `filePath` under `hash`.
    //   * hash not present yet      -> a new group is created
    //   * hash already present      -> the path is appended to that group
    //   * same path already in group-> ignored (no duplicate entries)
    //   * empty hash or empty path  -> ignored
    //
    // Returns true  if the path was newly stored,
    //         false if it was rejected (empty input or already stored).
    // Callers that do not care about the result can simply ignore it:
    //     table.addFile("FAST:ABC123", "C:/Photos/image1.jpg");
    bool addFile(const std::string& hash, const std::string& filePath);

    // Remove everything from the table.
    void clear();

    // ------------------------------------------------------------------
    // Reading  (all of these return COPIES, never references to internals)
    // ------------------------------------------------------------------

    // Only the groups that contain at least two (unique) file paths.
    FileGroups getDuplicateGroups() const;

    // Every group, including groups with a single file.
    FileGroups getAllGroups() const;

    // Number of DISTINCT file-path strings stored in the whole table.
    // (A path that was stored under two different hashes counts once.)
    // Note: this walks the table, so avoid calling it in a very tight loop.
    std::size_t getTotalFiles() const;

    // Number of distinct hash keys (= number of groups).
    std::size_t getUniqueHashes() const;

    // ------------------------------------------------------------------
    // Display
    // ------------------------------------------------------------------

    // Print all duplicate groups to the console (std::cout).
    void printDuplicates() const;

    // Same report, but written to any output stream (a file, a stringstream...).
    void printDuplicates(std::ostream& out) const;

private:
    // KEY: file hash        VALUE: all file paths that have this hash
    std::unordered_map<std::string, std::vector<std::string>> fileTable;

    // Protects fileTable. `mutable` so that const getters can lock it too.
    mutable std::mutex mtx;
};
