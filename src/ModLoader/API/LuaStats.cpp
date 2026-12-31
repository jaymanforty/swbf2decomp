#include "Bindings.h"
namespace ModLoader { namespace Gameplay {
namespace {
bool Read(lua_State* L, Stats& stats)
{
    int index = CurrentCharacter(L);
    return index >= 0 && Engine::ReadStats(index,stats);
}
int Change(lua_State* L, Edit action)
{
    if (!Writable(L)) return Result(L, "requires an active host");
    int id = CurrentCharacter(L);
    CharacterData data;
    if (id < 0 || !Engine::ReadCharacter(id,data) || LuaPlayers::Departing(data.player))
        return Result(L,"character unavailable");
    auto n = action == Edit::Respawn ? 0 : luaL_checkinteger(L, 2);
    if (n < -32768 || n > 32767) return Result(L, "value out of range");
    return Result(L, Engine::ChangeCharacter(id, action, static_cast<int>(n)));
}
}
int CharacterScore(lua_State* L) { Stats s; return Read(L,s) ? Int(L,s.score) : Nil(L); }
int CharacterKills(lua_State* L) { Stats s; return Read(L,s) ? Int(L,s.kills) : Nil(L); }
int CharacterDeaths(lua_State* L) { Stats s; return Read(L,s) ? Int(L,s.deaths) : Nil(L); }
int PlayerPing(lua_State* L)
{
    int id = LuaPlayers::Id(L);
    return id < 0 ? Nil(L) : Int(L, Engine::Ping(id));
}
int SetScore(lua_State* L) { return Change(L, Edit::Score); }
int CharacterTeam(lua_State* L) { return Change(L, Edit::Team); }
int CharacterClass(lua_State* L) { return Change(L, Edit::Class); }
int PlayerKick(lua_State* L)
{
    int id = LuaPlayers::Id(L);
    if (!Writable(L) || id < 0 || LuaPlayers::Departing(id)) return Result(L,"player unavailable or not host");
    return Result(L,Engine::Kick(id));
}
int CharacterRespawn(lua_State* L) { return Change(L, Edit::Respawn); }
int PlayerStatsTable(lua_State* L)
{
    Stats s;
    if (!Read(L, s)) return Nil(L);
    lua_newtable(L);
    auto field = [L](const char* key, int n) { lua_pushinteger(L, n); lua_setfield(L, -2, key); };
    field("score", s.score);
    field("kills", s.kills);
    field("deaths", s.deaths);
    field("teamKills", s.teamKills);
    field("enemyKills", s.enemyKills);
    field("captures", s.captures);
    field("criticalShots", s.critical);
    field("shots", s.shots);
    field("hits", s.hits);
    field("vehicleKills", s.vehicleKills);
    field("commandPostPoints", s.commandPoints);
    lua_pushnumber(L, s.shots ? 100.0 * s.hits / s.shots : 0);
    lua_setfield(L, -2, "accuracy");
    return 1;
}
void RegisterStats(lua_State* L)
{
    lua_newtable(L);
    lua_pushcfunction(L, PlayerStatsTable);
    lua_setfield(L, -2, "Get");
    lua_setglobal(L, "Stats");
}
}}
