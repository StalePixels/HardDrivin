-- With play.lua: steers along the path of the traffic, as a player would, and logs gates and laps.
-- HD_AT=n puts the car at node n of the path when the race starts. HD_SPEED: the speed to hold.
local pinesy = ...
loadfile(os.getenv("HD_TESTS") .. "/play.lua")(...)
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local A = {}
for l in io.lines(os.getenv("HD_MAP")) do
    local n, a = l:match("^(_[%w_]+)%s*= %$(%x+)")
    if n then A[n:sub(2)] = tonumber(a, 16) & 0xFFFF end
end
local PATH = 0x40000 + 55 * 0x2000 + 0x1282     -- page 55, the original's 0x7282
local path
local function word(o) local v = path:byte(o + 1) + 256 * path:byte(o + 2) return v > 32767 and v - 65536 or v end
local function node(i) i = i % 362 local o = 9 * i return word(o), word(o + 2), word(o + 4), path:byte(o + 8) end
local FIELDS = {}
for k, v in pairs({ Q = { 2, 1 }, A = { 1, 1 }, O = { 5, 2 }, P = { 5, 1 }, SPACE = { 7, 1 } }) do
    for tag, port in pairs(m.ioport.ports) do
        if tag:match("LINE" .. v[1] .. "$") then for _, f in pairs(port.fields) do if f.mask == v[2] then FIELDS[k] = f end end end
    end
end
local function key(k, d) if d then FIELDS[k]:set_value(1) else FIELDS[k]:clear_value() end end
local target, best, last, HOLD = 1, 0, "", tonumber(os.getenv("HD_SPEED") or "190")
local function put16(a, v) v = math.floor(v) & 0xFFFF mem:write_u8(a, v & 255) mem:write_u8(a + 1, v >> 8) end
local started
lap_sub = emu.add_machine_frame_notifier(function()
    if not play_base then return end
    local d, r = A.drive, A.race
    path = path or pinesy.ram_read(PATH, 362 * 9)
    if not started and m.time:as_double() > play_base + 1 then
        started = true
        local n = tonumber(os.getenv("HD_AT") or "")
        if n then
            local x, y, z, w = node(n)
            target = n
            put16(d, x) put16(d + 2, y - 90) put16(d + 4, z) mem:write_u8(d + 7, w)
            put16(d + 10, HOLD * math.sin(w * math.pi / 128)) put16(d + 14, HOLD * math.cos(w * math.pi / 128))
            put16(d + 21, HOLD) put16(d + 23, 7000)
        end
    end
    local x, z, w = mem:read_i16(d), mem:read_i16(d + 4), mem:read_u8(d + 7) + mem:read_u8(d + 9) / 256
    local near = 1e12
    for i = target - 3, target + 12 do
        local nx, _, nz = node(i)
        local q = (nx - x) ^ 2 + (nz - z) ^ 2
        if q < near then near = q best = i end
    end
    target = best
    local speed = mem:read_i16(d + 21)
    local nx, _, nz = node(best + 1 + (speed > 150 and 1 or 0))
    local a = (math.atan(nx - x, nz - z) * 128 / math.pi - w) % 256
    if a > 128 then a = a - 256 end
    local want = math.max(-100, math.min(100, a * 9))
    local steer = mem:read_i8(d + 20)
    key("P", steer < want - 15) key("O", steer > want + 15)
    key("Q", speed < HOLD) key("A", speed > HOLD + 40 or math.abs(a) > 8 and speed > 130)
    local s = string.format("gate %02x won %d mode %d crash %s", mem:read_u8(r + 9), mem:read_u8(r + 25), mem:read_u8(r), mem:read_u8(r + 2) > 0 and "yes" or "no")
    if s ~= last then last = s print(string.format("lap: %.1f node %d %s lap %x:%02x.%02x", m.time:as_double() - play_base, best, s, mem:read_u8(r + 15), mem:read_u8(r + 14), mem:read_u8(r + 13))) end
end)
