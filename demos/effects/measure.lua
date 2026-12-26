-- Shows every variant for a while, takes a picture and logs what it costs. measure.sh sets `dir`, `probe`, `wanted`, `clock`.
local COUNTS, FRAMES = { 6, 5, 5, 5, 5, 4, 4, 4, 3 }, 150
local list, index, frame, since = { { -1, 72 } }, 1, 0, 0
for technique, count in ipairs(COUNTS) do
    for variant = 0, count - 1 do list[#list + 1] = { (technique - 1) * 8 + variant, (technique - 1) * 8 + variant } end
end
local log = io.open(dir .. "log.txt", "w")
callbacks:add("frame", function()
    frame = frame + 1
    if frame < 20 or index > #list then return end
    since = since + 1
    local asked, slot = list[index][1], list[index][2]
    if since > 10 and asked >= 0 and emu:read32(clock) == 40 then
        emu:screenshot(string.format("%s%d_%d.png", dir, asked // 8 + 1, asked % 8 + 1))
    end
    if since < FRAMES then return end
    local v = {}
    for i = 0, 6 do v[i] = emu:read32(probe + (slot * 8 + i) * 4) end
    log:write(string.format("%d.%d  highest %5.1f %%  mean %5.1f %%  missed %d  loop %d  sprites %d  tiles %d  palettes %d\n",
        asked // 8 + 1, asked % 8 + 1, v[0] / 100, v[1] / 100, v[2], v[3], v[4], v[5], v[6]))
    index, since = index + 1, 0
    if v[4] == 0 then
        emu:screenshot(dir .. "error.png")
        index = #list + 1
    end
    if index > #list then
        log:close()
        io.open(dir .. "done", "w"):close()
        return
    end
    emu:write32(wanted, list[index][1])
end)
