Events.On("CharacterSpawn", function(event)
    if Game.IsMultiplayer() then return end

    -- The character tracks your score. Its unit is the body for this life.
    local character = event.player and event.player:GetCharacter()
    local soldier = character and character:GetUnit()
    if not soldier then return end

    Log.Info("You spawned with " .. soldier:GetHealth() .. " health.")

    -- Edit config.json to turn this part on.
    if not Config.changeHealth then return end
    local ok, reason = soldier:SetMaxHealth(Config.spawnHealth)
    if not ok then
        Log.Info(reason)
        return
    end

    ok, reason = soldier:SetHealth(Config.spawnHealth)
    if not ok then
        Log.Info(reason)
        return
    end
    Log.Info("Your new health is " .. soldier:GetHealth() .. ".")
end)
