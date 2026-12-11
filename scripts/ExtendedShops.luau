--!strict
-- ExtendedShops: the "mod is loaded" message with the mod's logo.
--
-- Optional part of the mod. A few seconds after the game has loaded, it shows one of the game's own
-- message cards with the logo (VISE 0.4.0: vise.gameui). If the card cannot be shown, it falls back to
-- the game's hint box without a picture. While this file is in bin\scripts, ExtendedShops.asi leaves
-- the message to it; without the file the plugin shows the hint box itself.
--
-- Install: this file to bin\scripts\, the logo to bin\scripts\ExtendedShops\logo.png.

local TITLE = "ExtendedShops"
local TEXT = "Loaded. Barbers, tattoo parlours and nail salons offer every style."
local LOGO = "ExtendedShops/logo.png" -- inside the scripts folder
local QUIET_SECONDS = 6 -- in the game this long without a loading screen
local SHOWN_SECONDS = 7

local quiet = 0.0
local since_check = 0.0
local picture: string? = nil
local picture_tried = false
local done = false

local function in_game(): boolean
    local ok, loading = pcall(vise.native.call, "DLC::GET_IS_LOADING_SCREEN_ACTIVE", "->b")
    if not ok or loading then
        return false
    end
    local ok_ped, ped = pcall(vise.native.call, "PLAYER::PLAYER_PED_ID", "->h")
    return ok_ped and ped ~= nil and ped ~= 0
end

local function text_buffer(words: string): buffer
    local b = buffer.create(#words + 1) -- zero-filled, so the last byte is the NUL
    buffer.writestring(b, 0, words)
    return b
end

local function show_card(): boolean
    local gameui = (vise :: any).gameui
    if gameui == nil or picture == nil then
        return false
    end
    local ok, id = pcall(gameui.notice, "card", TITLE, TEXT, picture, SHOWN_SECONDS)
    return ok and type(id) == "number" and id ~= 0
end

local function show_hint(): boolean
    local ok, id = pcall(vise.native.call, "VISE::_SHOW_HINT", "buf,buf,f32,u32,u32,u32,u32->i32",
        text_buffer(TITLE), text_buffer(TEXT), SHOWN_SECONDS, 0, 0, 0, 0)
    return ok and type(id) == "number" and id ~= 0
end

vise.on_tick(function(dt: number)
    if done then
        return
    end
    since_check += dt
    if since_check < 0.5 then
        return
    end
    quiet = if in_game() then quiet + since_check else 0.0
    since_check = 0.0
    -- The logo goes into the game's picture store a little before the card needs it.
    if quiet >= QUIET_SECONDS - 3 and not picture_tried then
        picture_tried = true
        local gameui = (vise :: any).gameui
        if gameui ~= nil and gameui.picture_load ~= nil then
            local ok, key = pcall(gameui.picture_load, LOGO, "extendedshops_logo")
            if ok and type(key) == "string" then
                picture = key
            else
                vise.log("ExtendedShops: logo not loaded, the message comes without it")
            end
        end
    end
    if quiet < QUIET_SECONDS then
        return
    end
    done = true
    if show_card() then
        vise.log("ExtendedShops: start message shown as a card with the logo")
    elseif show_hint() then
        vise.log("ExtendedShops: start message shown in the hint box (no card)")
    else
        vise.log("ExtendedShops: the game did not take the start message")
    end
end)
