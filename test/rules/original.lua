-- Runs the original in a 48K Spectrum in MAME, from the bytes of the tape, and
-- writes the time and the state of each pass of the main loop.
--   PHEENIX_TAP     the tape            PHEENIX_LOG     the file to write
--   PHEENIX_LEVEL   1 to 5              PHEENIX_PASSES  how many passes
--   PHEENIX_POKES   "PASS:ADDRESS=VALUE ..." in hexadecimal but for PASS
--   PHEENIX_SNAPS   passes to save a picture at, with commas
--   PHEENIX_CELLS   a pass to write the colours of all cells at
--   PHEENIX_SOUND   a file for the time of each change of the speaker, in T-states
--   PHEENIX_TUNE    play the tune before wave 0
--   PHEENIX_DEMO    the attract game, and not a game of a player
--   PHEENIX_KEYS    "PASS:KEYS ...": what is down from this pass on, of L, R, F
--                   and B, or - for nothing
-- A line has the pass, the time in seconds, the birds, the variables, the score,
-- and a sum of the colours of all cells. At the end of a game comes a line H with
-- the score and the high score.
local out = assert(io.open(os.getenv("PHEENIX_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local f = assert(io.open(os.getenv("PHEENIX_TAP"), "rb"))
local tape = f:read("a"); f:close()
local level = tonumber(os.getenv("PHEENIX_LEVEL") or "1")
local PASSES = tonumber(os.getenv("PHEENIX_PASSES"))
local pokes, snaps = {}, {}
for p, a, v in (os.getenv("PHEENIX_POKES") or ""):gmatch("(%d+):(%x+)=(%x+)") do
    p = tonumber(p); pokes[p] = pokes[p] or {}
    table.insert(pokes[p], { tonumber(a, 16), tonumber(v, 16) })
end
for n in (os.getenv("PHEENIX_SNAPS") or ""):gmatch("%d+") do snaps[tonumber(n)] = true end
local keys = {}
for p, k in (os.getenv("PHEENIX_KEYS") or ""):gmatch("(%d+):(%S+)") do keys[tonumber(p)] = k end
local down = "-"
local pass, stopped = 0, false
local ports = cpu.spaces["io"]
local function sum()
    local h = 0
    for a = 0x5800, 0x5aff do h = (h * 31 + mem:read_u8(a)) & 0xffffffff end
    return h
end
local function hex(a, b)
    local t = {}
    for i = a, b do t[#t + 1] = string.format("%02x", mem:read_u8(i)) end
    return table.concat(t)
end
local function start()
    for i = 0, 7889 do mem:write_u8(0x5FD4 + i, tape:byte(634 + i)) end
    mem:write_u8(0x66F6, 0)                             -- the keyboard
    mem:write_u8(0x6527, 0x30 + level)
    mem:write_u8(0x6898, 10 - 2 * level)
    mem:write_u8(0x7DD9, 0); mem:write_u8(0x7DDA, 0); mem:write_u8(0x7DDB, 0)     -- no questions
    if not os.getenv("PHEENIX_TUNE") then mem:write_u8(0x74A7, 0xC9) end                          -- no tune
    cpu.state["SP"].value = 0x5FB0
    cpu.state["IY"].value = 0x5C3A
    cpu.state["PC"].value = os.getenv("PHEENIX_DEMO") and 0x7D6A or 0x7DD9
    -- the keyboard, whole rows at a time: CAPS SHIFT and Z, SPACE, ENTER
    K = ports:install_read_tap(0x00fe, 0xfffe, "keys", function(a, v)
        if a & 1 ~= 0 then return end
        local row, bits = a >> 8, 0
        if row == 0xfe then bits = (down:find("L") and 1 or 0) | (down:find("R") and 2 or 0)
        elseif row == 0x7f then bits = down:find("F") and 1 or 0
        elseif row == 0xbf then bits = down:find("B") and 1 or 0 end
        return (v | 0x1f) & ~bits
    end)
    down = keys[0] or "-"
    -- each pass adds one to the phase at 703A
    T = mem:install_write_tap(0x6695, 0x6695, "pass", function(_, v)
        local pc = cpu.state["PC"].value
        if not stopped and not os.getenv("PHEENIX_DEMO") and mem:read_u8(0x66F3) == 1 then
            out:write("H " .. hex(0x6513, 0x6524) .. "\n"); stopped = true; out:close(); m:exit() return end
        if stopped or v == 0xFF or pc < 0x703a or pc > 0x703c then return end
        out:write(string.format("%d %.7f %s %s %s %08x\n", pass, m.time:as_double(), hex(0x65DB, 0x65FA), hex(0x667D, 0x6694) .. string.format("%02x", v) .. hex(0x6696, 0x66F6),
            hex(0x6513, 0x6519), sum()))
        if pass == tonumber(os.getenv("PHEENIX_CELLS") or "-1") then
            for a = 0x5800, 0x5ae0, 32 do out:write("C " .. hex(a, a + 31) .. "\n") end
        end
        for _, p in ipairs(pokes[pass] or {}) do mem:write_u8(p[1], p[2]) end
        if snaps[pass] then m.video:snapshot() end
        pass = pass + 1
        down = keys[pass] or down
        if pass > PASSES then
            out:write("H " .. hex(0x6513, 0x6524) .. "\n"); stopped = true; out:close(); m:exit() end
    end)
end
-- each change of the speaker, in T-states
if os.getenv("PHEENIX_SOUND") then
    local log, on = assert(io.open(os.getenv("PHEENIX_SOUND"), "w")), 0
    S = ports:install_write_tap(0x00fe, 0xfffe, "speaker", function(a, v)
        if a & 1 == 0 and v & 16 ~= on and T then
            on = v & 16
            log:write(m.time:as_ticks(3500000), "\n")
        end
    end)
end
local frames = 0
F = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if frames == 100 then start() end
end)
