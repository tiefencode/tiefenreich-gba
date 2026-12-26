-- Presses buttons by chance for a while, to find crashes: the demo's clock must still run at the end.
local frame, mask, frozen, last, missed = 0, 0, 0, -1, 0
callbacks:add("frame", function()
    frame = frame + 1
    if frame == 20 then emu:write32(wanted, 0) end
    if frame < 30 or frame > 20000 then return end
    if frame % 25 == 0 then
        mask = math.random(0, 15) << 4
        local press = math.random(0, 9)
        if press < 4 then mask = mask | 1 << 8 elseif press == 4 then mask = mask | 1 << 9
        elseif press == 5 then mask = mask | 1 elseif press == 6 then mask = mask | 2 end
        if math.random(0, 3) > 0 then mask = mask & 0xf2 end
    end
    emu:setKeys(frame % 25 < 12 and mask or mask & 0xf0)
    local now = emu:read32(clock)
    frozen = now == last and frozen + 1 or 0
    last = now
    if frozen > 60 or frame == 20000 then
        local log = io.open(dir .. "log.txt", "w")
        log:write(frozen > 60 and "stopped at frame " or "fine until frame ", frame, "\n")
        log:close()
        emu:screenshot(dir .. "end.png")
        io.open(dir .. "done", "w"):close()
        frame = 20001
    end
end)
