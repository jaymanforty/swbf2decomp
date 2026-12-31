#include "../API/LuaPlayers.h"
#include <windows.h>
#include "Battlefront2/Source/Character.h"
#include "Battlefront2/Source/NetGame.h"

namespace ModLoader {
namespace LuaPlayers {
namespace Engine {
bool Playing(int id) { return NetGame::IsPlaying(id, false); }
const char* Name(int id)
{
    if (NetGame::IsEnabled()) {
        const char* name = NetGame::GetPlayerName(id);
        return name && *name ? name : nullptr;
    }

    // Instant Action stores the local display name on the character.
    Character* character = Character::FindPlayer(id);
    if (!character || !*character->GetName()) return nullptr;
    static thread_local char utf8[64 * 4];
    int length = WideCharToMultiByte(CP_UTF8, 0,
        reinterpret_cast<const wchar_t*>(character->GetName()), -1,
        utf8, sizeof(utf8), nullptr, nullptr);
    return length ? utf8 : nullptr;
}
bool Spectator(int id) { return NetGame::IsSpectator(id); }

}
}
}
