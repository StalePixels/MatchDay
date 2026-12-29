-- A probe for pinesy-harness, with probe.lua's MD_MAP, MD_LOG and MD_KEYS. It logs the time of the work in
-- each frame of a match, in video lines of 64 us: until the pass is done, until its pictures
-- are sent, and until all is ready.
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("MD_LOG"), "w"))
local address, keys = {}, {}
for l in io.lines(os.getenv("MD_MAP")) do
    local n, a = l:match("^(_[%w_]+)%s*= %$(%x+)")
    if not n then n, a = l:match("^%w+_c_(_made)%s*= %$(%x+)") end
    if n then address[n:sub(2)] = tonumber(a, 16) & 0xFFFF end
end
for l in (os.getenv("MD_KEYS") or ""):gmatch("[^;]+") do
    local a, b, r, k = l:match("(%d+) (%d+) (%d+) (%d+)")
    keys[#keys + 1] = { tonumber(a), tonumber(b), tonumber(r), tonumber(k) }
end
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
local frame, begin, pass, sent = 0, nil, nil, nil
local function now() return m.time:as_double() end
local function started()
    taps = {
        ports:install_read_tap(0x0000, 0xFFFF, "keys", function(a, v)
            if a & 0xFF ~= 0xFE then return end
            local d = 0
            for _, k in ipairs(keys) do
                if (a >> 8) & (1 << k[3]) == 0 and frame >= k[1] and frame < k[2] then d = d | 1 << k[4] end
            end
            return v & ~d
        end),
        mem:install_write_tap(address.frames, address.frames, "frame", function(_, v)
            if v & 0xFF == 1 then interrupt = now() end                 -- the interrupt
            if v & 0xFF == 0 then begin, pass, sent = interrupt, nil, nil end
        end),
        mem:install_write_tap(address.view_frames, address.view_frames, "pass", function() pass = now() end),
        mem:install_write_tap(address.ticks_run + 1, address.ticks_run + 1, "sent", function(_, v)
            if v & 0xFF == 0 and mem:read_u8(address.ticks_run) == 0 then sent = now() end
        end),
        mem:install_write_tap(address.made, address.made, "ready", function(_, v)
            if v & 0xFF ~= 1 or not begin then return end
            local t = now()
            if pass then
                out:write(string.format("W %.0f %.0f %.0f\n", (pass - begin) / 64e-6, ((sent or pass) - begin) / 64e-6, (t - begin) / 64e-6))
            else
                out:write(string.format("N %.0f\n", (t - begin) / 64e-6))
            end
            begin = nil
        end),
    }
end
done = emu.add_machine_frame_notifier(function()
    if not taps then
        if now() > 8 and mem:read_u16(address.frame_time) >= 900 and mem:read_u16(address.frame_time) < 1200 then local ok, e = pcall(started) if not ok then out:write(tostring(e), "\n") taps = {} end end
        return
    end
    frame = frame + 1
end)
stopped = emu.add_machine_stop_notifier(function() out:close() end)
