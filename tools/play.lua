-- Plays the ROM from the title to the ending in mGBA. tools/play.sh sets `dir`, `game`, `probe` and `at`.
local A, B, START, RIGHT, LEFT, UP, DOWN = 0, 1, 3, 4, 5, 6, 7
local COLUMNS, ROWS = 35, 17
-- Rooms on the way: over the key room to the boss
local route = { { 0, "left" }, { 1, "up" }, { 4, "key" }, { 4, "down" }, { 1, "right" }, { 0, "up" }, { 3, "right" },
                { 6, "down" }, { 2, "right" }, { 7, "up" } }
local doors = { left = { 4, 90 }, right = { 316, 90 }, up = { 160, 4 }, down = { 160, 176 } }
local leg, frame, pressed = 1, 0, 0
local log = io.open(dir .. "log.txt", "w")
local taken = {}

local function int(offset)
    local value = emu:read32(game + offset)
    return value >= 0x80000000 and value - 0x100000000 or value
end

local function px(offset) return int(offset) // 256, int(offset + 4) // 256 end

local function shot(name)
    if not taken[name] then
        taken[name] = true
        emu:screenshot(dir .. name .. ".png")
    end
end

local function cell(x, y)
    local column = math.max(0, math.min(COLUMNS - 1, (x - 20) // 8))
    local row = math.max(0, math.min(ROWS - 1, (y - 22) // 8))
    return row * COLUMNS + column
end

-- A cell of the game's walk maps: kind, x, y, right, down. The player fits wherever an enemy just fits.
local CELL = 5

local function cell_address(c)
    return walk_maps + (int(at.room) * COLUMNS * ROWS + c) * CELL
end

local function connected(a, b, goal)
    if b < 0 or b >= COLUMNS * ROWS then return false end
    if emu:read8(cell_address(goal)) == 0 and (a == goal or b == goal) then return true end
    local first = math.min(a, b)
    return emu:read8(cell_address(first) + (math.abs(a - b) == 1 and 3 or 4)) == 1
end

local function place(c)
    local function signed(v) return v > 127 and v - 256 or v end
    return 20 + c % COLUMNS * 8 + 4 + signed(emu:read8(cell_address(c) + 1)),
           22 + c // COLUMNS * 8 + 4 + signed(emu:read8(cell_address(c) + 2))
end

-- Next cell on the shortest way
local function next_cell(from, to)
    local came, queue, head = { [to] = to }, { to }, 1
    while queue[head] do
        local c = queue[head]
        head = head + 1
        if c == from then return came[c] end
        local column = c % COLUMNS
        for _, n in ipairs({ column > 0 and c - 1 or -1, column < COLUMNS - 1 and c + 1 or -1, c - COLUMNS, c + COLUMNS }) do
            if not came[n] and connected(c, n, to) then
                came[n] = c
                queue[#queue + 1] = n
            end
        end
    end
end

local function walk(x, y, tx, ty)
    local mask = 0
    local from, to = cell(x, y), cell(tx, ty)
    if from ~= to then
        local n = next_cell(from, to)
        if n then tx, ty = place(n) end
    end
    if tx > x then mask = mask | 1 << RIGHT elseif tx < x then mask = mask | 1 << LEFT end
    if ty > y then mask = mask | 1 << DOWN elseif ty < y then mask = mask | 1 << UP end
    return mask
end

local function nearest_enemy(x, y)
    local best, bx, by, count = 1 << 30, nil, nil, 0
    for i = 0, 7 do
        local base = at.enemies + i * at.enemy_size
        local state = emu:read8(game + base + at.enemy_state)
        if state == 1 or state == 2 then
            count = count + 1
            local ex, ey = px(base + at.enemy_position)
            local d = (ex - x) ^ 2 + (ey - y) ^ 2
            if d < best then best, bx, by = d, ex, ey end
        end
    end
    if not bx and emu:read8(game + at.boss) == 1 then bx, by = px(at.boss_position) end
    return bx, by, count
end

local function finish(result)
    log:write(result, "\n")
    log:close()
    local done = io.open(dir .. "done", "w")
    done:close()
end

local hits, hits_heard, listen = 0, 0, 0

-- Whether the mixer is playing the player's hurt sound
local function hurt_is_playing()
    local first = emu:read32(channels)
    for i = 0, 23 do
        local from = emu:read32(first + 16 * i)
        for _, range in ipairs(hurt_sounds) do
            if from >= bank + range[1] and from < bank + range[2] and emu:read8(first + 16 * i + 8) > 0 then return true end
        end
    end
    return false
end

local over, last_keys = false, 0
-- The worst cases of the acceptance, forced or waited for: five zombies, four slimelets with a ring, the fullest pause
local seen_wave, seen_ring, pause_frame = false, false, 0
callbacks:add("frame", function()
    if over then return end
    frame = frame + 1
    local screen, mask = emu:read8(game + at.screen), 0
    if frame % 1200 == 0 then
        local x, y = px(at.player)
        log:write(string.format("frame %d screen %d room %d leg %d player %d,%d staff %d wave %d enemies %d keys %d\n", frame,
            screen, int(at.room), leg, x, y, emu:read8(game + at.staff), int(at.wave_left),
            select(3, nearest_enemy(x, y)), last_keys))
        log:flush()
    end
    if (screen == 1 and frame > 200 and pause_frame < 5) or screen == 2 then
        -- Pause in the start room, choose the second line, look, go back and resume
        pause_frame = pause_frame + 1
        if pause_frame < 5 then mask = 1 << START
        elseif pause_frame >= 15 and pause_frame < 18 then mask = 1 << DOWN
        elseif pause_frame == 30 then shot("pause")
        elseif pause_frame >= 40 and pause_frame < 43 then mask = 1 << UP
        elseif pause_frame >= 50 and pause_frame < 53 then mask = 1 << A end
    elseif screen == 0 then
        if frame == 100 then shot("title") end
        if frame > 110 and frame % 20 < 3 then mask = 1 << START end
    elseif screen == 3 then
        pressed = pressed + 1
        if pressed == 20 then
            shot("ending")
            local function value(i) return emu:read32(probe + 4 * i) end
            log:write(string.format("playing: highest load %d %% in room %d with %d enemy shots, mean %.1f %%, missed %d of %d frames\n",
                value(0), value(5), value(6), value(1) / value(2), value(3), value(2)))
            log:write(string.format("seen: five zombies %s, ring among four slimelets %s, pause %s\n", tostring(seen_wave),
                tostring(seen_ring), tostring(taken["pause"])))
            log:write(string.format("hurt sound: played on %d of %d hits\n", hits_heard, hits))
            log:write(string.format("changing rooms or screens: missed %d frames\n", value(4)))
            over = true
            finish("reached the ending after " .. frame .. " frames")
        end
    elseif int(at.transition) == 0 then
        if int(at.hearts) < 6 then
            hits = hits + 1
            listen = 5
        end
        emu:write32(game + at.hearts, 6)
        if listen > 0 then
            listen = listen - 1
            if hurt_is_playing() then
                hits_heard = hits_heard + 1
                listen = 0
            end
        end
        local x, y = px(at.player)
        local room = int(at.room)
        local ex, ey, count = nearest_enemy(x, y)
        local staff = emu:read8(game + at.staff)
        while route[leg] and route[leg][1] ~= room and route[leg + 1] and route[leg + 1][1] == room do leg = leg + 1 end
        if count >= 4 then shot("wave" .. room) end
        if count >= 5 and room ~= 7 then seen_wave = true end
        if room == 7 and int(at.boss_hit_points) < 400 then shot("boss") end
        if ex or int(at.wave_left) > 0 then
            if room == 7 and not seen_ring then
                -- Summon until four slimelets live, then a ring among them
                emu:write32(game + at.boss_hit_points, 500)
                if int(at.boss_attacking) > 17 then emu:write8(game + at.boss_attack, count >= 4 and 1 or 3) end
                if int(at.boss_attacking) == 10 and emu:read8(game + at.boss_attack) == 1 and count >= 4 then
                    seen_ring = true
                    shot("ring")
                end
            elseif room == 7 then
                -- The boss is shot by hand: turn to it, then hold the direction
                local dx, dy = (ex or x) - x, (ey or y) - y
                if frame % 40 < 2 then
                    mask = math.abs(dx) >= math.abs(dy) and 1 << (dx < 0 and LEFT or RIGHT) or 1 << (dy < 0 and UP or DOWN)
                elseif frame % 40 > 3 then
                    mask = 1 << B
                end
            elseif staff == 0 then
                -- Elsewhere the staff fights
                mask = frame % 4 == 0 and 1 << A or 0
            elseif staff == 1 then
                shot("staff" .. room)
                -- The sword helps: look at the nearest enemy and strike
                if ex and frame % 91 < 2 then
                    mask = math.abs(ex - x) >= math.abs(ey - y) and 1 << (ex < x and LEFT or RIGHT) or 1 << (ey < y and UP or DOWN)
                elseif ex and frame % 91 < 12 then
                    mask = 1 << B
                    if frame % 91 == 5 then shot("sword" .. room) end
                end
            end
        else
            local target = route[leg][2]
            if target == "key" then
                local base = at.pickups + room * at.pickup_size
                if emu:read8(game + at.has_key) == 1 then
                    leg = leg + 1
                    shot("key")
                else
                    mask = walk(x, y, px(base + at.pickup_position))
                end
            else
                local door = doors[target]
                local inner = { left = { 24, 90 }, right = { 296, 90 }, up = { 160, 26 }, down = { 160, 154 } }
                local ix, iy = inner[target][1], inner[target][2]
                if math.abs(x - ix) <= 4 and math.abs(y - iy) <= 4 or x < 20 or x > 300 or y < 22 or y > 158 then
                    mask = walk(x, y, x, y)
                    if target == "left" or target == "right" then
                        mask = (y ~= 90 and (y < 90 and 1 << DOWN or 1 << UP) or 0) | 1 << (target == "left" and LEFT or RIGHT)
                    else
                        mask = (x ~= 160 and (x < 160 and 1 << RIGHT or 1 << LEFT) or 0) | 1 << (target == "up" and UP or DOWN)
                    end
                else
                    mask = walk(x, y, ix, iy)
                end
            end
        end
    end
    emu:setKeys(mask)
    last_keys = mask
    if frame == 30000 then
        over = true
        shot("stuck")
        finish("gave up in room " .. int(at.room) .. " on leg " .. leg)
    end
end)
