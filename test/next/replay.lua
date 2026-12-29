-- For replay.sh: writes a record at the start of each round, life, pass and end of a life:
-- a letter, then the variables of `what`. replay.c reads the same.
local f = assert(io.open(os.getenv("RAINBOW_LOG") .. ".bin", "wb"))
local n, what = 0, {
    { at.keys, 5 }, { at.goal_row, 1 }, { at.shield, 1 }, { at.boss_hits, 1 }, { at.random_at, 2 }, { at.round_number, 1 }, { at.view_top, 1 }, { at.round_flags, 1 }, { at.lives, 1 },
    { at.phase, 1 }, { at.phase_time, 1 }, { at.water, 1 }, { at.digits, 8 }, { at.hero, 18 }, { at.rainbow, 66 },
    { at.bow_first, 1 }, { at.object_last, 1 }, { 0x4C80, 384 }, { 0x4E00, 96 }, { at.item, 140 }, { at.item_first, 1 },
    { 0x4000, 1024 }, { 0x4E60, 128 }, { at.bit_hero, 1 }, { at.bit_bow, 1 } }
local function record(letter, a)
    return mem:install_read_tap(a, a, letter, function()
        if cpu.state["PC"].value ~= a or not armed or (n == 0 and letter ~= "R") then return end
        armed = false
        if letter == "P" then before_pass() end
        f:write(letter)
        for _, w in ipairs(what) do f:write(mem:read_range(w[1], w[1] + w[2] - 1, 8)) end
        n = n + 1
    end)
end
-- main memory calls rules_window just before each of them: another bank has other code at their places
window_ = mem:install_read_tap(at.rules_window, at.rules_window, "window", function()
    if cpu.state["PC"].value == at.rules_window then armed = true end
end)
taps_ = { record("R", at.do_round_start), record("L", at.do_life_start), record("P", at.do_pass), record("E", at.do_life_end) }
-- RAINBOW_ROUND: the round to start with, from 0
local first = tonumber(os.getenv("RAINBOW_ROUND") or "0")
taps_[#taps_ + 1] = mem:install_read_tap(at.load_island, at.load_island, "first", function()
    if first and cpu.state["PC"].value == at.load_island then mem:write_u8(at.round_number, first) first = nil end
end)
-- RAINBOW_BOSS=1: the goal comes to him, nothing kills him, and the boss is soon weak. All of it is
-- written just before a pass, so replay.c takes it over with the keys.
local boss, passes = os.getenv("RAINBOW_BOSS") == "1", 0
function before_pass()
    if not boss then return end
    passes = passes + 1
    mem:write_u8(at.shield, 0xFF)
    if os.getenv("RAINBOW_ALL") == "1" then mem:write_u8(at.big_crystals, 0x7F) end
    if passes > 40 and mem:read_u8(at.round_flags) & 0x40 == 0 and mem:read_u8(at.hero + 7) == 0 then
        mem:write_u8(at.goal_row, mem:read_u8(at.hero + 3))
    end
    if passes > 450 and mem:read_u8(at.boss_hits) > 1 then mem:write_u8(at.boss_hits, 1) end
end
local seed, t = tonumber(os.getenv("RAINBOW_SEED") or "1"), 24
local function rnd(k) seed = (seed * 1103515245 + 12345) % 2147483648 return (seed >> 12) % k end
while t < tonumber(os.getenv("RAINBOW_LAST") or "80") do
    local len = 8 + rnd(50)
    local k = rnd(10)
    keys[#keys + 1] = { t, k < 4 and "l" or k < 7 and "k" or "z", len }
    if rnd(3) > 0 then keys[#keys + 1] = { t + rnd(8) / 50, "a", 4 + rnd(40) } end
    keys[#keys + 1] = { t + 0.2 + rnd(20) / 50, "SPACE", 6 }
    t = t + (len + 2) / 50
end
table.sort(keys, function(x, y) return x[1] < y[1] end)
