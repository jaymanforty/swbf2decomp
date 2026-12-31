#include "../ModLoader.h"

namespace ModLoader { namespace CombatEvents {
void Kill(int killer, int victim, bool friendly)
{
    if (killer < 0 || killer == victim) return;
    Dispatch(friendly ? "PlayerTeamKill" : "PlayerKill",
             {{"playerId", killer}, {"killerId", killer}, {"victimId", victim}});
}

void Damage(int victim, int attacker, float before, float after)
{
    if (victim < 0 || before <= 0 || after >= before) return;
    // Count actual HP lost. Exclude shields and damage beyond zero.
    float loss = before - (after > 0 ? after : 0);
    Dispatch("PlayerDamage", {{"playerId", victim}, {"victimId", victim}, {"attackerId", attacker}},
             "damageApplied", loss);
}
}}
