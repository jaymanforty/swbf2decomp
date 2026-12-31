#include "ModLoader.h"
#include <windows.h>
#include <fstream>
namespace ModLoader {
static std::vector<Module> modules;
const std::vector<Module>& Modules() { return modules; }

void Initialize()
{
    try {
        CreateDirectoryA("Logs", nullptr);
        CreateDirectoryA("Mods", nullptr);
        CreateDirectoryA("ModData", nullptr);
        Log("Starting discovery (API 1)");
        modules = Discover();
        Log(std::to_string(modules.size()) + " ready for Lua runtime");
    } catch (const std::exception& e) {
        Log(std::string("Discovery failed: ") + e.what());
    }
}
}
