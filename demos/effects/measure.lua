-- Shows every effect for a while, takes pictures and logs what it costs. measure.sh sets `dir`, `probe`, `wanted`, `clock`.
local COUNT, FRAMES = 13, 300
local frame, effect, since = 0, -1, 0
local log = io.open(dir .. "log.txt", "w")
local shots = { [0] = { 60 }, { 6, 14, 24 }, { 40 }, { 90 }, { 14, 28 }, { 20, 50 }, { 80 }, { 20, 33 }, { 18 }, { 60, 90 }, { 60 }, { 30 }, { 14, 28 } }
callbacks:add("frame", function()
    frame = frame + 1
    if frame < 20 or effect > COUNT then return end
    since = since + 1
    local t = emu:read32(clock)
    for _, at in ipairs(shots[effect] or {}) do
        if since > 10 and since < 200 and t == at then emu:screenshot(string.format("%s%02d_%03d.png", dir, effect + 1, at)) end
    end
    if since == FRAMES then
        local slot = effect < 0 and COUNT or effect
        local v = {}
        for i = 0, 6 do v[i] = emu:read32(probe + (slot * 8 + i) * 4) end
        log:write(string.format("%2d  highest %5.1f %%  mean %5.1f %%  missed %d  loop %d  sprites %d  tiles %d  palettes %d\n",
            effect + 1, v[0] / 100, v[1] / 100, v[2], v[3], v[4], v[5], v[6]))
        if v[4] == 0 then emu:screenshot(dir .. "error.png") effect = COUNT - 1 end
        effect, since = effect + 1, 0
        if effect == COUNT then
            effect = COUNT + 1
            log:close()
            io.open(dir .. "done", "w"):close()
            return
        end
        emu:write32(wanted, effect)
    end
end)
