#include "Bindings.h"
namespace ModLoader { namespace Gameplay {
namespace {
Key pending[128];
int pendingCount = 0;
int Find(lua_State* L)
{
    unsigned id = Engine::Find(luaL_checkstring(L,1));
    Unit u;
    if (!id || !Engine::Read(Kind::World,id,u)) return Nil(L);
    PushObject(L, EntityType, u.key);
    return 1;
}
int ById(lua_State* L)
{
    auto id = luaL_checkinteger(L,1);
    Unit u;
    if (id <= 0 || id > 0xffffffffLL || !Engine::Read(Kind::World,static_cast<unsigned>(id),u)) return Nil(L);
    PushObject(L, EntityType, u.key);
    return 1;
}
int Id(lua_State* L)
{
    Unit u;
    if (!Current(L,u)) return Nil(L);
    return Int(L, u.key.entity);
}
int Type(lua_State* L)
{
    Unit u;
    if (!Current(L,u)) return Nil(L);
    lua_pushstring(L,u.type);
    return 1;
}
int Owner(lua_State* L)
{
    Unit u;
    if (!Current(L,u) || u.key.kind != Kind::Body) return Nil(L);
    PushCharacter(L,u.key.index);
    return 1;
}
int Valid(lua_State* L) { Unit u; return Bool(L, Current(L,u)); }
int Alive(lua_State* L) { Unit u; return Bool(L, Current(L,u) && u.health > 0); }
int Team(lua_State* L) { Unit u; return Current(L,u) ? Int(L,u.team) : Nil(L); }
int Position(lua_State* L) { Unit u; return Current(L,u) ? Vector(L,u.position) : Nil(L); }
int Velocity(lua_State* L) { Unit u; return Current(L,u) ? Vector(L,u.velocity) : Nil(L); }
template<float Unit::*Field> int Value(lua_State* L)
{
    Unit u;
    return Current(L,u) ? Number(L,u.*Field) : Nil(L);
}
template<Edit Action> int Set(lua_State* L)
{
    if (!Writable(L)) return Result(L, "requires an active host");
    Unit u;
    if (!Current(L,u)) return Result(L, "expired object");
    if (Action == Edit::Kill) {
        if (pendingCount == 128) return Result(L, "kill queue full");
        pending[pendingCount++] = u.key;
        return Bool(L,true);
    }
    float args[3] = {};
    int count = (Action == Edit::Position || Action == Edit::Velocity) ? 3 : 1;
    for (int i = 0; i < count; ++i) {
        double value = luaL_checknumber(L,i+2);
        if (!std::isfinite(value) || std::abs(value) > 1000000) return Result(L,"value out of range");
        args[i] = static_cast<float>(value);
    }
    return Result(L, Engine::Change(u.key,Action,args[0],args[1],args[2],-1));
}
int WeaponCount(lua_State* L) { Unit u; return Current(L,u) ? Int(L,u.weaponCount) : Nil(L); }
int Weapon(lua_State* L)
{
    Unit u;
    if (!Current(L,u)) return Nil(L);
    int slot = lua_isnoneornil(L,2) ? u.activeWeapon : Index(L,2,u.weaponCount);
    PushGun(L,u,slot);
    return 1;
}
}
// Finish the current engine callback before removing any soldier it still uses.
void FlushKills()
{
    if (!pendingCount) return;
    Key batch[128];
    int count = pendingCount;
    for (int i = 0; i < count; ++i) batch[i] = pending[i];
    pendingCount = 0;
    if (!Engine::Host() || Engine::Over()) return;
    for (int i = 0; i < count; ++i)
        Engine::Change(batch[i],Edit::Kill,0,0,0,-1);
}
void ClearKills() { pendingCount = 0; }
void PushUnit(lua_State* L, Kind kind, int index)
{
    Unit u;
    if (index < 0 || !Engine::Read(kind,index,u)) { lua_pushnil(L); return; }
    PushObject(L, EntityType, u.key);
}
static void AddEntityMethods(lua_State* L)
{
    const luaL_Reg methods[] = {
        {"GetType",Type},{"GetCharacter",Owner},{"GetId",Id}, {"IsValid",Valid}, {"IsAlive",Alive}, {"GetTeam",Team},
        {"GetHealth",Value<&Unit::health>}, {"GetMaxHealth",Value<&Unit::maximum>},
        {"GetShield",Value<&Unit::shield>}, {"GetMaxShield",Value<&Unit::maxShield>},
        {"SetHealth",Set<Edit::Health>}, {"SetMaxHealth",Set<Edit::Maximum>}, {"AddHealth",Set<Edit::Heal>},
        {"SetShield",Set<Edit::Shield>}, {"SetMaxShield",Set<Edit::MaxShield>},
        {"GetPosition",Position}, {"SetPosition",Set<Edit::Position>},
        {"GetVelocity",Velocity}, {"SetVelocity",Set<Edit::Velocity>},
        {"GetWeapon",Weapon}, {"GetWeaponCount",WeaponCount}, {"Kill",Set<Edit::Kill>},
        {nullptr,nullptr}
    };
    luaL_getmetatable(L,EntityType);
    lua_getfield(L,-1,"__index");
    luaL_setfuncs(L,methods,0);
    lua_pop(L,2);
}
void RegisterEntities(lua_State* L)
{
    const luaL_Reg empty[] = {{nullptr,nullptr}};
    Metatable(L,EntityType,empty);
    AddEntityMethods(L);
    const luaL_Reg funcs[] = {{"Find",Find},{"GetById",ById},{nullptr,nullptr}};
    luaL_newlib(L,funcs);
    lua_setglobal(L,"Entities");
}
}}
