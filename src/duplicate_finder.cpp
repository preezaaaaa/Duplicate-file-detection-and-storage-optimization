// ============================================================================
//  HashTable.cpp
//  C++ Duplicate File Detector  -  Person 2 : Data Architect
//
//  Implementation of ThreadSafeHashTable.
//
//  LOCKING RULES USED IN THIS FILE
//    1. Every function that touches `fileTable` first creates a
//       std::lock_guard<std::mutex>. The lock is released automatically when
//       the function ends (even if an exception is thrown).
//    2. Inside a locked region we only do quick in-memory work. Slow work
//       (console output, string formatting, sorting) is done AFTER the lock
//       has been released, on a private copy of the data.
//    3. No function ever calls another locking function of the same object
//       while it already holds the lock (std::mutex is not recursive, so that
//       would deadlock). printDuplicates() is safe because it takes its
//       snapshot first and has released the lock before it prints anything.
// ============================================================================

#include "duplicate_finder.hpp"

#include <algorithm>      // std::find, std::sort
#include <iostream>       // std::cout
#include <sstream>        // std::ostringstream
#include <string_view>    // std::string_view
#include <unordered_set>  // std::unordered_set

// ----------------------------------------------------------------------------
//  addFile
// ----------------------------------------------------------------------------
bool ThreadSafeHashTable::addFile(const std::string& hash, const std::string& filePath)
{
    // 1) Validate BEFORE locking, so bad input never blocks other threads.
    if (hash.empty() || filePath.empty())
    {
        return false;
    }

    // 2) Lock. From here until the end of the function only one thread at a
    //    time can be inside this block.
    std::lock_guard<std::mutex> lock(mtx);

    auto groupIterator = fileTable.find(hash);

    // 3a) New hash -> create a brand-new group that holds this one path.
    if (groupIterator == fileTable.end())
    {
        fileTable.emplace(hash, std::vector<std::string>{filePath});
        return true;
    }

    // 3b) Known hash -> append the path, unless it is already in the group.
    std::vector<std::string>& paths = groupIterator->second;
    if (std::find(paths.begin(), paths.end(), filePath) != paths.end())
    {
        return false; // same file reported twice under the same hash
    }

    paths.push_back(filePath);
    return true;
} // <- lock_guard destructor unlocks the mutex here

// ----------------------------------------------------------------------------
//  getDuplicateGroups
// ----------------------------------------------------------------------------
ThreadSafeHashTable::FileGroups ThreadSafeHashTable::getDuplicateGroups() const
{
    FileGroups duplicates;

    std::lock_guard<std::mutex> lock(mtx);

    // Copy only the groups with 2+ paths (paths inside a group are already
    // unique because addFile() refuses repeats).
    for (const auto& entry : fileTable)
    {
        if (entry.second.size() >= 2)
        {
            duplicates.insert(entry); // copies the key and the vector
        }
    }

    return duplicates; // a copy - the caller never sees our internal data
}

// ----------------------------------------------------------------------------
//  getAllGroups
// ----------------------------------------------------------------------------
ThreadSafeHashTable::FileGroups ThreadSafeHashTable::getAllGroups() const
{
    std::lock_guard<std::mutex> lock(mtx);
    return fileTable; // the copy is made while the lock is still held
}

// ----------------------------------------------------------------------------
//  getTotalFiles
// ----------------------------------------------------------------------------
std::size_t ThreadSafeHashTable::getTotalFiles() const
{
    std::lock_guard<std::mutex> lock(mtx);

    // string_view = a cheap "window" onto the existing strings (no copying).
    // It is safe here because the strings cannot change while we hold the lock.
    std::unordered_set<std::string_view> distinctPaths;

    for (const auto& entry : fileTable)
    {
        for (const std::string& path : entry.second)
        {
            distinctPaths.insert(path);
        }
    }

    return distinctPaths.size();
}

// ----------------------------------------------------------------------------
//  getUniqueHashes
// ----------------------------------------------------------------------------
std::size_t ThreadSafeHashTable::getUniqueHashes() const
{
    std::lock_guard<std::mutex> lock(mtx);
    return fileTable.size();
}

// ----------------------------------------------------------------------------
//  clear
// ----------------------------------------------------------------------------
void ThreadSafeHashTable::clear()
{
    std::lock_guard<std::mutex> lock(mtx);
    fileTable.clear();
}

// ----------------------------------------------------------------------------
//  printDuplicates
// ----------------------------------------------------------------------------
void ThreadSafeHashTable::printDuplicates() const
{
    printDuplicates(std::cout);
}

void ThreadSafeHashTable::printDuplicates(std::ostream& out) const
{
    // Step 1: take a snapshot. The mutex is locked only inside this call and
    //         is already released when it returns.
    const FileGroups duplicates = getDuplicateGroups();

    // Step 2: sort the hash keys so the report is in the same order every
    //         time (unordered_map has no defined order).
    std::vector<std::string> sortedHashes;
    sortedHashes.reserve(duplicates.size());
    for (const auto& entry : duplicates)
    {
        sortedHashes.push_back(entry.first);
    }
    std::sort(sortedHashes.begin(), sortedHashes.end());

    // Step 3: build the whole report in memory ...
    std::ostringstream report;
    report << "========== DUPLICATE FILES ==========\n\n";

    if (sortedHashes.empty())
    {
        report << "No duplicate files found.\n\n";
    }

    for (const std::string& hash : sortedHashes)
    {
        const std::vector<std::string>& paths = duplicates.at(hash);

        report << "Hash: " << hash << "\n\n";
        for (std::size_t i = 0; i < paths.size(); ++i)
        {
            report << "File " << (i + 1) << ": " << paths[i] << "\n";
        }
        report << "\n";
    }

    report << "=====================================\n";

    // Step 4: ... and write it in ONE go, so output from other threads is
    //         much less likely to be interleaved with ours.
    out << report.str();
}
