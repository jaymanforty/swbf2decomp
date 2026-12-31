#pragma once
#include "Gameplay.h"
extern "C" {
#include "../vendor/lua54/lua.h"
#include "../vendor/lua54/lauxlib.h"
}
#include <cmath>
#include <new>

namespace ModLoader { namespace Gameplay {
inline int Nil(lua_State* L) { lua_pushnil(L); return 1; }
inline int Int(lua_State* L, lua_Integer n) { lua_pushinteger(L, n); return 1; }
inline int Number(lua_State* L, double n) { lua_pushnumber(L, n); return 1; }
inline int Bool(lua_State* L, bool b) { lua_pushboolean(L, b); return 1; }
inline int Vector(lua_State* L, const float v[3])
{
    for (int i = 0; i < 3; ++i) lua_pushnumber(L, v[i]);
    return 3;
}
inline int Index(lua_State* L, int arg, int limit)
{
    auto i = luaL_checkinteger(L, arg);
    return i >= 0 && i < limit ? static_cast<int>(i) : -1;
}
inline void Metatable(lua_State* L, const char* type, const luaL_Reg* methods)
{
    luaL_newmetatable(L, type);
    lua_newtable(L);
    luaL_setfuncs(L, methods, 0);
    lua_setfield(L, -2, "__index");
    lua_pushstring(L, type);
    lua_setfield(L, -2, "__metatable");
    lua_pop(L, 1);
}
template<class T> void PushObject(lua_State* L, const char* type, T value)
{
    new (lua_newuserdatauv(L, sizeof(T), 0)) T(value);
    luaL_setmetatable(L, type);
}
inline bool Resolve(const Key& key, Unit& now)
{
    return Engine::Read(key.kind, key.index, now) && Same(key, now.key);
}
constexpr const char* CharacterType = "ModLoader.Character";
constexpr const char* EntityType = "ModLoader.Entity";
inline bool Current(lua_State* L, Unit& out)
{
    auto key = static_cast<Key*>(luaL_checkudata(L, 1, EntityType));
    return Resolve(*key, out);
}
}}
