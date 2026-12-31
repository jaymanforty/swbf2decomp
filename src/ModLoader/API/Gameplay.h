#pragma once
#include "LuaPlayers.h"
#include <cstdint>

namespace ModLoader { namespace Gameplay {
// A key identifies one specific life, vehicle or world object. Never dereference
// the saved identity. The engine looks the object up again before every use.
enum class Kind { Body, Vehicle, World };
struct Key {
    Kind kind;
    unsigned index;
    unsigned entity;
    uintptr_t identity;
    unsigned revision;
    int player;
    float created;
};
struct CharacterData {
    int player, team, classIndex;
    bool hero;
};
struct Unit {
    const char* type;
    Key key;
    int team;
    float health, maximum, shield, maxShield;
    float position[3], velocity[3];
    int weaponCount, activeWeapon;
};
struct Gun {
    uintptr_t identity;
    unsigned nameHash;
    float heat;
    int rounds, maximum;
    bool unlimited;
};
struct TeamData {
    int side, points, tickets, maximum, active, classes;
};
struct Stats {
    int score, kills, deaths, teamKills, enemyKills, captures, critical, shots, hits, vehicleKills, commandPoints;
};
enum class Edit {
    Health, Maximum, Heal, Shield, MaxShield, Position, Velocity, Kill,
    AddClips, SetAmmo, Score, Team, Class, Respawn, Tickets, Points
};

namespace Engine {
    const char* Mission();
    float Time();
    bool Online();
    bool Host();
    bool Dedicated();
    bool Over();
    int Ping(int player);
    int Count();
    int CharacterIndex(int player);
    unsigned Find(const char* name);
    bool Read(Kind kind, unsigned index, Unit& out);
    bool WeaponAt(const Key& key, int slot, Gun& out);
    bool ReadTeam(int id, TeamData& out);
    bool ReadCharacter(int index, CharacterData& out);
    bool ReadStats(int index, Stats& out);
    const char* Change(const Key& key, Edit edit, float x, float y, float z, int slot);
    const char* ChangeCharacter(int index, Edit edit, int value);
    const char* Kick(int player);
    const char* ChangeTeam(int team, Edit edit, int value);
}
inline bool Same(const Key& a, const Key& b)
{
    return a.kind == b.kind && a.index == b.index && a.entity == b.entity &&
        a.identity == b.identity && a.revision == b.revision &&
        a.player == b.player && a.created == b.created;
}
void Register(lua_State* L, bool server);
void FlushKills();
void ClearKills();
void RegisterTeams(lua_State* L);
void RegisterStats(lua_State* L);
void RegisterCharacters(lua_State* L);
void PushCharacter(lua_State* L, int index);
int CurrentCharacter(lua_State* L);

void RegisterEntities(lua_State* L);
void RegisterWeapons(lua_State* L);
void PushUnit(lua_State* L, Kind kind, int index);
void PushGun(lua_State* L, const Unit& unit, int slot);
int PlayerCharacter(lua_State* L);
int CharacterTeam(lua_State* L);
int CharacterRespawn(lua_State* L);
int CharacterClass(lua_State* L);
int PlayerKick(lua_State* L);
int PlayerPing(lua_State* L);
int PlayerStatsTable(lua_State* L);
int CharacterScore(lua_State* L);
int CharacterKills(lua_State* L);
int CharacterDeaths(lua_State* L);
int SetScore(lua_State* L);
int Result(lua_State* L, const char* error);
bool Writable(lua_State* L);
}}
