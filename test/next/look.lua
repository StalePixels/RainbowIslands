-- A probe of pinesy-harness: presses keys and logs variables, for look.sh.
--   RAINBOW_MAP    the link map
--   RAINBOW_LOG    the file to write
--   RAINBOW_KEYS   "SECONDS:KEY[:FRAMES] ..." or nothing
--   RAINBOW_WATCH  "NAME[:LENGTH] ...": variables in main memory, twice a second
--   RAINBOW_LUA    a file with more code, which sees all that is here, or nothing
m = manager.machine
cpu = m.devices[":maincpu"]
mem = cpu.spaces["program"]
out = assert(io.open(os.getenv("RAINBOW_LOG"), "w"))
at = {}
for l in io.lines(os.getenv("RAINBOW_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xFFFF end
end
keys = {}
local fields, held, watch = {}, {}, {}
for _, port in pairs(m.ioport.ports) do
    for name, f in pairs(port.fields) do fields[name] = fields[name] or f end
end
for t, k, n in (os.getenv("RAINBOW_KEYS") or ""):gmatch("([%d.]+):([^:%s]+):?(%d*)") do
    keys[#keys + 1] = { tonumber(t), k, tonumber(n) or 5 }
end
for n, l in (os.getenv("RAINBOW_WATCH") or ""):gmatch("([%w_]+):?(%d*)") do
    watch[#watch + 1] = { n, assert(at[n], n), tonumber(l) or 1 }
end
function press(k, frames)
    for name, f in pairs(fields) do
        if name == k or name:sub(1, #k + 1) == k .. " " then
            f:set_value(1)
            held[#held + 1] = { f, frames }
            return
        end
    end
    out:write("no key ", k, "\n")
end
local last = 0
frame_sub = emu.add_machine_frame_notifier(function()
    local now = m.time:as_double()
    for i = #held, 1, -1 do
        held[i][2] = held[i][2] - 1
        if held[i][2] <= 0 then held[i][1]:clear_value() table.remove(held, i) end
    end
    while keys[1] and now >= keys[1][1] do press(keys[1][2], keys[1][3]) table.remove(keys, 1) end
    if each then each(now) end
    if now - last >= 0.5 then
        last = now
        out:write(string.format("%.1f pc=%04x", now, cpu.state["PC"].value))
        for _, w in ipairs(watch) do
            out:write(" ", w[1], "=")
            for i = 0, w[3] - 1 do out:write(string.format("%02x", mem:read_u8(w[2] + i))) end
        end
        out:write("\n")
        out:flush()
    end
end)
local more = os.getenv("RAINBOW_LUA")
if more and more ~= "" then assert(loadfile(more, "t", _ENV))() end
