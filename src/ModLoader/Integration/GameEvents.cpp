#include "../ModLoader.h"

namespace ModLoader {
namespace GameEvents {
namespace {
bool roundActive = false;
}

// Called after the mission and its Lua modules have finished loading.
void RoundStart()
{
    if (roundActive) return;
    roundActive = true;
    Dispatch("RoundStart");
}

// A team is included when its bit is set. Multiple teams can win.
void RoundEnd(unsigned int winningTeams)
{
    if (!roundActive || !winningTeams) return;
    roundActive = false;
    Dispatch("RoundEnd", {{"winningTeams", winningTeams}});
}

void Cleanup()
{
    // Leaving early should not count as a completed match.
    roundActive = false;
}
}
}
