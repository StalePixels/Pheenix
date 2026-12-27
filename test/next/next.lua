-- Runs in the Next, as a probe of pinesy-harness. It starts a game through the
-- keyboard ports, gives it keys and pokes by pass, and writes the state of each
-- pass as test/rules/original.lua does. test/next/next.py starts it.
--   PHEENIX_MAP     the link map of the NEX
--   PHEENIX_LOG, PHEENIX_LEVEL, PHEENIX_PASSES, PHEENIX_KEYS, PHEENIX_POKES
--                   as in original.lua
--   PHEENIX_CELLS   a pass to write the colours of all cells at
--   PHEENIX_SOUND   a file for the times of each change of the speaker
--   PHEENIX_FRAMES  a file for the time that each picture takes
--   PHEENIX_SPRITES a file for the sprites of each picture, and at its end the patterns
--   PHEENIX_60      the video goes to 60 Hz before the program starts
--   PHEENIX_CONTROLS  B, A or K: keyboard, AGF, Kempston; B without it
--   PHEENIX_FONT    G for the font of the ROM; S without it
--   PHEENIX_DEMO    no key, and the attract game
--   PHEENIX_RANDOM  a file for the table of random numbers
--   PHEENIX_SNAPS   passes to save a picture at
--   PHEENIX_SLOW    seconds between two answers
--   PHEENIX_HOLD    seconds to stay in the title before S; without it none
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("PHEENIX_LOG"), "w"))
local level = tonumber(os.getenv("PHEENIX_LEVEL") or "1")
local PASSES = tonumber(os.getenv("PHEENIX_PASSES") or "100")
local at = {}
for l in io.lines(os.getenv("PHEENIX_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local function get(n, o) return mem:read_u8(at[n] + (o or 0)) end
local function word(n) return get(n) | get(n, 1) << 8 end
local pokes, keys, snaps = {}, {}, {}
for p, a, v in (os.getenv("PHEENIX_POKES") or ""):gmatch("(%d+):(%x+)=(%x+)") do
    p = tonumber(p); pokes[p] = pokes[p] or {}
    table.insert(pokes[p], { tonumber(a, 16), tonumber(v, 16) })
end
for p, k in (os.getenv("PHEENIX_KEYS") or ""):gmatch("(%d+):(%S+)") do keys[tonumber(p)] = k end
for n in (os.getenv("PHEENIX_SNAPS") or ""):gmatch("%d+") do snaps[tonumber(n)] = true end
local function hex(a, b)
    local t = {}
    for i = a, b do t[#t + 1] = string.format("%02x", mem:read_u8(i)) end
    return table.concat(t)
end
local function sum()
    local h = 0
    for a = 0x5800, 0x5aff do h = (h * 31 + mem:read_u8(a)) & 0xffffffff end
    return h
end

local here, stage, pass, stopped, down = false, 0, 0, false, keys[0] or "-"
local since, question, answered
local demo = os.getenv("PHEENIX_DEMO")
local with = os.getenv("PHEENIX_CONTROLS") or "B"
port_tap = ports:install_read_tap(0x00fe, 0xfffe, "ports", function(a, v)
    if a & 0xff ~= 0xfe then return end
    if not here then
        if mem:read_u32(0x6514) ~= 0x30303030 or word("shown") == 0 or word("shown") > 5000 then return end
        here = true
        since = m.time:as_double()
        print("harness: the title at " .. since)
    end
    local row, bits = a >> 8, 0
    if demo then
        if mem:read_u8(0x66F3) == 1 then stage = 3 end
        return
    end
    if stage < 3 and m.time:as_double() - (answered or 0) < tonumber(os.getenv("PHEENIX_SLOW") or "0") then return v | 0x1f end
    local before = stage
    if stage == 0 then
        if row == 0xfd and m.time:as_double() - since >= tonumber(os.getenv("PHEENIX_HOLD") or "0") then
            bits = os.getenv("PHEENIX_FONT") == "G" and 0x10 or 2
            stage = 1
        end
    elseif stage == 1 then
        -- the question looks at this row first; the title does not
        if row == 0xbf then question = true end
        if question and row == ({ B = 0x7f, A = 0xfd, K = 0xbf })[with] then
            bits = ({ B = 0x10, A = 1, K = 4 })[with]
            stage = 2
        end
    elseif stage == 2 then
        if row == 0xf7 then bits = 1 << (level - 1); stage = 3 end
    elseif with == "K" then bits = 0
    elseif with == "A" then
        if row == 0xf7 then bits = down:find("L") and 0x10 or 0
        elseif row == 0xef then bits = (down:find("R") and 4 or 0) | (down:find("F") and 1 or 0) | (down:find("B") and 0x10 or 0) end
    elseif row == 0xfe then bits = (down:find("L") and 1 or 0) | (down:find("R") and 2 or 0)
    elseif row == 0x7f then bits = down:find("F") and 1 or 0
    elseif row == 0xbf then bits = down:find("B") and 1 or 0 end
    if stage ~= before then answered = m.time:as_double() end
    return (v | 0x1f) & ~bits
end)
stick_tap = ports:install_read_tap(0x001f, 0x001f, "stick", function(a, v)
    if not here or with ~= "K" or stage < 3 then return end
    return (down:find("L") and 2 or 0) | (down:find("R") and 1 or 0) | (down:find("F") and 16 or 0) | (down:find("B") and 4 or 0)
end)
local function finish()
    if stopped then return end
    stopped = true
    if os.getenv("PHEENIX_RANDOM") then
        local f = assert(io.open(os.getenv("PHEENIX_RANDOM"), "wb"))
        for i = 0, 255 do f:write(string.char(get("rnd_table", i))) end
        f:close()
    end
    if sprites_end then sprites_end() end
    out:write(string.format("END shown %d missed %d%s\n", word("shown"), word("missed"), get("sixty") == 1 and " at 60 Hz" or ""))
    out:close()
    m:exit()
end
pass_tap = mem:install_read_tap(at.pass_mark, at.pass_mark, "pass", function()
    if stopped or stage < 3 or cpu.state["PC"].value ~= at.pass_mark then return end
    if get("rnd_table", 0) == 0 and get("rnd_table", 1) == 0 then return end
    if mem:read_u8(0x66F3) == 1 and not demo then
        out:write("H " .. hex(0x6513, 0x6524) .. "\n")
        finish()
        return
    end
    out:write(string.format("%d %.7f %s %s %s %08x\n", pass, m.time:as_double(), hex(0x65DB, 0x65FA), hex(0x667D, 0x66F6),
        hex(0x6513, 0x6519), sum()))
    if pass == tonumber(os.getenv("PHEENIX_CELLS") or "-1") then
        for a = 0x5800, 0x5ae0, 32 do out:write("C " .. hex(a, a + 31) .. "\n") end
    end
    for _, p in ipairs(pokes[pass] or {}) do mem:write_u8(p[1], p[2]) end
    if snaps[pass] then m.video:snapshot() end
    pass = pass + 1
    down = keys[pass] or down
    if pass > PASSES then finish() end
end)
if os.getenv("PHEENIX_60") then
    local set = false
    hz_tap = emu.add_machine_frame_notifier(function()
        if set or m.time:as_double() < 7.2 then return end
        set = true
        local was = ports:read_u8(0x243b)
        ports:write_u8(0x243b, 5)
        ports:write_u8(0x253b, ports:read_u8(0x253b) | 4)
        ports:write_u8(0x243b, was)
    end)
end
-- each picture: the state, the pictures of the birds, and the sprites that are on
if os.getenv("PHEENIX_SPRITES") then
    local log = assert(io.open(os.getenv("PHEENIX_SPRITES"), "w"))
    local attributes, patterns = m.memory.shares[":sprites:attr_ram"], m.memory.shares[":sprites:pattern_ram"]
    sprites_tap = mem:install_write_tap(at.shown, at.shown, "sprites", function()
        if stopped or stage < 3 or mem:read_u8(0x66F5) == 1 then return end
        local t = {}
        for n = 0, 127 do
            if attributes:read_u8(8 * n + 3) & 0x80 ~= 0 then
                for i = 0, 3 do t[#t + 1] = string.format("%02x", attributes:read_u8(8 * n + i)) end
            end
        end
        if get("playing") == 0 then log:write(string.format("X %d %d\n", pass, #t // 4)) return end
        log:write(string.format("%d %s %s %s %s %s %d\n", pass, hex(0x65DD, 0x65FA), hex(0x667D, 0x66F6),
            hex(at.looks, at.looks + 14), hex(at.rings, at.rings + 39), table.concat(t) .. "-", get("between")))
    end)
    function sprites_end()
        local t = {}
        for i = 0, 16383 do t[#t + 1] = string.format("%02x", patterns:read_u8(i)) end
        log:write("P " .. table.concat(t) .. "\n")
        log:close()
    end
end
-- each picture: pass, time from the last picture to the end of the rules, to the
-- moment that everything is ready, in milliseconds; M for a frame without one
if os.getenv("PHEENIX_FRAMES") then
    local log = assert(io.open(os.getenv("PHEENIX_FRAMES"), "w"))
    local from, rules_end, reads, ready = 0, 0, 0, 0
    frames_1 = mem:install_write_tap(at.between, at.between, "between", function()
        rules_end, reads = m.time:as_double(), 0
    end)
    frames_2 = mem:install_read_tap(at.frames, at.frames, "frames", function()
        reads = reads + 1
        if reads == 2 then ready = m.time:as_double() end
    end)
    frames_3 = mem:install_write_tap(at.shown, at.shown, "shown", function()
        if stopped or stage < 3 then return end
        log:write(string.format("%d %.2f %.2f %d\n", pass, (rules_end - from) * 1000, (ready - from) * 1000, get("playing")))
        from = m.time:as_double()
    end)
    frames_4 = mem:install_write_tap(at.missed, at.missed, "missed", function()
        if stopped or stage < 3 then return end
        log:write(string.format("%d M M %d\n", pass, get("playing")))
        from = m.time:as_double()
    end)
end
if os.getenv("PHEENIX_SOUND") then
    local log, on = assert(io.open(os.getenv("PHEENIX_SOUND"), "w")), 0
    speaker_tap = ports:install_write_tap(0x00fe, 0xfffe, "speaker", function(a, v)
        if here and a & 1 == 0 and v & 16 ~= on then
            on = v & 16
            log:write(m.time:as_ticks(3500000), "\n")
        end
    end)
end
