#include "../API/Gameplay.h"
#include "Battlefront2/Source/Character.h"
#include "Battlefront2/Source/Controllable.h"
#include "Battlefront2/Source/GameObject.h"
#include "Battlefront2/Source/GameLoop.h"
#include "Battlefront2/Source/NetGame.h"
#include "Battlefront2/Source/NetComm.h"
#include "Battlefront2/Source/Team.h"
#include "Battlefront2/Source/PlayerStats.h"
#include "Battlefront2/Source/AmmoCounter.h"
#include "Battlefront2/Source/Weapon.h"
#include <cfloat>

namespace ModLoader { namespace Gameplay { namespace Engine {
const char* Mission() { return GameLoop::GetNextMission(); }
float Time() { return GameLoop::GetMissionTime(); }
bool Online() { return NetGame::IsEnabled(); }
bool Host() { return !Online() || NetGame::IsHost(); }
bool Dedicated() { return Online() && NetGame::IsDedicated(); }
bool Over() { return GameLoop::IsGameOver(); }
int Ping(int id) { return Online() ? NetComm::GetPing(id) : 0; }
int Count() { return Character::sCharacters ? Character::sCharacterLimit : 0; }
int CharacterIndex(int id)
{
    auto c = Character::FindPlayer(id);
    return c ? Character::GetIndex(c) : -1;
}
bool ReadCharacter(int index, CharacterData& out)
{
    auto c = Character::GetPtr(index);
    if (!c) return false;
    out = {c->GetPlayerId(), c->GetTeamNumber(), c->mClassIndex, c->IsHero()};
    return true;
}
unsigned Find(const char* name) { return PblHash(name); }

static GameObject* Object(Kind kind, unsigned index, Character*& c, Controllable*& control)
{
    c = nullptr;
    control = nullptr;
    if (kind == Kind::World) {
        auto entity = EntityEx::Find(index);
        return entity ? entity->GetGameObject() : nullptr;
    }
    if (index >= static_cast<unsigned>(Count())) return nullptr;
    c = Character::GetPtr(index);
    if (!c) return nullptr;
    control = kind == Kind::Body ? c->GetUnit() : c->GetVehicle();
    return control ? control->GetGameObject() : nullptr;
}

bool Read(Kind kind, unsigned index, Unit& out)
{
    Character* c;
    Controllable* control;
    auto obj = Object(kind, index, c, control);
    if (!obj || (kind == Kind::Body && !obj->IsAlive())) return false;
    out.type = obj->GetDerivedRttiName();
    out.key = {kind, index, obj->GetId(), reinterpret_cast<uintptr_t>(obj),
               c ? static_cast<unsigned>(c->GetSpawnCycle()) : 0u,
               c ? c->GetPlayerId() : -1, obj->GetCreatedTime()};
    out.team = c && kind == Kind::Body ? c->GetTeamNumber() : obj->GetTeam();
    out.health = obj->mCurHealth;
    out.maximum = obj->GetMaxHealth();
    out.shield = obj->GetCurShield();
    out.maxShield = obj->GetMaxShield();
    const auto& pos = obj->GetMatrix().GetTranslation();
    const auto& vel = obj->GetVelocity();
    out.position[0] = pos.x; out.position[1] = pos.y; out.position[2] = pos.z;
    out.velocity[0] = vel.x; out.velocity[1] = vel.y; out.velocity[2] = vel.z;
    out.weaponCount = control ? control->GetWeaponCount() : 0;
    out.activeWeapon = -1;
    if (out.weaponCount > 0) {
        auto current = control->GetCurWpn();
        for (int i = 0; current && i < out.weaponCount; ++i)
            if (control->GetWeaponPtr(i) == current) { out.activeWeapon = i; break; }
    }
    return true;
}

bool WeaponAt(const Key& key, int slot, Gun& gun)
{
    Unit u;
    if (!Read(key.kind, key.index, u) || !Same(key, u.key) || slot < 0 || slot >= u.weaponCount) return false;
    Character* c;
    Controllable* control;
    if (!Object(key.kind, key.index, c, control) || !control) return false;
    auto w = control->GetWeaponPtr(slot);
    if (!w) return false;
    auto ammo = w->m_pAmmoCounter;
    gun = {reinterpret_cast<uintptr_t>(w), w->GetNameHash(), w->GetHeat(),
           ammo ? ammo->GetNumRounds() : -1, ammo ? ammo->GetMaxNumRounds() : -1,
           ammo && ammo->HasInfiniteAmmo()};
    return true;
}

static Team* LookupTeam(int id)
{
    return Team::sTeams && id >= 0 && id < Team::GetCount() ? Team::GetPtr(id) : nullptr;
}
bool ReadTeam(int id, TeamData& out)
{
    Team* team = LookupTeam(id);
    if (!team) return false;
    out = {static_cast<int>(team->GetSide()), team->GetPoints(), team->GetCurReinforcements(),
           team->GetMaxReinforcements(), team->GetMemberActive(), team->GetClassCount()};
    return true;
}

bool ReadStats(int index, Stats& out)
{
    auto c = Character::GetPtr(index);
    if (!c || !Character::sPlayerStats) return false;
    auto& s = c->GetPlayerStats();
    out = {};
    out.score = s.GetPoints();
    out.commandPoints = s.GetCommandPostPoints(-1, 0);
    for (int hero = 0; hero < 2; ++hero) {
        out.kills += s.GetKills(-1, hero);
        out.deaths += s.GetDeaths(-1, hero);
        out.teamKills += s.GetTeamKills(-1, hero);
        out.enemyKills += s.GetEnemyKills(-1, hero);
        out.captures += s.GetFlagCaptures(-1, hero);
        out.critical += s.GetCriticalShots(-1, hero);

        for (int t = 0; t < 2; ++t) {
            out.shots += s.mShotsFired[t][hero].Get(t);
            out.hits += s.mShotsHit[t][hero].Get(t);
            out.vehicleKills += s.mVehicleKills[t][hero].Get(t);
        }
    }
    return true;
}

const char* Change(const Key& key, Edit edit, float x, float y, float z, int slot)
{
    Unit u;
    if (!Read(key.kind, key.index, u) || !Same(key, u.key)) return "expired object";
    Character* c;
    Controllable* ctl;
    auto obj = Object(key.kind, key.index, c, ctl);
    if (!obj || !obj->IsAlive() || u.health <= 0) return "object is dead";
    switch (edit) {
    case Edit::Maximum:
        if (u.maximum == FLT_MAX || x <= 0) return "invalid maximum";
        obj->mMaxHealth = x;
        if (u.health > x) obj->SetCurHealth(x, true, nullptr);
        break;
    case Edit::Heal:
    case Edit::Health:
        if (u.maximum <= 0 || u.maximum == FLT_MAX || x <= 0) return "health must be positive and finite";
        if (edit == Edit::Heal) x += u.health;
        obj->SetCurHealth(x < u.maximum ? x : u.maximum, true, nullptr);
        break;
    case Edit::Shield:
        if (x < 0 || u.maxShield < 0) return "invalid shield";
        obj->SetCurShield(x < u.maxShield ? x : u.maxShield, true, nullptr);
        break;
    case Edit::MaxShield:
        if (x < 0) return "invalid maximum";
        obj->SetMaxShield(x);
        if (u.shield > x) obj->SetCurShield(x, true, nullptr);
        break;
    case Edit::Position:
    case Edit::Velocity:
        if (c && c->GetVehicle()) return "leave the vehicle first";
        if (key.kind != Kind::Body) return "movement requires a soldier";
        if (edit == Edit::Position) obj->SetPosition(PblVector3(x,y,z));
        else obj->SetVelocity(PblVector3(x,y,z));
        break;
    case Edit::Kill:
        obj->SetCurHealth(0, true, nullptr);
        obj->Kill();
        break;
    case Edit::SetAmmo:
    case Edit::AddClips: {
        if (!ctl || slot < 0 || slot >= u.weaponCount) return "invalid weapon";
        auto weapon = ctl->GetWeaponPtr(slot);
        auto ammo = weapon ? weapon->m_pAmmoCounter : nullptr;
        if (!ammo || ammo->HasInfiniteAmmo() || !ammo->m_pClass ||
            ammo->m_pClass->mRoundsPerClip <= 0 || ammo->m_pClass->mRoundsPerClip == INT_MAX)
            return "weapon does not use finite rounds";
        if (edit == Edit::SetAmmo) {
            if (x < 0 || x > ammo->GetMaxNumRounds()) return "ammo exceeds capacity";
            // The game stores the loaded and reserve amounts in units of clips.
            float clips = x / ammo->m_pClass->mRoundsPerClip;
            ammo->mCurClip = clips > 1 ? 1 : clips;
            ammo->mNumClips = clips - ammo->mCurClip;
            break;
        }
        if (x <= 0 || x > 1000) return "expected 1-1000 clips";
        ammo->AddClips(x);
        break;
    }
    default: return "unsupported edit";
    }
    return nullptr;
}

const char* Kick(int id)
{
    if (!Online() || !Host() || !NetGame::IsPlaying(id,false)) return "requires an active remote player";
    for (unsigned i = 0; i < NetGame::GetNumLocalPlayers(); ++i)
        if (NetGame::GetLocalIndex(i) == id) return "cannot kick a local player";
    NetGame::ForceBootPlayer(id);
    return nullptr;
}

const char* ChangeCharacter(int index, Edit edit, int value)
{
    auto c = Character::GetPtr(index);
    if (!c) return "no character assigned";
    if (edit == Edit::Score) {
        if (!Character::sPlayerStats || value < -32768 || value > 32767) return "invalid score";
        c->GetPlayerStats().SetPoints(static_cast<short>(value));
        return nullptr;
    }
    if (c->GetUnit() || c->GetVehicle() || !c->GetTeamPtr()) return "requires a player between lives";
    if (edit == Edit::Team) {
        Team* team = LookupTeam(value);
        if (!team || value < 1 || !team->GetClassCount()) return "unavailable team";
        c->SelectTeam(value);
        return c->GetTeamNumber() == value ? nullptr : "team change rejected";
    }
    if (edit == Edit::Class) {
        if (value < 0 || value >= c->GetTeamPtr()->GetClassCount()) return "invalid class index";
        c->SelectClass(value);
        return nullptr;
    }
    if (edit == Edit::Respawn) {
        if (!c->mPost || !c->mClassPtr || (c->IsPlayer() && NetGame::IsSpectator(c->GetPlayerId()))) return "select a spawn point and class first";
        c->SetSpawnReady(true);
        return nullptr;
    }
    return "unsupported edit";
}

const char* ChangeTeam(int id, Edit edit, int value)
{
    auto team = LookupTeam(id);
    if (!team || value < 0 || value > 32767) return "invalid team or value";
    if (edit == Edit::Tickets) team->SetCurReinforcements(value);
    else if (edit == Edit::Points) team->SetPoints(value);
    else return "unsupported edit";
    return nullptr;
}
}}}
