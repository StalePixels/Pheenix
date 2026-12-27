-- The start-up is over and the game shows its title: pictures are counted, and
-- the score of the original is where the state is.
--   PHEENIX_MAP   the link map of the NEX
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local shown
for l in io.lines(os.getenv("PHEENIX_MAP")) do
    shown = shown or tonumber(l:match("^_shown%s+= %$(%x+) ;") or "", 16)
end
local done, first = false, nil
P = emu.add_machine_frame_notifier(function()
    if done or m.time:as_double() < 17 then return end
    first = first or mem:read_u16(shown)
    if m.time:as_double() < 18 then return end
    done = true
    local more = mem:read_u16(shown) - first
    local ok = more >= 45 and more <= 62 and mem:read_u32(0x6514) == 0x30303030
    print(string.format("harness: expect title, %d pictures in a second %s", more, ok and "MATCH" or "DIFFERENT"))
end)
