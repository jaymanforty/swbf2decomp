#include "ModLoader.h"
#include "vendor/json.hpp"
#include <fstream>
#include <windows.h>
using nlohmann::json;

static json ReadObject(const std::string& path)
{
    DWORD attrs = GetFileAttributesA(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
        throw std::runtime_error("Missing or invalid file " + path);
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file || file.tellg() > 65536) throw std::runtime_error("Unreadable or oversized " + path);
    file.seekg(0);
    json value = json::parse(file);
    if (!value.is_object()) throw std::runtime_error("Expected JSON object in " + path);
    return value;
}

static bool ValidId(const std::string& id)
{
    return !id.empty() && id.size() <= 64 &&
        id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") == std::string::npos;
}

ModLoader::Module ModLoader::ReadManifest(const std::string& folder)
{
    auto j = ReadObject(folder + "/mod.json");
    Module m;
    if (!j.value("enabled", true)) return m;
    m.folder = folder;
    m.id = j.at("id").get<std::string>();
    if (!ValidId(m.id) || j.at("apiVersion") != 1)
        throw std::runtime_error("Invalid id or unsupported apiVersion");
    m.side = j.value("side", std::string("both"));
    if (m.side != "server" && m.side != "client" && m.side != "both")
        throw std::runtime_error("Invalid side");
    m.entry = j.at("entry").get<std::string>();
    if (m.entry.size() <= 4 || m.entry.substr(m.entry.size()-4) != ".lua" ||
        m.entry.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.") != std::string::npos)
        throw std::runtime_error("Expected a local .lua filename");
    DWORD attrs = GetFileAttributesA((folder + "/" + m.entry).c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
        throw std::runtime_error("Missing or invalid entry script");
    m.dependencies = j.value("dependencies", std::vector<std::string>());
    for (const auto& dep : m.dependencies)
        if (!ValidId(dep)) throw std::runtime_error("Invalid dependency");
    auto config = folder + "/config.json";
    m.config = GetFileAttributesA(config.c_str()) == INVALID_FILE_ATTRIBUTES && GetLastError() == ERROR_FILE_NOT_FOUND
        ? "{}" : ReadObject(config).dump();
    return m;
}
