-- After replay.lua, in one file: how many frames of play had no new picture ready. A frame that is
-- far from any picture (another round, a message) is not play and does not count.
local gap, pictures, late, longest, ended = 99, 0, 0, 0, false
speed_ = mem:install_read_tap(at.send_step, at.send_step, "s", function()
    if cpu.state["PC"].value ~= at.send_step then return end
    if mem:read_u8(at.sends_ready) == 0 then gap = gap + 1 return end
    pictures = pictures + 1
    if gap < 10 then late, longest = late + gap, math.max(longest, gap) end
    gap = 0
end)
local old = each
function each(now)
    if old then old(now) end
    if ended or now < tonumber(os.getenv("RAINBOW_LAST") or "80") - 1 then return end
    ended = true
    out:write(string.format("SPEED %d pictures, %d frames without a new one, at most %d together\n", pictures, late, longest))
end
