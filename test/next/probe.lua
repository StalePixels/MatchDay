-- A probe for pinesy-harness. It presses keys, saves pictures, and logs the match.
-- MD_MAP is the link map, MD_LOG the log. Times are frames since the first menu.
-- MD_KEYS   "FROM TO ROW BIT;..." row 0 is that of CAPS SHIFT, row 8 the Kempston joystick
-- MD_SHOTS  "FRAME FRAME ...": a PNG of the screen at each
-- MD_CHASE  1: the joystick goes after the ball while a match runs
-- MD_DUMP   "FRAME PAGE COUNT": those 8K pages to the file MD_LOG.ram
-- MD_POKES  "PASS OFFSET VALUE;..." a byte of `match` after a pass
-- The log has "P TICKS FRAME HEX" at the start of a half, and after each pass: the state in `match`. At its end it has how many
-- frames each picture stayed, and "PASS:FRAMES" for those that stayed longer than one.
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("MD_LOG"), "w"))
local address = {}
for l in io.lines(os.getenv("MD_MAP")) do
    local n, a = l:match("^(_[%w_]+)%s*= %$(%x+)")
    if n then address[n:sub(2)] = tonumber(a, 16) & 0xFFFF end
end
local match = assert(address.match)
local SIZE = tonumber(os.getenv("MD_SIZE") or "360")
local keys, shots, pokes = {}, {}, {}
for l in (os.getenv("MD_KEYS") or ""):gmatch("[^;]+") do
    local a, b, r, k = l:match("(%d+) (%d+) (%d+) (%d+)")
    keys[#keys + 1] = { tonumber(a), tonumber(b), tonumber(r), tonumber(k) }
end
for s in (os.getenv("MD_SHOTS") or ""):gmatch("%d+") do shots[tonumber(s)] = true end
for l in (os.getenv("MD_POKES") or ""):gmatch("[^;]+") do
    local p, o, v = l:match("(%d+) (%d+) (%d+)")
    pokes[tonumber(p)] = pokes[tonumber(p)] or {}
    table.insert(pokes[tonumber(p)], { tonumber(o), tonumber(v) })
end

local gaps, late, shown = {}, {}, nil
-- MD_60: the display at 60 Hz, before the program looks
if os.getenv("MD_60") == "1" then
    sixty = emu.add_machine_frame_notifier(function()
        if fast or m.time:as_double() < 8.2 then return end
        fast = true
        local old = ports:read_u8(0x243B)
        ports:write_u8(0x243B, 5)
        ports:write_u8(0x253B, ports:read_u8(0x253B) | 4)
        ports:write_u8(0x243B, old)
    end)
end
local frame, started, passes, chase = 0, false, 0, 0
local function down(row)
    local v = 0
    for _, k in ipairs(keys) do
        if k[3] == row and frame >= k[1] and frame < k[2] then v = v | 1 << k[4] end
    end
    if row == 8 then v = v | chase end
    return v
end
local function b(o) return mem:read_u8(match + o) end

local function start()
    started = true
    out:write("ROM ")
    for i = 0x500, 0x5FF do out:write(string.format("%02x", mem:read_u8(i))) end
    out:write("\n")
    taps = {
        ports:install_read_tap(0x0000, 0xFFFF, "keys", function(a, v)
            if a & 0xFF == 0xFE then
                local d = 0
                for row = 0, 7 do if (a >> 8) & (1 << row) == 0 then d = d | down(row) end end
                return v & ~d
            elseif a & 0xFF == 0x1F then
                return down(8)
            end
        end),
        ports:install_write_tap(0x303B, 0x303B, "picture", function(_, v)
            if v ~= 0 then return end
            local n = frame - (shown or frame)
            shown = frame
            if passes > 1 then gaps[n] = (gaps[n] or 0) + 1 end
            if n > 1 and passes > 1 then late[#late + 1] = passes .. ":" .. n end
        end),
        mem:install_write_tap(address.ticks_run + 1, address.ticks_run + 1, "pass", function(_, v)
            local before = ticks or 0
            ticks = (v & 0xFF) << 8 | mem:read_u8(address.ticks_run)
            if ticks ~= 0 then return end
            passes = passes + 1
            local t = {}
            for i = 0, SIZE - 1 do t[#t + 1] = string.format("%02x", b(i)) end
            out:write("P ", before, " ", frame, " ", table.concat(t), "\n")
            for _, p in ipairs(pokes[passes] or {}) do mem:write_u8(match + p[1], p[2]) end
        end),
    }
end

done = emu.add_machine_frame_notifier(function()
    if not started then
        if m.time:as_double() > 8 and mem:read_u16(address.frame_time) >= 900 and mem:read_u16(address.frame_time) < 1200 then start() end
        return
    end
    frame = frame + 1
    local df, dp, dn = (os.getenv("MD_DUMP") or ""):match("(%d+) (%d+) (%d+)")
    if df and frame == tonumber(df) then
        local f = io.open(os.getenv("MD_LOG") .. ".ram", "wb")
        for p = tonumber(dp), tonumber(dp) + tonumber(dn) - 1 do f:write(pinesy.ram_read(0x40000 + p * 0x2000, 0x2000)) end
        f:close()
    end
    if shots[frame] then m.video:snapshot() out:write("SHOT ", frame, "\n") end
    if os.getenv("MD_CHASE") and frame % 5 == 0 then
        chase = math.random(0, 9) == 0 and 16 or 0
        local o = tonumber(os.getenv("MD_CHASE_AT") or "0")
        chase = chase | (math.random(0, 3) == 0 and 1 << math.random(0, 3) or 1)
    end
end)
stopped = emu.add_machine_stop_notifier(function()
    for n, c in pairs(gaps) do out:write("GAP ", n, " frames: ", c, "\n") end
    out:write("LATE ", table.concat(late, " "), "\n")
    out:close()
end)
