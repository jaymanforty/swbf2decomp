Events.On("RuntimeStart", function(event)
    Log.Info(event.name .. " | includeBots=" .. tostring(Config.includeBots))
end)

Events.On("RuntimeStop", function()
    Log.Info("Runtime stopped")
end)

Events.On("RoundStart", function()
    Log.Info("Round started")
    for _, player in ipairs(Players.GetAll()) do
        Log.Info("Player " .. player:GetId() .. " | " .. (player:GetName() or "unknown"))
    end
end)

Events.On("RoundEnd", function(event)
    Log.Info("Round ended | winning team mask=" .. event.winningTeams)
end)

Events.On("PlayerJoin", function(event)
    Log.Info("Player joined. ID: ".. event.playerId)
end)

Events.On("PlayerLeave", function(event)
    Log.Info("Player left. ID: ".. event.playerId)
end)

Events.On("CharacterSpawn", function(event)
    local player = event.player
    if player and event.character then
        Log.Info("Spawned: " .. player:GetId() .. " | team=" .. tostring(event.character:GetTeam()))
    end
end)

Events.On("CharacterDeath", function(event)
    if event.playerId < 0 then return end
    local killerName = event.killer and event.killer:GetName() or "AI or environment"
    Log.Info("Player died. ID: " .. event.playerId .. " | Killer ID: " .. event.killerId .. " | " .. killerName)
end)