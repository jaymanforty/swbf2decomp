#include "Bindings.h"
namespace ModLoader { namespace Gameplay {
namespace {
const char* const Type = "ModLoader.Team";
int Id(lua_State* L) { return *static_cast<int*>(luaL_checkudata(L, 1, Type)); }
int GetId(lua_State* L) { return Int(L, Id(L)); }
template<int TeamData::*Field> int Get(lua_State* L)
{
    TeamData team;
    return Engine::ReadTeam(Id(L), team) ? Int(L, team.*Field) : Nil(L);
}
template<Edit Action> int Set(lua_State* L)
{
    if (!Writable(L)) return Result(L, "requires an active host");
    int value = Index(L, 2, 32768);
    if (value < 0) return Result(L, "expected 0 through 32767");
    return Result(L, Engine::ChangeTeam(Id(L), Action, value));
}
int ById(lua_State* L)
{
    int id = Index(L, 1, 8);
    TeamData data;
    if (id < 0 || !Engine::ReadTeam(id, data)) return Nil(L);
    PushObject(L, Type, id);
    return 1;
}
int All(lua_State* L)
{
    lua_newtable(L);
    int next = 1;
    for (int i = 0; i < 8; ++i) {
        TeamData data;
        if (!Engine::ReadTeam(i, data)) continue;
        PushObject(L, Type, i);
        lua_rawseti(L, -2, next++);
    }
    return 1;
}
}
void RegisterTeams(lua_State* L)
{
    const luaL_Reg methods[] = {
        {"GetId", GetId}, {"GetSide", Get<&TeamData::side>},
        {"GetScore", Get<&TeamData::points>}, {"SetScore", Set<Edit::Points>},
        {"GetReinforcements", Get<&TeamData::tickets>}, {"SetReinforcements", Set<Edit::Tickets>},
        {"GetMaxReinforcements", Get<&TeamData::maximum>}, {"GetActiveCount", Get<&TeamData::active>},
        {"GetClassCount", Get<&TeamData::classes>}, {nullptr, nullptr}
    };
    Metatable(L, Type, methods);
    const luaL_Reg funcs[] = {{"GetById", ById}, {"GetAll", All}, {nullptr, nullptr}};
    luaL_newlib(L, funcs);
    lua_setglobal(L, "Teams");
}
}}
