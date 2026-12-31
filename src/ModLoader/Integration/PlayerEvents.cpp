#include "../ModLoader.h"
#include "../API/LuaPlayers.h"

namespace ModLoader {
    namespace PlayerEvents {
        // Called when a player joins the server.
        void PlayerJoin(unsigned int playerId)
        {
            Dispatch("PlayerJoin", { {"playerId", playerId} });
        }

        // Called when a player leaves the server.
        void PlayerLeave(unsigned int playerId)
        {
            LuaPlayers::BeginLeave(playerId);
            Dispatch("PlayerLeave", { {"playerId", playerId} });
            LuaPlayers::EndLeave(playerId);
        }
    }
}
