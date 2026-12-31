#include "Bindings.h"
namespace ModLoader { namespace Gameplay {
namespace {
// A character is a roster slot, separate from the body it owns this life.
struct Slot { int index, player; unsigned generation; };
char cache;
Slot* Check(lua_State* L)
{
    return static_cast<Slot*>(luaL_checkudata(L,1,CharacterType));
}
bool Read(Slot* slot, CharacterData& data)
{
    return Engine::ReadCharacter(slot->index,data) && data.player == slot->player &&
           slot->generation == LuaPlayers::Generation(slot->player);
}
int Valid(lua_State* L) { CharacterData c; return Bool(L,Read(Check(L),c)); }
int Id(lua_State* L) { return Int(L,Check(L)->index); }
int PlayerId(lua_State* L) { CharacterData c; return Read(Check(L),c) ? Int(L,c.player) : Nil(L); }
int Team(lua_State* L) { CharacterData c; return Read(Check(L),c) ? Int(L,c.team) : Nil(L); }
int AI(lua_State* L) { CharacterData c; return Bool(L,Read(Check(L),c) && c.player < 0); }
int Hero(lua_State* L) { CharacterData c; return Bool(L,Read(Check(L),c) && c.hero); }
int Class(lua_State* L) { CharacterData c; return Read(Check(L),c) ? Int(L,c.classIndex) : Nil(L); }
int Player(lua_State* L)
{
    CharacterData c;
    if (!Read(Check(L),c)) return Nil(L);
    LuaPlayers::Push(L,c.player);
    return 1;
}
int Body(lua_State* L) { PushUnit(L,Kind::Body,CurrentCharacter(L)); return 1; }
int Alive(lua_State* L)
{
    int index = CurrentCharacter(L);
    Unit u;
    return Bool(L,index >= 0 && Engine::Read(Kind::Body,index,u));
}
int Vehicle(lua_State* L) { PushUnit(L,Kind::Vehicle,CurrentCharacter(L)); return 1; }
int All(lua_State* L)
{
    lua_newtable(L);
    int next = 1;
    for (int i = 0; i < Engine::Count(); ++i) {
        PushCharacter(L,i);
        if (lua_isnil(L,-1)) lua_pop(L,1);
        else lua_rawseti(L,-2,next++);
    }
    return 1;
}
int ByIndex(lua_State* L)
{
    PushCharacter(L,Index(L,1,Engine::Count()));
    return 1;
}

}

int CurrentCharacter(lua_State* L)
{
    auto slot = Check(L);
    CharacterData c;
    return Read(slot,c) ? slot->index : -1;
}
void PushCharacter(lua_State* L, int index)
{
    CharacterData c;
    if (index < 0 || !Engine::ReadCharacter(index,c)) { lua_pushnil(L); return; }
    lua_rawgetp(L,LUA_REGISTRYINDEX,&cache);
    lua_rawgeti(L,-1,index);
    auto cached = static_cast<Slot*>(lua_touserdata(L,-1));
    if (!cached || cached->player != c.player || cached->generation != LuaPlayers::Generation(c.player)) {
        lua_pop(L,1);
        PushObject(L,CharacterType,Slot{index,c.player,LuaPlayers::Generation(c.player)});
        lua_pushvalue(L,-1);
        lua_rawseti(L,-3,index);
    }
    lua_remove(L,-2);
}
int PlayerCharacter(lua_State* L)
{
    int id = LuaPlayers::Id(L);
    if (id < 0) return Nil(L);
    PushCharacter(L,Engine::CharacterIndex(id));
    return 1;
}
void RegisterCharacters(lua_State* L)
{
    lua_newtable(L);
    lua_rawsetp(L,LUA_REGISTRYINDEX,&cache);
    const luaL_Reg methods[] = {
        {"GetIndex",Id},{"IsValid",Valid},{"GetPlayerId",PlayerId},{"GetPlayer",Player},
        {"IsAI",AI},{"IsHero",Hero},{"GetClass",Class},{"GetTeam",Team},{"IsAlive",Alive},
        {"GetUnit",Body},{"GetVehicle",Vehicle},{"GetPlayerStats",PlayerStatsTable},
        {"GetKills",CharacterKills},{"GetDeaths",CharacterDeaths},{"GetScore",CharacterScore},{"SetScore",SetScore},
        {"SetTeam",CharacterTeam},{"SetClass",CharacterClass},{"Respawn",CharacterRespawn},{nullptr,nullptr}
    };
    Metatable(L,CharacterType,methods);
    const luaL_Reg funcs[] = {{"GetAll",All},{"GetByIndex",ByIndex},{nullptr,nullptr}};
    luaL_newlib(L,funcs);
    lua_setglobal(L,"Characters");
}
}}
