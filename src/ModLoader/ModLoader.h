#pragma once
#include <initializer_list>
#include <string>
#include <vector>
namespace ModLoader {
struct Module {
    std::string id, folder, entry, side, config;
    std::vector<std::string> dependencies;
};
void Log(const std::string& message);
Module ReadManifest(const std::string& folder);
std::vector<Module> Discover();
const std::vector<Module>& Modules();
void Initialize();
}
namespace ModLoader {
void StartRuntime(bool server, bool client);
struct IntegerField {
    const char* name;
    long long value;
};
void Dispatch(const char* event, std::initializer_list<IntegerField> fields = {},
              const char* numberName = nullptr, double number = 0, const char* text = nullptr);
namespace CombatEvents {
void Kill(int killer, int victim, bool friendly);
void Damage(int victim, int attacker, float before, float after);
}
namespace GameEvents {
void RoundStart();
void RoundEnd(unsigned int winningTeams);
void Cleanup();
}
namespace PlayerEvents {
    void PlayerJoin(unsigned int playerId);
    void PlayerLeave(unsigned int playerId);
}
namespace CharacterEvents {
    void Spawn(int characterIndex, int playerId, int classIndex);

    // ChangeClass rebuilds the unit through Spawn, then restores health and ammo.
    class ClassChangeScope {
    public:
        ClassChangeScope(int characterIndex, int oldClass);
        ~ClassChangeScope();
        ClassChangeScope(const ClassChangeScope&) = delete;
        ClassChangeScope& operator=(const ClassChangeScope&) = delete;
    private:
        friend void Spawn(int, int, int);
        ClassChangeScope* previous;
        int index, oldClass, newClass, playerId = -1;
    };
    void Death(int characterIndex, int playerId, int killerId);
}
void StopRuntime();
}
