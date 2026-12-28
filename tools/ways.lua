-- Appended by tools/ways.sh to the lines that set dir, probe and seed. Jumps by the debug menu between the floors, the well,
-- the boss, the pause, a new run and a death in a drawn order, and looks whether the game still runs at the end.
local START, A, DOWN, UP, LEFT, RIGHT = 8, 1, 128, 64, 32, 16
local frame, queue, ways = 0, {}, 0
local last_count, last_change = 0, 0
math.randomseed(seed)

local function hold(keys, frames) queue[#queue + 1] = { keys, frames } end
local function key(k) hold(k, 2) hold(0, 6) end

local function debug(entry)
    key(START)
    hold(0, 8)
    for _ = 1, 3 do key(DOWN) end
    key(A)
    for _ = 1, entry do key(DOWN) end
end

local function next_way()
    ways = ways + 1
    local way = math.random(7)
    if way <= 2 then
        debug(3)
        for _ = 1, math.random(0, 3) do key(RIGHT) end
        key(A) hold(0, 100)
    elseif way == 3 then
        debug(0) key(A) hold(0, 60)
    elseif way == 4 then
        key(START) hold(0, 10) key(START) hold(0, 20)
    elseif way == 5 then
        -- Left alone with the boss until it has killed the player
        debug(0) key(A) hold(0, 1500)
    elseif way == 6 then
        -- Start anew in the pause: the question's second answer
        key(START) hold(0, 8) key(DOWN) key(A) key(DOWN) key(A) hold(0, 100)
    else
        -- A new run, up into the first floor, back down into the well and up again
        key(START) hold(0, 8) key(DOWN) key(A) key(DOWN) key(A) hold(0, 100)
        hold(UP, 130) hold(0, 60)
        hold(DOWN, 200) hold(0, 30) hold(UP, 130) hold(0, 40)
    end
end

callbacks:add("frame", function()
    frame = frame + 1
    if frame < 200 then return end
    if frame == 200 then key(START) hold(0, 60) end
    if #queue == 0 then next_way() end
    local step = queue[1]
    emu:setKeys(step[1])
    step[2] = step[2] - 1
    if step[2] <= 0 then table.remove(queue, 1) end

    -- The frames played, which stand still for good on Butano's error screen
    local count = emu:read32(probe + 8)
    if count ~= last_count then last_count, last_change = count, frame end
    if frame == 24000 then
        emu:screenshot(dir .. "end.png")
        local file = io.open(dir .. "log.txt", "w")
        file:write(string.format("seed %d: %s after %d ways\n", seed, frame - last_change < 600 and "still runs" or "STOPPED at frame " .. last_change, ways))
        file:close()
    elseif frame == 24060 then
        io.open(dir .. "done", "w"):close()
    end
end)
