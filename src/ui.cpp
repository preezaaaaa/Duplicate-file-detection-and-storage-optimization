#ifdef _WIN32
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#endif

#include "httplib.h"

#ifdef _WIN32
#include <shobjidl.h>
#endif

#include "ui.hpp"
#include "duplicate_finder.hpp"
#include "file_operations.hpp"
#include "file_scanner.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

struct UIDuplicateGroup {
    std::string hash;
    std::uintmax_t size = 0;
    std::vector<std::string> files;
};

std::mutex g_mutex;
std::string g_selectedDir;
ThreadSafeHashTable g_hashTable;
std::vector<UIDuplicateGroup> g_groups;
std::size_t g_totalFiles = 0;

std::string escapeJson(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16);
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '"') out += "\\\"";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out;
}

bool isInsideQuarantine(const fs::path& p) {
    for (const auto& part : p) {
        if (part == "quarantine") return true;
    }
    return false;
}

std::string selectFolderDialog() {
#ifdef _WIN32
    std::string selectedPath;
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (SUCCEEDED(hr)) {
        IFileOpenDialog* pFileOpen = nullptr;
        hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL,
                              IID_IFileOpenDialog, reinterpret_cast<void**>(&pFileOpen));
        if (SUCCEEDED(hr)) {
            DWORD dwOptions = 0;
            if (SUCCEEDED(pFileOpen->GetOptions(&dwOptions))) {
                pFileOpen->SetOptions(dwOptions | FOS_PICKFOLDERS | FOS_PATHMUSTEXIST);
            }
            pFileOpen->SetTitle(L"Select Folder to Scan for Duplicates");

            HWND hwndOwner = CreateWindowExW(WS_EX_TOPMOST, L"STATIC", L"", 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL);
            HRESULT showHr = pFileOpen->Show(hwndOwner);
            DestroyWindow(hwndOwner);

            if (SUCCEEDED(showHr)) {
                IShellItem* pItem = nullptr;
                if (SUCCEEDED(pFileOpen->GetResult(&pItem))) {
                    PWSTR pszFilePath = nullptr;
                    if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszFilePath))) {
                        int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, pszFilePath, -1, NULL, 0, NULL, NULL);
                        if (sizeNeeded > 1) {
                            selectedPath.resize(sizeNeeded - 1);
                            WideCharToMultiByte(CP_UTF8, 0, pszFilePath, -1, &selectedPath[0], sizeNeeded, NULL, NULL);
                        }
                        CoTaskMemFree(pszFilePath);
                    }
                    pItem->Release();
                }
            }
            pFileOpen->Release();
        }
        CoUninitialize();
    }
    return selectedPath;
#elif defined(__APPLE__)
    const char* cmd = "osascript -e 'POSIX path of (choose folder with prompt \"Select Folder to Scan for Duplicates\")' 2>/dev/null";
    FILE* pipe = popen(cmd, "r");
    if (!pipe) return "";
    char buffer[1024];
    std::string result;
    while (fgets(buffer, sizeof(buffer), pipe)) result += buffer;
    pclose(pipe);
    while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
    return result;
#else
    const char* cmd = "zenity --file-selection --directory --title=\"Select Folder to Scan for Duplicates\" 2>/dev/null || kdialog --getexistingdirectory 2>/dev/null";
    FILE* pipe = popen(cmd, "r");
    if (!pipe) return "";
    char buffer[1024];
    std::string result;
    while (fgets(buffer, sizeof(buffer), pipe)) result += buffer;
    pclose(pipe);
    while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) result.pop_back();
    return result;
#endif
}

} // namespace

void launchWebUI(int port) {
    httplib::Server svr;

    svr.Get("/", [](const httplib::Request&, httplib::Response& res) {
        std::ifstream f("web/index.html");
        if (!f) {
            res.status = 404;
            res.set_content("Could not find web/index.html. Run from the project root folder.", "text/plain");
            return;
        }
        std::ostringstream ss;
        ss << f.rdbuf();
        res.set_content(ss.str(), "text/html");
    });

    svr.Get("/api/select-folder", [](const httplib::Request&, httplib::Response& res) {
        std::string chosen = selectFolderDialog();
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            if (!chosen.empty()) g_selectedDir = chosen;
        }
        res.set_content("{\"path\":\"" + escapeJson(chosen) + "\"}", "application/json");
    });

    svr.Post("/api/scan", [](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (req.has_param("path") && !req.get_param_value("path").empty()) {
            g_selectedDir = req.get_param_value("path");
        }
        if (g_selectedDir.empty() || !fs::exists(g_selectedDir) || !fs::is_directory(g_selectedDir)) {
            res.status = 400;
            res.set_content("{\"error\":\"Invalid folder path.\"}", "application/json");
            return;
        }

        g_hashTable.clear();
        g_groups.clear();
        g_totalFiles = 0;

        // 1. Scan directory using Person 1's module
        std::vector<std::string> allFiles = scanDirectory(g_selectedDir);

        // 2. Group by file size first using Person 3's getFileSize() to skip unique sizes
        std::map<std::uintmax_t, std::vector<std::string>> bySize;
        std::error_code ec;
        for (const auto& filePath : allFiles) {
            fs::path p(filePath);
            if (isInsideQuarantine(p) || fs::is_symlink(p, ec)) continue;
            ++g_totalFiles;
            std::uintmax_t sz = getFileSize(filePath);
            bySize[sz].push_back(filePath);
        }

        // 3. Deep-hash size collisions using Person 4's SHA-256 & store in Person 2's HashTable
        for (const auto& [size, paths] : bySize) {
            if (paths.size() < 2) continue;
            for (const auto& path : paths) {
                std::string hash = calculateDeepHash(fs::path(path));
                if (!hash.empty()) {
                    g_hashTable.addFile(hash, path);
                }
            }
        }

        // 4. Retrieve duplicate groups from Person 2's HashTable
        auto dupMap = g_hashTable.getDuplicateGroups();
        std::size_t totalDuplicates = 0;
        std::uintmax_t reclaimable = 0;

        for (auto& [hash, paths] : dupMap) {
            if (paths.size() < 2) continue;
            UIDuplicateGroup grp;
            grp.hash = hash;
            grp.size = getFileSize(paths[0]);
            grp.files = std::move(paths);

            totalDuplicates += (grp.files.size() - 1);
            reclaimable += grp.size * (grp.files.size() - 1);
            g_groups.push_back(std::move(grp));
        }

        std::ostringstream json;
        json << "{\"totalFiles\":" << g_totalFiles
             << ",\"totalDuplicates\":" << totalDuplicates
             << ",\"reclaimableBytes\":" << reclaimable
             << ",\"groups\":[";
        for (std::size_t i = 0; i < g_groups.size(); ++i) {
            if (i > 0) json << ",";
            json << "{\"hash\":\"" << escapeJson(g_groups[i].hash) << "\","
                 << "\"size\":" << g_groups[i].size << ",\"files\":[";
            for (std::size_t j = 0; j < g_groups[i].files.size(); ++j) {
                if (j > 0) json << ",";
                json << "\"" << escapeJson(g_groups[i].files[j]) << "\"";
            }
            json << "]}";
        }
        json << "]}";
        res.set_content(json.str(), "application/json");
    });

    svr.Post("/api/action", [](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(g_mutex);
        std::string type = req.get_param_value("type");
        std::string groupParam = req.get_param_value("group");

        std::size_t startIdx = 0;
        std::size_t endIdx = g_groups.size();
        if (!groupParam.empty()) {
            try {
                std::size_t idx = std::stoul(groupParam);
                if (idx < g_groups.size()) {
                    startIdx = idx;
                    endIdx = idx + 1;
                }
            } catch (...) {}
        }

        std::string msg;
        std::error_code ec;

        if (type == "delete") {
            std::size_t count = 0;
            for (std::size_t gIdx = startIdx; gIdx < endIdx; ++gIdx) {
                const auto& g = g_groups[gIdx];
                for (std::size_t i = 1; i < g.files.size(); ++i) {
                    std::string err;
                    if (deleteFile(fs::path(g.files[i]), err)) ++count;
                }
            }
            msg = "Deleted " + std::to_string(count) + " duplicate file(s).";
        } else if (type == "quarantine") {
            fs::path qDir = fs::path(g_selectedDir) / "quarantine";
            fs::create_directories(qDir, ec);
            std::size_t count = 0;
            for (std::size_t gIdx = startIdx; gIdx < endIdx; ++gIdx) {
                const auto& g = g_groups[gIdx];
                for (std::size_t i = 1; i < g.files.size(); ++i) {
                    fs::path src(g.files[i]);
                    fs::path dst = qDir / src.filename();
                    int suffix = 1;
                    while (fs::exists(dst, ec)) {
                        dst = qDir / (src.stem().string() + "_" + std::to_string(suffix++) + src.extension().string());
                    }
                    if (moveFile(src.string(), dst.string())) ++count;
                }
            }
            msg = "Moved " + std::to_string(count) + " duplicate file(s) to quarantine.";
        } else if (type == "symlink") {
            std::size_t count = 0;
            std::size_t failed = 0;
            for (std::size_t gIdx = startIdx; gIdx < endIdx; ++gIdx) {
                const auto& g = g_groups[gIdx];
                fs::path orig(g.files[0]);
                for (std::size_t i = 1; i < g.files.size(); ++i) {
                    fs::path dup(g.files[i]);
                    std::string err;
                    if (deleteFile(dup, err) && createSymlink(orig, dup, err)) ++count;
                    else ++failed;
                }
            }
            msg = "Created " + std::to_string(count) + " symlink(s).";
            if (failed > 0) msg += " (" + std::to_string(failed) + " failed—Windows requires Developer Mode or Admin for symlinks.)";
        } else if (type == "export") {
            std::ofstream out("duplicate_report.txt");
            out << "Duplicate File Detection Report\nFolder: " << g_selectedDir << "\n\n";
            g_hashTable.printDuplicates(out);
            msg = "Report exported to duplicate_report.txt!";
        }

        res.set_content("{\"message\":\"" + escapeJson(msg) + "\"}", "application/json");
    });

    std::string url = "http://localhost:" + std::to_string(port);
    std::cout << "===========================================\n";
    std::cout << " Web UI running at: " << url << "\n";
    std::cout << " Press Ctrl+C here to stop the server.\n";
    std::cout << "===========================================\n";

#ifdef _WIN32
    std::system(("start " + url).c_str());
#elif defined(__APPLE__)
    std::system(("open " + url).c_str());
#else
    std::system(("xdg-open " + url + " >/dev/null 2>&1 &").c_str());
#endif
    svr.listen("127.0.0.1", port);
}