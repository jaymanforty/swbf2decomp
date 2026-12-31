#include "Bindings.h"
namespace ModLoader { namespace Gameplay {
namespace {
const char* const Type = "ModLoader.Weapon";
struct WeaponHandle { Key owner; int slot; uintptr_t identity; };
WeaponHandle* Check(lua_State* L)
{
    return static_cast<WeaponHandle*>(luaL_checkudata(L,1,Type));
}
bool Read(lua_State* L, Gun& out)
{
    auto h = Check(L);
    return Engine::WeaponAt(h->owner,h->slot,out) && out.identity == h->identity;
}
int Valid(lua_State* L) { Gun g; return Bool(L,Read(L,g)); }
int Hash(lua_State* L) { Gun g; return Read(L,g) ? Int(L,g.nameHash) : Nil(L); }
int Slot(lua_State* L) { return Int(L,Check(L)->slot); }
int Heat(lua_State* L) { Gun g; return Read(L,g) ? Number(L,g.heat) : Nil(L); }
int Ammo(lua_State* L) { Gun g; return Read(L,g) && g.rounds >= 0 ? Int(L,g.rounds) : Nil(L); }
int MaxAmmo(lua_State* L) { Gun g; return Read(L,g) && g.maximum >= 0 ? Int(L,g.maximum) : Nil(L); }
int Infinite(lua_State* L) { Gun g; return Bool(L,Read(L,g) && g.unlimited); }
int SetAmmo(lua_State* L)
{
    if (!Writable(L)) return Result(L,"requires an active host");
    Gun g;
    if (!Read(L,g)) return Result(L,"expired weapon");
    auto h = Check(L);
    int rounds = Index(L,2,1000001);
    if (rounds < 0 || rounds > g.maximum) return Result(L,"ammo exceeds capacity");
    return Result(L,Engine::Change(h->owner,Edit::SetAmmo,static_cast<float>(rounds),0,0,h->slot));
}
int Clips(lua_State* L)
{
    if (!Writable(L)) return Result(L,"requires an active host");
    Gun g;
    if (!Read(L,g)) return Result(L,"expired weapon");
    auto h = Check(L);
    int n = Index(L,2,1001);
    if (n < 1) return Result(L,"expected 1-1000 clips");
    return Result(L,Engine::Change(h->owner,Edit::AddClips,static_cast<float>(n),0,0,h->slot));
}
}
void PushGun(lua_State* L, const Unit& unit, int slot)
{
    Gun gun;
    if (slot < 0 || !Engine::WeaponAt(unit.key,slot,gun)) { lua_pushnil(L); return; }
    PushObject(L,Type,WeaponHandle{unit.key,slot,gun.identity});
}
void RegisterWeapons(lua_State* L)
{
    const luaL_Reg methods[] = {
        {"IsValid",Valid},{"GetSlot",Slot},{"GetNameHash",Hash},{"GetHeat",Heat},
        {"GetAmmo",Ammo},{"SetAmmo",SetAmmo},{"GetMaxAmmo",MaxAmmo},{"HasInfiniteAmmo",Infinite},{"AddClips",Clips},
        {nullptr,nullptr}
    };
    Metatable(L,Type,methods);
}
}}
