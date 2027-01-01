-- Plays the ROM from the title and its story to the ending in mGBA. tools/play.sh sets `dir`, `game`, `probe` and `at`.
local uses, fighting = 0, false
local returned = false                             -- into the well, once
local A, B, START, RIGHT, LEFT, UP, DOWN, R = 0, 1, 3, 4, 5, 6, 7, 8
local COLUMNS, ROWS = 35, 17
local SIDES = { [0] = "up", "right", "down", "left" }
local frame, pressed = 0, 0
local log = io.open(dir .. "log.txt", "w")
local taken, last_level = {}, -1

local function int(offset)
    local value = emu:read32(game + offset)
    return value >= 0x80000000 and value - 0x100000000 or value
end

local function px(offset) return int(offset) // 256, int(offset + 4) // 256 end

local function shot(name)
    if not taken[name] then
        taken[name] = true
        emu:screenshot(dir .. "floor" .. last_level + 1 .. "_" .. name .. ".png")
    end
end

local function room_field(room, field) return at.rooms + room * at.room_size + field end
local function boss_room() return int(at.boss_room) end
local function layout_of(room) return int(room_field(room, 0)) end

local function cell(x, y)
    local column = math.max(0, math.min(COLUMNS - 1, (x - 20) // 8))
    local row = math.max(0, math.min(ROWS - 1, (y - 22) // 8))
    return row * COLUMNS + column
end

-- A cell of the game's walk maps: x, y, ways out of it (1 left, 2 right, 4 up, 8 down)
local function cell_address(c)
    return walk_maps + (layout_of(int(at.room)) * COLUMNS * ROWS + c) * 3
end

local function connected(a, b, goal)
    if b < 0 or b >= COLUMNS * ROWS then return false end
    if emu:read8(cell_address(goal) + 2) == 0 and (a == goal or b == goal) then return true end
    local way = ({ [-1] = 1, [1] = 2, [-COLUMNS] = 4, [COLUMNS] = 8 })[b - a]
    return emu:read8(cell_address(a) + 2) & way ~= 0
end

local function place(c)
    local function signed(v) return v > 127 and v - 256 or v end
    return 20 + c % COLUMNS * 8 + 4 + signed(emu:read8(cell_address(c))),
           22 + c // COLUMNS * 8 + 4 + signed(emu:read8(cell_address(c) + 1))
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
        -- A step is more than a pixel, so beside an obstacle the last one may never be walked
        while n and n ~= to and math.abs(place(n) - x) <= 1 and math.abs(select(2, place(n)) - y) <= 1 do n = next_cell(n, to) end
        -- In a spot too narrow for the enemies' map: first out to the nearest cell on it
        local nearest = 1 << 30
        for _, c in ipairs(n and {} or { from - 1, from + 1, from - COLUMNS, from + COLUMNS }) do
            if c >= 0 and c < COLUMNS * ROWS and next_cell(c, to) then
                local cx, cy = place(c)
                local d = (cx - x) ^ 2 + (cy - y) ^ 2
                if d < nearest then nearest, n = d, c end
            end
        end
        if n then tx, ty = place(n) end
    end
    if tx > x then mask = mask | 1 << RIGHT elseif tx < x then mask = mask | 1 << LEFT end
    if ty > y then mask = mask | 1 << DOWN elseif ty < y then mask = mask | 1 << UP end
    return mask
end

local function nearest_enemy(x, y)
    local best, bx, by, count = 1 << 30, nil, nil, 0
    for i = 0, at.max_enemies - 1 do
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

local function staffs(x, y)
    local standing, near = 0, 1 << 30
    for i = 0, 2 do
        local base = at.staffs + i * at.staff_size
        if emu:read8(game + base) == 1 then
            standing = standing + 1
            local sx, sy = px(base + at.staff_position)
            near = math.min(near, (sx - x) ^ 2 + (sy - y - 6) ^ 2)
        end
    end
    return standing, near
end

-- Something to take up in this room: loot, else its chest; hearts and crystals no one can take are left
local function wanted(room)
    for i = 0, 3 do
        local base = room_field(room, at.loot) + i * at.pickup_size
        local kind = emu:read8(game + base)
        if kind == 3 or kind == 5 or (kind == 4 and int(at.staffs_owned) < 3) then return px(base + at.pickup_position) end
    end
    local chest = emu:read8(game + room_field(room, at.chest))
    if chest == 1 or (chest == 2 and int(at.keys) > 0) then
        local place = at.chests[layout_of(room)]
        return place[1], place[2] + 3
    end
end

-- The side of the first door on the way to the nearest room still to clear, the boss last
local function next_side(from)
    if from == boss_room() then return SIDES[emu:read8(game + at.exit)] end
    local first, queue, head, boss = { [from] = -1 }, { from }, 1, nil
    while queue[head] do
        local room = queue[head]
        head = head + 1
        if room ~= from and emu:read8(game + room_field(room, at.cleared)) == 0 then return SIDES[first[room]] end
        for side = 0, 3 do
            local n = int(room_field(room, at.next) + 4 * side)
            if n >= 0 and first[n] == nil then
                local start = room == from and side or first[room]
                if n == boss_room() then
                    boss = start
                elseif emu:read8(game + room_field(n, at.locked)) == 0 or int(at.keys) > 0 then
                    first[n] = start
                    queue[#queue + 1] = n
                end
            end
        end
    end
    return SIDES[boss]
end

local function obstacle(i) return at.obstacles + i * at.obstacle_size end

local function movable(i)
    return emu:read8(game + obstacle(i) + at.movable) == 1 and emu:read8(game + obstacle(i) + at.broken) == 0
end

local function put_obstacle(i, x, y)
    emu:write32(game + obstacle(i), x * 256)
    emu:write32(game + obstacle(i) + 4, y * 256)
    emu:write32(game + obstacle(i) + at.footprint, x)
    emu:write32(game + obstacle(i) + at.footprint + 4, y)
end

-- Before a wave: push a crate for a while, then walk up to a door that starts it
local prepared, since, boxed = -1, 0, false
local pushed, broken, longest_delay, delay = 0, 0, 0, 0
local INNER = { [0] = { 160, 30 }, { 292, 90 }, { 160, 150 }, { 28, 90 } }

local function prepare(x, y, room)
    if prepared ~= room then prepared, since = room, 0 end
    since = since + 1
    if layout_of(room) == 6 and not boxed then
        -- The worst case: every crate moved, four of them a box without a way in
        boxed = true
        since = 1000
        local box = { { 151, 74 }, { 151, 94 }, { 132, 84 }, { 170, 84 }, { 200, 30 } }
        for i = 0, at.max_obstacles - 1 do
            if movable(i) and #box > 0 then
                local p = table.remove(box, 1)
                put_obstacle(i, p[1], p[2])
            end
        end
    end
    if since < 400 then
        for i = 0, at.max_obstacles - 1 do
            if movable(i) then
                local bx, by = int(obstacle(i) + at.footprint), int(obstacle(i) + at.footprint + 4)
                local w = int(obstacle(i) + at.footprint + 8)
                local right = bx < 160
                local sx, sy = right and bx - 7 or bx + w + 7, by + 6
                if math.abs(x - sx) <= 2 and math.abs(y - sy) <= 3 then return 1 << (right and RIGHT or LEFT) end
                return walk(x, y, sx, sy)
            end
        end
    end
    local came, target = int(at.wave_side) & 255, nil
    for side = 0, 3 do
        local n = int(room_field(room, at.next) + 4 * side)
        if n >= 0 and side ~= came and emu:read8(game + room_field(n, at.locked)) == 0 then target = side end
    end
    -- The only door counts after leaving it
    if not target then
        if since < 700 then return walk(x, y, 160, 90) end
        target = came
    end
    -- The way into an unlocked item room stays open and starts no wave
    if since > 1300 then target = came end
    if since > 1000 then
        -- The box stands in the way of the script, too
        local spot = since == 1001 and { 230, 90 } or INNER[target]
        emu:write32(game + at.player, spot[1] * 256)
        emu:write32(game + at.player + 4, spot[2] * 256)
        return 0
    end
    return walk(x, y, INNER[target][1], INNER[target][2])
end

local function rooms_cleared()
    local count = 0
    for room = 0, 9 do count = count + emu:read8(game + room_field(room, at.cleared)) end
    return count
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

local over, over_once, last_keys, story, well, start_map = false, false, 0, 0, 0, 0
local held = false
local places, at_room, burst, shattered, resumed = {}, -1, -100, -100, -100
local helped = 0
local stood, last_x, last_y = 0, 0, 0
local left_by_boss = 0
local lingered, near_x, near_y = 0, 0, 0           -- on a few pixels, also when it trembles between two crates
local last_missed, last_events = 0, 0
local black, ring_at = 0, nil
-- The worst cases of the acceptance, forced or waited for: waves of three in blue, green and black, all black ones falling at once, with a mage or, in the Krypta, a spider, in the Schwelle an alchemist, in every other room of both a bone thrower, four slimelets with a ring, four
-- ratlings with bags, four spiderlings with web balls, two warriors with piles of bones, the fullest pause
local FORCED = 1 << 5 | 1 << 7 | 1 << 8 | 1 << 9 | 1 << 10 | 1 << 11 | 1 << 12 | 1 << 13 | 1 << 19 | 1 << 22 | 1 << 23 | 1 << 24 | 1 << 27 | 1 << 28 | 1 << 29 | 1 << 30 | 1 << 32 | 1 << 33
local real_items, real_visited = 0, {}
local box_missed = 0
local boxed_once, opens = false, 0                 -- the game box, as if found in the first room
local quick, quick_done, quick_count = 0, {}, 0
local most_enemies, seen_ring, seen_thrown, burst_at, leapt, pause_frame = 0, false, {}, nil, false, 0
local function read_items() return emu:read32(game + at.items) | emu:read32(game + at.items + 4) << 32 end
local function write_items(items)
    emu:write32(game + at.items, items & 0xffffffff)
    emu:write32(game + at.items + 4, items >> 32)
end
local function on_frame()
    if over then return end
    frame = frame + 1
    local missed = emu:read32(probe + 12)
    if missed > last_missed then
        log:write(string.format("frame %d missed %d: events %x, room %d, named %d\n", frame, missed - last_missed, last_events,
            int(at.room), int(at.found_left)))
    end
    last_missed, last_events = missed, emu:read32(game + at.events)
    if last_events & 1 << 31 ~= 0 then
        broken = broken + 1
        shot("breaks" .. int(at.room))
        burst = frame
    end
    if emu:read32(game + at.events + 4) & 1 << 6 ~= 0 then shattered = frame end
    if frame == shattered + 6 then shot("cauldron" .. int(at.room)) end
    for _, age in ipairs({ 2, 8, 14, 24 }) do
        if frame == burst + age then shot("burst" .. age) end
    end
    if frame == resumed + 40 then shot("reset") end
    if int(at.found_left) == 100 then shot("named" .. frame) end
    local screen, mask = emu:read8(game + at.screen), 0
    rom_size = rom_size or emu:romSize()
    if emu:romSize() ~= rom_size then
        -- Somebody opened another ROM in this emulator, which is theirs now
        over = true
        emu:setKeys(0)
        io.open(dir .. "taken", "w"):close()
        return finish("another ROM was opened in this emulator")
    end
    local level = int(at.level)
    if burst_at and frame == burst_at + 12 then shot("thrown") end
    local leap = emu:read8(game + at.boss_attack) == 4 and int(at.boss_attacking) or 0
    if leap == 150 or leap == 135 or leap == 100 or leap == 28 or leap == 12 then shot("leap" .. leap) end
    if screen == 1 and not over_once and level ~= last_level and int(at.transition) == 0 and emu:read8(game + at.in_well) == 0 then
        if first_level > level then
            -- A shorter run on a later floor
            emu:write32(game + at.level, first_level - 1)
            emu:write8(game + at.climbs, 1)
            emu:write32(game + at.transition, 20)
            return
        end
        log:write(string.format("frame %d: floor %d\n", frame, level + 1))
        last_level, prepared, at_room = level, -1, -1
        taken = {}
        shot("start")
        start_map = level > 0 and 1 or 0
    end
    if frame % 1200 == 0 then
        local x, y = px(at.player)
        log:write(string.format("frame %d screen %d room %d layout %d player %d,%d staffs %d wave %d enemies %d pad %d keys %d\n",
            frame, screen, int(at.room), layout_of(int(at.room)), x, y, staffs(x, y), int(at.wave_left),
            select(3, nearest_enemy(x, y)), last_keys, int(at.keys)))
        log:flush()
    end
    local fighters = select(3, nearest_enemy(px(at.player)))
    if quick == 0 and screen == 1 and int(at.transition) == 0 and not quick_done[level * 10 + int(at.room)] and
            fighters >= (int(at.room) == boss_room() and 4 or math.min(2 + (int(at.wave_left) > 0 and 1 or 0), 3)) then
        -- A short pause in the fight of every room, through the debug menu and back: its texts need the most sprite tiles
        quick, quick_done[level * 10 + int(at.room)] = 1, true
        quick_count = quick_count + 1
    end
    if screen == 1 and not boxed_once and rooms_cleared() >= 1 then
        boxed_once, opens = true, 1
        write_items(read_items() | 1 << at.game_box)
    end
    if start_map > 0 then
        -- The map in the first room of every further floor, with the Dungeon Karte
        if start_map == 1 then
            real_items = read_items()
            write_items(real_items | 1 << at.map)
        elseif start_map == 40 then write_items(real_items) end
        mask = (start_map < 5 or start_map >= 30 and start_map < 34) and 1 << START or 0
        if start_map == 20 then shot("start_map") end
        start_map = start_map < 40 and start_map + 1 or 0
    elseif opens > 0 then
        -- Through the pause, whose first row it is with the item
        mask = opens < 5 and 1 << START or opens >= 30 and opens < 34 and 1 << A or 0
        if opens == 20 then shot("box_row") end
        if opens == 29 then box_missed = emu:read32(probe + 16) end
        opens = opens < 40 and opens + 1 or 0
    elseif quick > 0 then
        local keys = { START, UP, A, UP, UP, LEFT, B, START }
        mask = quick % 4 < 2 and 1 << keys[quick // 4 + 1] or 0
        if quick == 20 then shot("debug") end
        -- An item's text comes back as the menu goes
        if quick == 28 then emu:write32(game + at.found_left, 120) end
        if quick == 1 and level > 0 then shot("fight" .. int(at.room)) end
        quick = quick < 31 and quick + 1 or 0
    elseif (screen == 1 and pause_frame < 5 and rooms_cleared() >= 4) or screen == 2 then
        -- Pause in the middle of the run, look at the fullest map with every item, refuse a restart, then reset the room
        pause_frame = pause_frame + 1
        if pause_frame < 5 then mask = 1 << START end
        -- Before the pause screen is drawn
        if pause_frame == 1 then
            real_items = read_items()
            write_items((1 << at.item_count) - 1)
            for i = 0, at.room_count - 1 do
                real_visited[i] = emu:read8(game + room_field(i, at.visited))
                emu:write8(game + room_field(i, at.visited), 1)
            end
        elseif pause_frame == 40 then shot("pause")
        elseif pause_frame == 45 then
            write_items(real_items & ~(1 << at.game_box))
            emu:write32(game + at.choice, 0)
            for i = 0, at.room_count - 1 do emu:write8(game + room_field(i, at.visited), real_visited[i]) end
        elseif pause_frame >= 50 and pause_frame < 53 then mask = 1 << DOWN
        elseif pause_frame >= 56 and pause_frame < 59 then mask = 1 << A
        elseif pause_frame == 65 then shot("restart")
        elseif pause_frame >= 66 and pause_frame < 69 then mask = 1 << B
        elseif pause_frame >= 72 and pause_frame < 75 then mask = 1 << UP
        elseif pause_frame >= 78 and pause_frame < 81 then
            mask = 1 << A
            resumed = frame
        end
    elseif screen == 5 then
        -- The game box: its title, a room, its last skeleton struck, the next room, the menu, the end and away
        local open = int(at.box_shown)
        local presses = { [255] = A, [312] = A, [430] = START, [455] = A, [740] = A, [755] = A, [775] = START, [785] = UP, [795] = A, [805] = A,
            [1170] = START, [1180] = UP, [1190] = A, [1200] = DOWN, [1210] = A, [1520] = A, [1540] = A, [1560] = START, [1570] = DOWN, [1580] = A }
        for from, key in pairs(presses) do
            if open >= from and open < from + 4 then mask = 1 << key end
        end
        if open >= 332 and open < 345 or open >= 1225 and open < 1240 then mask = 1 << RIGHT end
        local shots = { [40] = "above", [120] = "comes", [245] = "title", [272] = "ready1", [280] = "ready2", [305] = "room", [316] = "sword", [360] = "slides", [420] = "next",
            [450] = "menu", [495] = "dead", [512] = "turn1", [520] = "turn2", [528] = "turn3", [640] = "lies", [700] = "over", [790] = "menu3", [802] = "debug",
            [900] = "boss", [950] = "bone1", [958] = "bone2", [1085] = "charge", [1150] = "dazed", [1330] = "walks", [1500] = "met" }
        if open == 10 then log:write(string.format("dissolving: missed %d frames\n", emu:read32(probe + 16) - box_missed)) end
        if open < 0 and open % 8 == 0 then shot("dissolve_" .. at.box_dissolve + open) end
        if open == 260 then box_missed = emu:read32(probe + 16) end
        if open == 830 then box_missed = emu:read32(probe + 16) end
        if open == 460 or open == 1160 then log:write(string.format("game box: missed %d frames\n", emu:read32(probe + 16) - box_missed)) end
        if shots[open] then shot("box_" .. shots[open]) end
        -- The pauses before the rooms are cut short
        -- The next room is one of the last with a maze, and the player walks and shoots there
        if open == 335 then emu:write16(game + at.box_rooms, 18) end
        if open >= 413 and open < 429 then mask = 1 << RIGHT | 1 << B end
        if open == 300 or open == 412 or open == 830 then emu:write16(game + at.box_ready, 0) end
        if open == 310 then
            for i = 0, 7 do emu:write8(game + at.box_skeletons + i * at.skeleton_size + at.skeleton_hits, i == 0 and 1 or 0) end
            for i, value in ipairs({ 2, 5, 0, 1 }) do emu:write8(game + at.box_skeletons + i - 1, value) end
        elseif open == 415 then
            -- The fullest picture: every heart, an up in the room, stats of two kinds
            for i, value in ipairs({ 5, 0, 2, 5 }) do emu:write8(game + at.box_ups + i - 1, value) end
            for i, value in ipairs({ 1, 3, 3, 5 }) do emu:write8(game + at.box_up + i - 1, value) end
            for i, value in ipairs({ 1, 7, 5 }) do emu:write8(game + at.box_heart + i - 1, value) end
            emu:write8(game + at.box_hearts, 6)
        elseif open == 330 or open == 1220 then
            for i, value in ipairs({ 13, 5, 0, 1 }) do emu:write8(game + at.box_player + i - 1, value) end
        elseif open == 470 then
            emu:write8(game + at.box_hearts, 0)
        end
    elseif screen == 0 then
        -- Left alone, so the story comes
        if frame == 100 then shot("title") end
        story = 0
    elseif screen == 4 then
        story = story + 1
        if story % 100 == 50 then shot("story" .. story) end
        -- Watched to its end the first time, skipped after the ending
        if over_once and story == 400 then mask = 1 << START end
    elseif over_once and screen == 1 then
        over = true
        finish("reached the ending and skipped the story after " .. frame .. " frames")
    elseif emu:read8(game + at.in_well) == 1 and int(at.transition) == 0 then
        -- Against the wall, a strike, then up the stairs
        well = well + 1
        if rooms_cleared() > 0 and not returned then
            returned = true
            well = 0
        end
        if returned and well == 30 then
            shot("well_again")
        end
        if well % 60 == 0 then shot("well" .. well) end
        if well == 150 and not over_once and not returned then
            log:write(string.format("in the well: highest load %d %%, mean %.1f %%\n", emu:read32(probe),
                emu:read32(probe + 4) / emu:read32(probe + 8)))
        end
        mask = well < 100 and 1 << DOWN or well < 160 and 1 << B or 1 << UP
    elseif screen == 1 and emu:read8(game + at.in_courtyard) == 1 then
        -- Across the courtyard, then every item at once in the ending
        local outside = int(at.outside)
        mask = outside < 90 and 1 << LEFT | 1 << DOWN or 1 << B
        if outside == 60 then shot("courtyard") end
        if outside == 350 then shot("white") end
        write_items((1 << at.item_count) - 1)
    elseif screen == 3 then
        pressed = pressed + 1
        -- With the barrel and the chestnut, both fly: every other shot is made the one, then the other
        for i = 0, at.max_shots - 1 do
            local base = game + at.shots + i * at.shot_size
            emu:write8(base + at.shot_harder, i % 2)
            emu:write8(base + at.shot_barrel, 1 - i % 2)
        end
        if pressed == 20 then shot("ending") end
        if pressed == 200 then
            shot("choice")
            local function value(i) return emu:read32(probe + 4 * i) end
            log:write(string.format("playing: highest load %d %% in room %d with %d enemy shots and events %x, mean %.1f %%, missed %d of %d frames\n",
                value(0), value(5), value(6), value(7), value(1) / value(2), value(3), value(2)))
            log:write(string.format("seen: %d enemies at once, ring among four slimelets %s, thrown among four helpers on floor 2 " .. tostring(seen_thrown[1]) .. ", on floor 3 " .. tostring(seen_thrown[2]) .. ", on floor 4 " .. tostring(seen_thrown[3]) .. ", pause %s and in " .. quick_count .. " fights\n", most_enemies,
                tostring(seen_ring), tostring(pause_frame >= 50)))
            log:write(string.format("crates: pushed in %d frames, %d broken, boxed in %s, at most %d frames from the door to the first enemy, jammed ones removed %d times\n",
                pushed, broken, tostring(boxed), longest_delay, helped))
            log:write(string.format("one-use items: %d used\n", uses - 1))
            log:write(string.format("hurt sound: played on %d of %d hits\n", hits_heard, hits))
            log:write(string.format("changing rooms or screens: missed %d frames\n", value(4)))
            log:write(string.format("most in use: %d of 240 sprites, %d of 1024 sprite tiles, %d of 16 sprite palettes\n",
                value(8), value(9), value(10)))
            over_once = true
            mask = 1 << START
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
        local standing, near = staffs(x, y)
        local fights_boss = room == boss_room()
        -- The worst case of the acceptance: three staffs with a fan of far shots that wave, bounce and pierce, some of them chestnuts and all swollen
        emu:write32(game + at.staffs_owned, 3)
        -- Barrels on every second floor, by the item too, or reading a book would bring them for a frame
        local barrel = 1 << 26
        write_items(read_items() & ~barrel | FORCED | (level % 2 == 1 and barrel or 0))
        -- and with every book read to the original's limits
        emu:write32(game + at.stats + at.fire_interval, 20)
        emu:write32(game + at.stats + at.range, 240 * 256)
        emu:write8(game + at.stats + at.fans, 1)
        emu:write8(game + at.stats + at.bounces, 1)
        emu:write8(game + at.stats + at.pierces, 1)
        emu:write8(game + at.stats + at.hits_harder, 1)
        emu:write8(game + at.stats + at.swells, 1)
        emu:write8(game + at.stats + at.grown, 1)
        emu:write8(game + at.stats + at.waves, 1)
        emu:write8(game + at.stats + at.wards, 1)
        -- Everybody hit burns, and two pictures of each fight show it flaring or not
        emu:write8(game + at.stats + at.ignites, 1)
        -- Shots seek and circle, and on every second floor they are barrels, at the most a fan of them every 80 frames
        emu:write8(game + at.stats + at.seeks, 1)
        emu:write8(game + at.stats + at.circles, 1)
        emu:write8(game + at.stats + at.barrels, level % 2)
        emu:write32(game + at.stats + at.fire_interval, level % 2 == 1 and 80 or 20)
        for i = 0, at.max_enemies - 1 do
            local base = game + at.enemies + i * at.enemy_size
            if emu:read8(base + at.enemy_state) == 2 then
                if emu:read8(base) == 5 and int(at.enemies + i * at.enemy_size + at.enemy_attack) == 1 then shot("bone" .. room) end
                if emu:read8(base) == 3 and int(at.enemies + i * at.enemy_size + at.enemy_attack) == 10 then shot("spit" .. room) end
                if room % 2 == 0 and not (ring_at and frame < ring_at + 4) then
                    -- Every other one burns or is poisoned for good, so both colours show, elsewhere the items do it
                    for _, status in ipairs({ base + (i % 2 == 0 and at.enemy_burning or at.enemy_poisoned), game + at.poisoned, game + at.boss_burning }) do
                        emu:write32(status, 100)
                        emu:write32(status + 4, 0)
                    end
                    if count >= 2 then shot("flashing" .. frame % 60 // 6) end
                end
                -- A bag every two seconds instead of ten
                if int(at.bag_wait) > 120 then emu:write32(game + at.bag_wait, 120) end
                if int(at.bag_left) == 20 then shot("bag") end
            end
        end
        -- Slowed and not in turn, so the player's own colours come and go
        if room % 2 == 1 and count > 0 then
            emu:write32(game + at.slowed, frame % 300 < 200 and 100 or 0)
            if frame % 300 == 45 or frame % 300 == 100 or frame % 300 == 250 then shot("slowed" .. room .. "_" .. frame % 300) end
        end
        -- Both friends at once, the eye on its round on the first floor
        emu:write8(game + at.skunk, 1)
        -- and, against a boss, all three staffs standing from the first frame to the last
        if fights_boss and emu:read8(game + at.boss) == 1 then
            for i = 0, 2 do
                local base = game + at.staffs + i * at.staff_size
                emu:write8(base, 1)
                emu:write32(base + at.staff_position, (100 + 60 * i) * 256)
                emu:write32(base + at.staff_position + 4, (i == 1 and 50 or 130) * 256)
                emu:write32(base + at.staff_position + 8, 3)
            end
            -- The helpers outlive them until four have been seen
            if not (level == 0 and seen_ring or seen_thrown[level]) then
                for i = 0, at.max_enemies - 1 do emu:write32(game + at.enemies + i * at.enemy_size + at.enemy_hit_points, 1 << 20) end
            end
        elseif fights_boss and emu:read8(game + at.boss) == 2 then
            for i = 0, 2 do emu:write8(game + at.staffs + i * at.staff_size, 0) end
        end
        -- In the Schwelle the wave of an alchemist and the troll hold out until a cauldron has broken
        if level == 3 then
            local alchemist = false
            for i = 0, at.max_enemies - 1 do
                local base = game + at.enemies + i * at.enemy_size
                alchemist = alchemist or emu:read8(base) == 4 and emu:read8(base + at.enemy_state) == 2
            end
            local holds = (fights_boss or alchemist) and not taken["cauldron" .. room]
            if holds or held then
                for i = 0, at.max_enemies - 1 do
                    emu:write32(game + at.enemies + i * at.enemy_size + at.enemy_hit_points, holds and 1 << 20 or 84)
                end
                if holds and fights_boss then emu:write32(game + at.boss_hit_points, 2000) end
            end
            held = holds
        end
        if count >= 3 then shot("wave" .. room) end
        if count >= 3 and not held and emu:read8(game + at.colour) == 5 and not taken["ring" .. room] and int(at.wave_left) == 0 then
            black = black + 1
            if black == 60 then
                for i = 0, at.max_enemies - 1 do
                    local base = game + at.enemies + i * at.enemy_size
                    if emu:read8(base + at.enemy_state) == 2 then
                        emu:write32(base + at.enemy_hit_points, 1)
                        emu:write32(base + at.enemy_burning, 100)
                        emu:write32(base + at.enemy_burning + 4, 88)
                    end
                end
                ring_at, black = frame, 0
            end
        end
        if ring_at and frame == ring_at + 50 then shot("ring" .. room) end
        fighting = count > 0
        if count > most_enemies then most_enemies = count end
        if int(at.wave_left) == 3 then
            emu:write32(game + at.costly, 2)
            emu:write8(game + at.costly_kind, level > 1 and room % 2 == 1 and 5 or level > 0 and level + 1 or 2)
            emu:write8(game + at.colour, 3 + (room + level) % 3)
            emu:write32(game + at.carriers, 7)
        end
        if level == 3 and int(at.wave_left) == 2 and emu:read8(game + at.waiting) == 1 then
            emu:write32(game + at.costly, 1)
            emu:write8(game + at.costly_kind, 4)
        end
        if fights_boss and int(at.boss_hit_points) < 300 then shot("boss") end
        local waiting = int(at.wave_left) > 0 and emu:read8(game + at.waiting) == 1
        if int(at.wave_left) > 0 and not waiting and not ex and count == 0 and not fights_boss then
            if delay == 0 and boxed and layout_of(room) == 6 and prepared == room then
                emu:write32(game + at.player, 160 * 256)
                emu:write32(game + at.player + 4, 90 * 256 + 128)
            end
            delay = delay + 1
        elseif delay > 0 then
            longest_delay = math.max(longest_delay, delay)
            delay = 0
        end
        for i = 0, at.max_obstacles - 1 do
            local px_now = int(obstacle(i))
            if room == at_room and movable(i) and px_now ~= places[i] then pushed = pushed + 1 end
            places[i] = px_now
        end
        at_room = room
        if waiting then
            mask = prepare(x, y, room)
            if since == 300 then shot("prepare" .. room) end
            local left = int(at.countdown)
            if left == 176 or left == 150 or left == 90 or left == 30 then shot("count" .. left) end
        elseif ex or int(at.wave_left) > 0 then
            if fights_boss and level > 0 and not seen_thrown[level] then
                -- Summon until all helpers live, then bags, web balls or the troll's piles among them
                local all, thrown = level == 3 and 2 or 4, level == 2 and 2 or 5
                emu:write32(game + at.boss_hit_points, 750)
                -- A leap that has begun goes on, as it lasts longer
                if int(at.boss_attacking) > 17 and int(at.boss_attacking) <= 32 then emu:write8(game + at.boss_attack, count >= all and thrown or 3) end
                if int(at.boss_attacking) == 18 then
                    -- Away from the boss, so they are seen flying
                    emu:write32(game + at.player, (px(at.boss_position) < 160 and 250 or 70) * 256)
                    emu:write32(game + at.player + 4, 110 * 256)
                end
                if int(at.boss_attacking) == 10 and emu:read8(game + at.boss_attack) == thrown and count >= all then
                    seen_thrown[level] = true
                    burst_at = frame
                end
            elseif fights_boss and level == 2 and not leapt and int(at.boss_attacking) == 0 then
                leapt = true
                emu:write8(game + at.boss_attack, 4)
                emu:write32(game + at.boss_attacking, 164)
            elseif fights_boss and level == 0 and not seen_ring then
                -- Summon until four slimelets live, then a ring among them
                emu:write32(game + at.boss_hit_points, 750)
                if int(at.boss_attacking) > 17 then emu:write8(game + at.boss_attack, count >= 4 and 1 or 3) end
                if int(at.boss_attacking) == 10 and emu:read8(game + at.boss_attack) == 1 and count >= 4 then
                    seen_ring = true
                    shot("ring")
                end
            elseif fights_boss then
                -- The boss is shot by hand: turn to it, then hold the direction
                local dx, dy = (ex or x) - x, (ey or y) - y
                if frame % 40 < 2 then
                    mask = math.abs(dx) >= math.abs(dy) and 1 << (dx < 0 and LEFT or RIGHT) or 1 << (dy < 0 and UP or DOWN)
                elseif frame % 40 > 3 then
                    mask = 1 << B
                end
            elseif standing < 3 and frame % 200 < 100 then
                -- Elsewhere the staffs fight, each a few steps from the last
                if near > 18 * 18 then mask = frame % 4 == 0 and 1 << A or 0
                else mask = walk(x, y, x < 160 and x + 24 or x - 24, 90) end
            else
                if standing == 3 then shot("staffs" .. room) end
                -- The sword helps: look at the nearest enemy and strike
                if ex and frame % 91 < 2 then
                    mask = math.abs(ex - x) >= math.abs(ey - y) and 1 << (ex < x and LEFT or RIGHT) or 1 << (ey < y and UP or DOWN)
                elseif ex and frame % 91 < 12 then
                    mask = 1 << B
                    if frame % 91 == 5 then shot("sword" .. room) end
                end
            end
        else
            local lx, ly = wanted(room)
            local target = not lx and (room == 0 and level == 0 and not returned and "down" or next_side(room))
            if lx then
                mask = walk(x, y, lx, ly)
                -- Once it is drawn
                left_by_boss = room == boss_room() and left_by_boss + 1 or 0
                if left_by_boss == 10 then shot("boss_item") end
                if emu:read8(game + room_field(room, at.chest)) > 0 then shot("chest" .. room) end
            elseif target then
                local inner = { left = { 24, 90 }, right = { 296, 90 }, up = { 160, 26 }, down = { 160, 154 } }
                local ix, iy = inner[target][1], inner[target][2]
                if math.abs(x - ix) <= 4 and math.abs(y - iy) <= 4 or x < 20 or x > 300 or y < 22 or y > 158 then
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
    -- Caught between crates on a slant: only walking straight pushes them
    local now_x, now_y = int(at.player), int(at.player + 4)
    stood = now_x == last_x and now_y == last_y and mask & 0xf0 ~= 0 and stood + 1 or 0
    last_x, last_y = now_x, now_y
    if stood > 20 then mask = mask & (stood % 80 < 40 and 0xcf or 0x3f) end
    if math.abs(now_x - near_x) > 6 * 256 or math.abs(now_y - near_y) > 6 * 256 or mask & 0xf0 == 0 then
        lingered, near_x, near_y = 0, now_x, now_y
    end
    lingered = lingered + 1
    if (stood == 200 or lingered == 600) and int(at.wave_left) == 0 then
        -- The wave is won, and the script finds no way around what was moved
        helped = helped + 1
        for i = 0, at.max_obstacles - 1 do
            if movable(i) then
                emu:write8(game + obstacle(i) + at.broken, 1)
                put_obstacle(i, -1000, -1000)
            end
        end
    end
    if stood == 3000 then
        over = true
        shot("stuck")
        finish("stuck in room " .. int(at.room))
    end
    if screen == 1 and int(at.transition) == 0 and fighting then
        -- A one-use item is always carried, and used now and then in the fight, each of the seven in turn
        local carried = emu:read8(game + at.carried)
        if carried == 0 then
            uses = uses + 1
            emu:write8(game + at.carried, 6 + uses % 7)
            emu:write8(game + at.found_kind, 6 + uses % 7)
            emu:write32(game + at.found_left, 180)
        elseif frame % 200 == 0 then
            mask = mask | 1 << R
            if carried == 10 then emu:write32(game + at.hearts, 1) end
            local lying = game + room_field(int(at.room), at.loot)
            if carried == 11 and emu:read8(lying) == 0 then
                -- Something for the glass ball to change, under the player
                emu:write8(lying, 1)
                emu:write32(lying + at.pickup_position, int(at.player))
                emu:write32(lying + at.pickup_position + 4, int(at.player + 4))
            end
        end
    end
    emu:setKeys(mask)
    last_keys = mask
    if frame == 60000 then
        over = true
        shot("stuck")
        finish("gave up in room " .. int(at.room))
    end
end

-- mGBA drops a callback that fails without a word, so the run would just stop
callbacks:add("frame", function()
    if over then return end
    local fine, message = pcall(on_frame)
    if not fine then
        over = true
        finish("the script failed: " .. message)
    end
end)
