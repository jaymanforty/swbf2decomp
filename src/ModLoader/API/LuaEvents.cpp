#include "../ModLoader.h"
#include "Bindings.h"
#include <cstring>

namespace ModLoader {
// The integer IDs remain available even when a player has left or was a bot.
void PushEvent(lua_State* L, const char* event, std::initializer_list<IntegerField> fields,
               const char* numberName, double number, const char* text)
{
    lua_newtable(L);
    lua_pushstring(L, event);
    lua_setfield(L, -2, "name");
    int index = -1;
    for (const auto& field : fields) {
        lua_pushinteger(L, field.value);
        lua_setfield(L, -2, field.name);
        if (std::strcmp(field.name,"characterIndex") == 0)
            index = static_cast<int>(field.value);
        else if (index < 0 && std::strcmp(field.name,"playerId") == 0 && field.value >= 0 && field.value < 64)
            index = Gameplay::Engine::CharacterIndex(static_cast<int>(field.value));
        static const struct { const char* id; const char* object; } names[] = {
            {"playerId","player"}, {"killerId","killer"}, {"victimId","victim"}, {"attackerId","attacker"}
        };
        for (const auto& name : names) {
            if (std::strcmp(field.name, name.id) != 0) continue;
            LuaPlayers::Push(L, field.value);
            lua_setfield(L, -2, name.object);
            break;
        }
    }
    if (index >= 0) {
        lua_pushinteger(L,index);
        lua_setfield(L,-2,"characterIndex");
        Gameplay::PushCharacter(L,index);
        lua_setfield(L,-2,"character");
        Gameplay::PushUnit(L,Gameplay::Kind::Body,index);
        lua_setfield(L,-2,"unit");
    }
    if (numberName) {
        lua_pushnumber(L, number);
        lua_setfield(L, -2, numberName);
    }
    if (text) {
        lua_pushstring(L, text);
        lua_setfield(L, -2, "message");
    }
}
}
