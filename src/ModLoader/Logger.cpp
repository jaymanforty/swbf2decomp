#include "ModLoader.h"
#include <windows.h>
#include <fstream>
void ModLoader::Log(const std::string& message)
{
    const std::string line = "[ModLoader] " + message + "\n";
    OutputDebugStringA(line.c_str());
    std::ofstream("Logs/ModLoader.log", std::ios::app) << line;
}
