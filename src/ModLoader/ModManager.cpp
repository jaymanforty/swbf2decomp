#include "ModLoader.h"
#include <windows.h>
#include <map>
#include <set>
#include <algorithm>

std::vector<ModLoader::Module> ModLoader::Discover()
{
    std::vector<std::string> folders;
    WIN32_FIND_DATAA f;
    HANDLE h = FindFirstFileA("Mods/*", &f);
    if (h == INVALID_HANDLE_VALUE) {
        Log("Cannot enumerate Mods");
        return {};
    }
    do {
        std::string name(f.cFileName);
        if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
            !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && name != "." && name != "..")
            folders.push_back("Mods/" + name);
    } while (FindNextFileA(h, &f));
    FindClose(h);
    std::sort(folders.begin(), folders.end());
    std::map<std::string, Module> pending;
    for (const auto& folder : folders) {
        try {
            auto m = ReadManifest(folder);
            if (m.id.empty()) Log(folder + " disabled");
            else if (!pending.emplace(m.id, m).second) Log(folder + " duplicate id " + m.id);
        } catch (const std::exception& e) {
            Log(folder + " skipped: " + e.what());
        }
    }
    std::set<std::string> ready;
    std::vector<Module> ordered;
    while (!pending.empty()) {
        auto before = pending.size();
        for (auto it = pending.begin(); it != pending.end();) {
            const auto& m = it->second;
            if (std::all_of(m.dependencies.begin(), m.dependencies.end(),
                [&](const std::string& id){ return ready.count(id) != 0; })) {
                ready.insert(m.id);
                ordered.push_back(m);
                Log("Registered " + m.id + " (" + m.side + ")");
                it = pending.erase(it);
            } else ++it;
        }
        if (before == pending.size()) break;
    }
    for (const auto& pair : pending) Log(pair.first + " skipped: missing or cyclic dependency");
    return ordered;
}
