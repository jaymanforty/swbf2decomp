#pragma once

struct lua_State;

namespace ModLoader {
namespace LuaPlayers {
    // Engine calls are isolated here so tests can supply a simulated roster.
    namespace Engine {
        bool Playing(int id);
        const char* Name(int id);
        bool Spectator(int id);
    }

    int Id(lua_State* L);
    unsigned Generation(int id);
    bool Departing(int id);
    void Register(lua_State* L);
    void Push(lua_State* L, long long id);
    void BeginLeave(unsigned int id);
    void EndLeave(unsigned int id);
}
}
