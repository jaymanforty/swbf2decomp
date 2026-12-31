#include "ModLoader.h"
#include "API/Gameplay.h"
#include <cstring>
#include "vendor/json.hpp"
extern "C" {
#include "vendor/lua54/lua.h"
#include "vendor/lua54/lauxlib.h"
#include "vendor/lua54/lualib.h"
}
#include <memory>
#include <map>
#include <set>
#include <algorithm>

namespace ModLoader {
namespace {
struct Runtime {
    std::string id;
    lua_State* state = luaL_newstate();
    std::map<std::string, std::vector<int>> handlers;
    bool registering = true;
    ~Runtime() { if (state) lua_close(state); }
};
std::vector<std::unique_ptr<Runtime>> active;

Runtime& Owner(lua_State* L)
{
    return *static_cast<Runtime*>(lua_touserdata(L, lua_upvalueindex(1)));
}

int Info(lua_State* L)
{
    const char* msg = luaL_checkstring(L, 1);
    Log("[" + Owner(L).id + "] " + msg);
    return 0;
}

int On(lua_State* L)
{
    auto& runtime = Owner(L);
    if (!runtime.registering) return luaL_error(L, "Register handlers during startup");
    size_t length;
    const char* name = luaL_checklstring(L, 1, &length);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    if (!length || length > 64 || strlen(name) != length)
        return luaL_error(L, "Invalid event name");
    lua_pushvalue(L, 2);
    int ref = luaL_ref(L, LUA_REGISTRYINDEX);
    runtime.handlers[name].push_back(ref);
    return 0;
}

void Bind(Runtime& r, const char* table, const char* field, lua_CFunction fn)
{
    auto L = r.state;
    lua_newtable(L);
    lua_pushlightuserdata(L, &r);
    lua_pushcclosure(L, fn, 1);
    lua_setfield(L, -2, field);
    lua_setglobal(L, table);
}

void PushConfig(lua_State* L, const nlohmann::json& value, int depth = 0)
{
    if (depth > 32 || !lua_checkstack(L, 4)) throw std::runtime_error("Config too deep");
    if (value.is_object() || value.is_array()) {
        lua_newtable(L);
        int index = 1;
        for (auto it = value.begin(); it != value.end(); ++it) {
            if (value.is_object()) lua_pushlstring(L, it.key().data(), it.key().size());
            else lua_pushinteger(L, index++);
            PushConfig(L, *it, depth + 1);
            lua_rawset(L, -3);
        }
    } else if (value.is_boolean()) lua_pushboolean(L, value.get<bool>());
    else if (value.is_number_integer()) lua_pushinteger(L, value.get<lua_Integer>());
    else if (value.is_number()) lua_pushnumber(L, value.get<double>());
    else if (value.is_string()) {
        const auto& s = value.get_ref<const std::string&>();
        lua_pushlstring(L, s.data(), s.size());
    } else lua_pushnil(L);
}

void Limit(lua_State* L, lua_Debug*)
{
    luaL_error(L, "Instruction limit reached");
}

bool Call(Runtime& r, const char* context, int args)
{
    auto L = r.state;
    bool outer = !lua_gethook(L);
    if (outer) lua_sethook(L, Limit, LUA_MASKCOUNT, 1000000);
    int result = lua_pcall(L, args, 0, 0);
    if (outer) lua_sethook(L, nullptr, 0, 0);
    if (result == LUA_OK) return true;
    auto message = lua_tostring(L, -1);
    Log(r.id + " " + context + " failed: " + (message ? message : "Lua error"));
    lua_pop(L, 1);
    return false;
}

bool Load(Runtime& r, const Module& m, bool server)
{
    r.id = m.id;
    auto L = r.state;
    if (!L) throw std::runtime_error("Unable to allocate Lua state");
    const luaL_Reg libs[] = {{"_G", luaopen_base}, {"string", luaopen_string},
        {"table", luaopen_table}, {"math", luaopen_math}, {"utf8", luaopen_utf8}};
    for (auto& lib : libs) {
        luaL_requiref(L, lib.name, lib.func, 1);
        lua_pop(L, 1);
    }
    for (auto name : {"dofile","loadfile","load","collectgarbage","pcall","xpcall","print","warn"}) {
        lua_pushnil(L);
        lua_setglobal(L, name);
    }
    LuaPlayers::Register(L);
    Gameplay::Register(L, server && m.side != "client");
    Bind(r, "Log", "Info", Info);
    Bind(r, "Events", "On", On);
    PushConfig(L, nlohmann::json::parse(m.config));
    lua_setglobal(L, "Config");
    if (luaL_loadfilex(L, (m.folder + "/" + m.entry).c_str(), "t") != LUA_OK) {
        Log(m.id + " load failed: " + lua_tostring(L, -1));
        return false;
    }
    bool success = Call(r, "startup", 0);
    r.registering = false;
    return success;
}
}

void PushEvent(lua_State*, const char*, std::initializer_list<IntegerField>, const char*, double, const char*);

void Dispatch(const char* event, std::initializer_list<IntegerField> fields,
              const char* numberName, double number, const char* text)
{
    // Engine edits can fire another event. Bound recursion and preserve the outer budget.
    static int depth = 0;
    if (depth >= 4) return;
    ++depth;
    for (auto& r : active) {
        auto found = r->handlers.find(event);
        if (found == r->handlers.end()) continue;
        for (int ref : found->second) {
            auto L = r->state;
            lua_rawgeti(L, LUA_REGISTRYINDEX, ref);
            PushEvent(L, event, fields, numberName, number, text);
            Call(*r, event, 1);
        }
    }
    --depth;
}

void StopRuntime()
{
    Dispatch("RuntimeStop");
    Gameplay::ClearKills();
    active.clear();
}

void StartRuntime(bool server, bool client)
{
    StopRuntime();
    std::set<std::string> loaded;
    for (const auto& m : Modules()) {
        if ((m.side == "server" && !server) || (m.side == "client" && !client)) continue;
        if (!std::all_of(m.dependencies.begin(), m.dependencies.end(),
            [&](const std::string& id) { return loaded.count(id) != 0; })) {
            Log(m.id + " skipped: inactive dependency");
            continue;
        }
        try {
            auto runtime = std::make_unique<Runtime>();
            if (Load(*runtime, m, server)) {
                active.push_back(std::move(runtime));
                loaded.insert(m.id);
                Log("Loaded " + m.id);
            }
        } catch (const std::exception& e) { Log(m.id + " failed: " + e.what()); }
    }
    Dispatch("RuntimeStart");
}
}
