-- The script alone, with a made-up VISE and atlas. Put scripts/weapon_compare.luau in place of the line [script], then run the result with luau.exe.
local now, ticks, huds, handlers, emitted, drawn, atlas = 0, {}, {}, {}, {}, {}, nil
local vise: any = {
    log = function() end, time = { clock = function() return now end }, gameui = { game_atlas = function() return atlas end },
    on_tick = function(f) table.insert(ticks, f) end,
    events = { on = function(n, f) handlers[n] = f end, emit = function(n, p) emitted[n] = p end },
    ui = { on_hud = function(f) table.insert(huds, f) end, viewport_size = function() return 1920, 1200 end,
        draw_game_atlas = function(x, y, w, h, u, v) table.insert(drawn, { x = x, y = y, w = w, h = h, u = u }) end },
}
do
-- [script]
end
local function step(s) for _ = 1, s * 10 do now += 0.1; for _, f in ticks do f(0.1) end end end
local function frame() table.clear(drawn); for _, f in huds do f() end; return #drawn end
local tell = handlers["weapon_compare:command"]
step(3); tell('{"x":982,"lb":510.00,"rb":550.00,"l3":-1.00,"size":0.833}')
assert(frame() == 0 and emitted["weapon_compare:buttons"] == nil, "no picture of the game yet: nothing")
atlas = { width = 1000, height = 500, icons = { btn_a = { 0, 0, 40, 40 }, btn_lb = { 100, 0, 50, 36 }, btn_rb = { 200, 0, 50, 36 } } }
step(3); local e = emitted["weapon_compare:buttons"]; assert(e and math.abs(e.lb - 1.25) < 1e-6 and math.abs(e.rb - 1.25) < 1e-6, "says the widths")
tell('{"x":982,"lb":510.00,"rb":550.00,"l3":-1.00,"size":0.833}'); assert(frame() == 2, "both")
for _, d in drawn do assert(math.abs(d.x + d.w - 1885) < 2, "right end"); assert(math.abs(d.y + d.h / 2 - (d.u == 0.1 and 612 or 660)) < 2, "each on its line") end
tell({ x = 982, lb = -1, rb = 550, l3 = -1, size = 0.8333 }); assert(frame() == 1 and drawn[1].u == 0.2, "only RB")
assert(math.abs(drawn[1].h - 1200 * 0.0254 * 0.9) < 0.2, "the size of the game's")
assert(e.l3 == 0, "no L3 in this atlas: said, and the others still shown"); tell({ x = 982, lb = -1, rb = -1, l3 = 550, size = 0.8333 }); assert(frame() == 0, "L3 missing: nothing here")
tell({ x = 982, lb = -1, rb = 510, rb2 = 550, l3 = -1, size = 0.8333 }); assert(frame() == 2 and drawn[1].u == 0.2 and drawn[2].u == 0.2 and math.abs(drawn[1].y - drawn[2].y) > 40, "a car: RB on both lines"); tell({ x = 982, lb = -1, rb = 550, l3 = -1, size = 0.8333 }); assert(frame() == 1, "rb2 not said: one")
step(1); assert(frame() == 0, "no news: stops by itself")
print("script : OK")
