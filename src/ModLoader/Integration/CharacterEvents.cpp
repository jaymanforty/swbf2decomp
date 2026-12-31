#include "../ModLoader.h"

namespace ModLoader { namespace CharacterEvents {
static thread_local ClassChangeScope* changing = nullptr;

ClassChangeScope::ClassChangeScope(int characterIndex, int oldClass)
    : previous(changing), index(characterIndex), oldClass(oldClass), newClass(oldClass)
{
    changing = this;
}

ClassChangeScope::~ClassChangeScope()
{
    changing = previous;
    // A failed spawn or a fallback to the original class is not a class change.
    if (oldClass == newClass) return;
    Dispatch("CharacterClassChange", {{"characterIndex", index}, {"playerId", playerId},
                                      {"oldClass", oldClass}, {"newClass", newClass}});
}

void Spawn(int characterIndex, int playerId, int classIndex)
{
    if (changing && changing->index == characterIndex) {
        changing->newClass = classIndex;
        changing->playerId = playerId;
        return;
    }
    Dispatch("CharacterSpawn", {{"characterIndex", characterIndex}, {"playerId", playerId}});
}

void Death(int characterIndex, int playerId, int killerId)
{
    Dispatch("CharacterDeath", {{"characterIndex", characterIndex}, {"playerId", playerId}, {"killerId", killerId}});
}
}}
