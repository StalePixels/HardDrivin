-- With play.lua: the time from each of some functions to the next one that runs, for each picture, in lines
-- of the display (312 are a frame at 50 Hz). HD_FROM and HD_TO are seconds of the race.
loadfile(os.getenv("HD_TESTS") .. "/play.lua")(...)
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local MARKS = { "rules_pass", "track_near", "picture_make", "scene_build", "matrix_down", "points_make", "points_level", "parts_make", "face_cut", "bars_fill", "hills_copy", "hills_tilt", "list_fill", "text_big", "panel_draw", "flip" }
local at, home, bank = {}, {}, 0      -- where each is, its bank, and the bank of the last far call
for l in io.lines(os.getenv("HD_MAP")) do
    local n, a = l:match("^_([%w_]+)%s*= %$(%x+)")
    if not n then n, a = l:match("^main_c__([%w_]+)%s*= %$(%x+)") end
    if n then at[n] = tonumber(a, 16) & 0xFFFF home[n] = tonumber(l:match('BANK_(%d+)') or '0') end
end
local FROM, TO = tonumber(os.getenv("HD_FROM") or "2"), tonumber(os.getenv("HD_TO") or "12")
local sum, count, most, what, since, begin, pictures, frames = {}, {}, {}, nil, nil, nil, 0, {}
local work, worst = 0, 0
costs_taps = {}
costs_sub = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    if #costs_taps == 0 and play_base and t > play_base + FROM then
        for n, o in pairs({ sp_far16 = 4, sp_far16_ptr = 6 }) do
            costs_taps[#costs_taps + 1] = mem:install_read_tap(at[n], at[n], n, function(a)
                if cpu.state["PC"].value == a then bank = mem:read_u8(cpu.state["SP"].value + o) // 2 end
            end)
        end
        for _, n in ipairs(MARKS) do
            if at[n] then
                costs_taps[#costs_taps + 1] = mem:install_read_tap(at[n], at[n], n, function(a)
                    if cpu.state["PC"].value ~= a or home[n] ~= 0 and home[n] ~= bank then return end
                    local now = m.time:as_double() * 50 * 312
                    if what then
                        local d = now - since
                        sum[what] = (sum[what] or 0) + d count[what] = (count[what] or 0) + 1
                        if what ~= "flip" then work = work + d else pictures = pictures + 1 if work > worst then worst = work end work = 0 end
                    end
                    what, since = n, now
                end)
            else print("costs: no " .. n) end
        end
    elseif play_base and t > play_base + TO and not costs_done then
        costs_done = true
        local all = 0
        for _, n in ipairs(MARKS) do
            if sum[n] then
                print(string.format("costs: %-14s %6.1f lines a picture, %5.1f times", n, sum[n] / pictures, count[n] / pictures))
                if n ~= "flip" then all = all + sum[n] / pictures end
            end
        end
        print(string.format("costs: work %.0f lines a picture, the most %.0f. %.1f pictures a second", all, worst, pictures / (TO - FROM)))
    end
end)
