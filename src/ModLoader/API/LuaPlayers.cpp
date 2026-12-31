#include "Gameplay.h"
extern "C" {
#include "../vendor/lua54/lua.h"
#include "../vendor/lua54/lauxlib.h"
}
#include <new>

namespace ModLoader {
namespace LuaPlayers {
namespace {
constexpr int SlotCount = 64; // NetGame uses a 64-bit playing mask.
constexpr const char* PlayerType = "ModLoader.Player";
struct Handle {
    int id;
    unsigned int generation;
};
unsigned int generations[SlotCount] = {};
bool leaving[SlotCount] = {};
char cacheKey;

bool Available(int id)
{
    return leaving[id] || Engine::Playing(id);
}

Handle* Check(lua_State* L)
{
    return static_cast<Handle*>(luaL_checkudata(L, 1, PlayerType));
}

bool Valid(const Handle& player)
{
    return player.generation == generations[player.id] && Available(player.id);
}

int GetId(lua_State* L)
{
    lua_pushinteger(L, Check(L)->id);
    return 1;
}

int IsValid(lua_State* L)
{
    lua_pushboolean(L, Valid(*Check(L)));
    return 1;
}

// Resolve live values on every call. A player can die, respawn, or change teams.
int GetName(lua_State* L)
{
    auto& p = *Check(L);
    lua_pushstring(L, Valid(p) ? Engine::Name(p.id) : nullptr);
    return 1;
}

int IsSpectator(lua_State* L)
{
    auto& p = *Check(L);
    lua_pushboolean(L, Valid(p) && Engine::Spectator(p.id));
    return 1;
}

int GetById(lua_State* L)
{
    Push(L, luaL_checkinteger(L, 1));
    return 1;
}

int GetAll(lua_State* L)
{
    lua_newtable(L);
    int index = 1;
    for (int id = 0; id < SlotCount; ++id) {
        if (leaving[id] || !Engine::Playing(id)) continue;
        Push(L, id);
        lua_rawseti(L, -2, index++);
    }
    return 1;
}
}

// NetGame has already updated the mask, but still owns the departing player's data.
void BeginLeave(unsigned int id)
{
    if (id < SlotCount) leaving[id] = true;
}

void EndLeave(unsigned int id)
{
    if (id >= SlotCount) return;
    leaving[id] = false;
    ++generations[id];
}

// Push one userdata or nil. Reuse the same Lua object for a slot until disconnect.
void Push(lua_State* L, long long slot)
{
    if (slot < 0 || slot >= SlotCount || !Available(static_cast<int>(slot))) {
        lua_pushnil(L);
        return;
    }
    int id = static_cast<int>(slot);
    lua_rawgetp(L, LUA_REGISTRYINDEX, &cacheKey);
    lua_rawgeti(L, -1, id);
    auto* cached = static_cast<Handle*>(lua_touserdata(L, -1));
    if (!cached || cached->generation != generations[id]) {
        lua_pop(L, 1);
        void* storage = lua_newuserdatauv(L, sizeof(Handle), 0);
        new (storage) Handle{id, generations[id]};
        luaL_setmetatable(L, PlayerType);
        lua_pushvalue(L, -1);
        lua_rawseti(L, -3, id);
    }
    lua_remove(L, -2); // Remove the cache table, leaving the player on top.
}

int Id(lua_State* L)
{
    auto& player = *Check(L);
    return Valid(player) ? player.id : -1;
}

unsigned Generation(int id) { return id >= 0 && id < SlotCount ? generations[id] : 0; }

bool Departing(int id) { return id >= 0 && id < SlotCount && leaving[id]; }

void Register(lua_State* L)
{
    const luaL_Reg methods[] = {
        {"GetId", GetId}, {"IsValid", IsValid}, {"GetName", GetName},
        {"IsSpectator", IsSpectator}, {"GetCharacter", Gameplay::PlayerCharacter},
        {"GetPing", Gameplay::PlayerPing}, {"Kick", Gameplay::PlayerKick},
        {nullptr, nullptr}
    };
    luaL_newmetatable(L, PlayerType);
    luaL_newlib(L, methods);
    lua_setfield(L, -2, "__index");
    lua_pushliteral(L, "Player");
    lua_setfield(L, -2, "__metatable");
    lua_pop(L, 1);

    lua_newtable(L);
    lua_rawsetp(L, LUA_REGISTRYINDEX, &cacheKey);

    const luaL_Reg functions[] = {
        {"GetById", GetById}, {"GetAll", GetAll}, {nullptr, nullptr}
    };
    luaL_newlib(L, functions);
    lua_setglobal(L, "Players");
}
}
}
