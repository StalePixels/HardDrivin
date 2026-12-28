-- A probe for look.sh: plays the game by its own state, and logs it.
-- HD_KEYS "TIME,KEY,LENGTH;..." and HD_SHOTS "TIME ..." count seconds from the start of the first race.
-- HD_POKES "TIME,NAME,OFFSET,VALUE;..." writes bytes. HD_PATH=1 steers along the path of the traffic.
-- HD_PAGES=1 takes a picture of each page before the race.
io.stdout:setvbuf("line")
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local A = {}
for l in io.lines(os.getenv("HD_MAP")) do
    local n, a = l:match("^(_[%w_]+)%s*= %$(%x+)")
    if n then A[n:sub(2)] = tonumber(a, 16) & 0xFFFF end
end
local ROWS = { Q = { 2, 1 }, W = { 2, 2 }, R = { 2, 8 }, A = { 1, 1 }, S = { 1, 2 }, O = { 5, 2 }, P = { 5, 1 }, L = { 6, 2 },
    ["1"] = { 3, 1 }, ["0"] = { 4, 1 }, SPACE = { 7, 1 }, ENTER = { 6, 1 } }
local fields = {}
for k, v in pairs(ROWS) do
    for tag, port in pairs(m.ioport.ports) do
        if tag:match("LINE" .. v[1] .. "$") then
            for _, f in pairs(port.fields) do if f.mask == v[2] then fields[k] = f end end
        end
    end
end
local function key(k, down) if down then fields[k]:set_value(1) else fields[k]:clear_value() end end
local keys, shots, pokes = {}, {}, {}
for t, k, d in (os.getenv("HD_KEYS") or ""):gmatch("([%d%.]+),(%w+),([%d%.]+)") do keys[#keys + 1] = { tonumber(t), k, tonumber(d) } end
for t in (os.getenv("HD_SHOTS") or ""):gmatch("[%d%.]+") do shots[#shots + 1] = tonumber(t) end
for t, n, o, v in (os.getenv("HD_POKES") or ""):gmatch("([%d%.]+),([%w_]+),(%d+),(%d+)") do pokes[#pokes + 1] = { tonumber(t), n, tonumber(o), tonumber(v) } end
local function u8(n, o) return mem:read_u8(A[n] + (o or 0)) end
local function i16(n, o) return mem:read_i16(A[n] + (o or 0)) end
local pages = os.getenv("HD_PAGES")
local from, base, since, last, pc0, p0 = nil, nil, 0, nil, 0, 0
local presses = { "SPACE", "1", "R", "SPACE", "Q" }
play_sub = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    if t < 9 or not A.pictures then return end
    local sp = cpu.state["SP"].value
    if sp < 0xBC00 or sp > 0xBFE0 then return end
    local n = mem:read_u16(A.pictures)
    if not from then
        if n == 0 or n > 20 then return end
        from = t since = t print("play: first page at", t)
    end
    if #presses > 0 then                        -- a key for each page
        local wait = pages and 3 or 2.2
        if #presses == 2 and pages then wait = 26 end
        local k = presses[1]
        if t > since + wait - 0.3 and not pc0b and pages then pc0b = true m.video:snapshot() print("page", k, t) end
        if t > since + wait then key(k, true) end
        if t > since + wait + 0.25 then key(k, false) table.remove(presses, 1) since = t pc0b = nil end
        return
    end
    if not base then
        if u8("race", 0) ~= 0 then return end
        base = t play_base = t print("play: race at", t)
    end
    t = t - base
    for _, k in ipairs(keys) do
        if t >= k[1] and t < k[1] + k[3] then key(k[2], true) elseif k[4] and t >= k[1] + k[3] then key(k[2], false) k[4] = nil end
        if t >= k[1] and t < k[1] + k[3] then k[4] = true end
    end
    for _, p in ipairs(pokes) do if t >= p[1] and not p[5] then p[5] = true mem:write_u8(A[p[2]] + p[3], p[4]) end end
    for i = #shots, 1, -1 do if t >= shots[i] then table.remove(shots, i) m.video:snapshot() print("shot", t) end end
    if math.floor(t) ~= last then
        last = math.floor(t)
        print(string.format("play: %d pictures %d x %d y %d z %d yaw %d speed %d rpm %d mode %d time %x:%02x crash %02x off %02x list %d sp %04x", last, (n - p0) & 0xFFFF,
            i16("drive"), i16("drive", 2), i16("drive", 4), u8("drive", 7), i16("speed_is"), i16("rpm_is"), u8("race"), u8("race", 5), u8("race", 4), u8("race", 2), 0,
            mem:read_u16(A.list_end or 0) - A.list, sp))
        p0 = n
    end
end)
