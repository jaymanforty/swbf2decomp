#include "Bindings.h"
namespace ModLoader { namespace Gameplay {
namespace {
char authority;
int Mission(lua_State* L) { lua_pushstring(L, Engine::Mission()); return 1; }
int Time(lua_State* L) { return Number(L, Engine::Time()); }
int Online(lua_State* L) { return Bool(L, Engine::Online()); }
int Host(lua_State* L) { return Bool(L, Engine::Host()); }
int Dedicated(lua_State* L) { return Bool(L, Engine::Dedicated()); }
int Over(lua_State* L) { return Bool(L, Engine::Over()); }
int CanEdit(lua_State* L) { return Bool(L, Writable(L)); }
}

bool Writable(lua_State* L)
{
    lua_rawgetp(L, LUA_REGISTRYINDEX, &authority);
    bool authorized = lua_toboolean(L, -1) != 0;
    lua_pop(L, 1);
    return authorized && Engine::Host() && !Engine::Over();
}
int Result(lua_State* L, const char* error)
{
    if (!error) return Bool(L, true);
    lua_pushboolean(L, false);
    lua_pushstring(L, error);
    return 2;
}
void Register(lua_State* L, bool server)
{
    lua_pushboolean(L, server);
    lua_rawsetp(L, LUA_REGISTRYINDEX, &authority);
    const luaL_Reg methods[] = {
        {"GetMission", Mission}, {"GetTime", Time}, {"IsMultiplayer", Online},
        {"IsHost", Host}, {"IsDedicated", Dedicated}, {"IsOver", Over},
        {"CanEdit", CanEdit}, {nullptr, nullptr}
    };
    luaL_newlib(L, methods);
    lua_setglobal(L, "Game");
    RegisterStats(L);
    RegisterTeams(L);
    RegisterEntities(L);
    RegisterWeapons(L);
    RegisterCharacters(L);
}
}}
