--!nonstrict
-- Weapon & Vehicle Compare: draws the game's own pictures of LB, RB and L3 at the end of the commands shown by
-- plugins\weapon_compare.asi. VISE reads the pictures from the game. Without this script the plugin draws plain ones.

local HEIGHT = 30.5 -- of a round button, for a screen of 1080 lines (as in the pause menu)
local NAMES = { lb = "btn_lb", rb = "btn_rb", l3 = "btn_l3" }

local icons: any = nil -- lb, rb, l3: { u1, v1, u2, v2, width / height, height against a round button }
local shown: any = { x = 0, lb = -1, rb = -1, rb2 = -1, l3 = -1, size = 0, at = -1 }
local wait, beat = 0, 0

local function number_of(p: any, name: string): number
    if type(p) == "table" then return tonumber(p[name]) or -1 end
    return tonumber(string.match(tostring(p), '"' .. name .. '"%s*:%s*([%d%.%-]+)')) or -1
end

vise.events.on("weapon_compare:command", function(p) -- thousandths of the screen; -1: not shown
    shown.x, shown.size, shown.at = number_of(p, "x") / 1000, number_of(p, "size") / 1000, vise.time.clock()
    for k in NAMES do
        shown[k] = number_of(p, k) / 1000
    end
    shown.rb2 = number_of(p, "rb2") / 1000 -- RB on both lines: the card of a car
end)

local function look()
    local g = vise.gameui
    if type(g) ~= "table" or type(g.game_atlas) ~= "function" or type(vise.ui.draw_game_atlas) ~= "function" then return end
    local ok, a = pcall(g.game_atlas)
    if not ok or type(a) ~= "table" or type(a.icons) ~= "table" then return end
    local round = a.icons.btn_a
    if round == nil then return end
    local found = {}
    for k, name in NAMES do
        local r = a.icons[name]
        if r == nil and k ~= "l3" then return end
        if r ~= nil then
            found[k] = { r[1] / a.width, r[2] / a.height, (r[1] + r[3]) / a.width, (r[2] + r[4]) / a.height, r[3] / r[4], r[4] / round[4] }
            vise.log(string.format("weapon_compare: the game's picture of %s is ready (%d x %d, a round button is %d)", k, r[3], r[4], round[4]))
        end
    end
    icons = found
end

vise.on_tick(function(dt: number)
    wait -= dt
    if icons == nil and wait <= 0 then
        wait = 1
        look()
    end
    beat -= dt
    if icons ~= nil and beat <= 0 then
        beat = 1
        vise.events.emit("weapon_compare:buttons", { lb = icons.lb[5] * icons.lb[6], rb = icons.rb[5] * icons.rb[6], l3 = icons.l3 and icons.l3[5] * icons.l3[6] or 0 })
    end
end)

vise.ui.on_hud(function()
    if icons == nil or vise.time.clock() - shown.at > 0.5 then return end
    local w, h = vise.ui.viewport_size()
    local function draw(i: any, y: number)
        if y >= 0 and shown.size > 0 then
            local ih = h * shown.size * HEIGHT * i[6]
            local iw = ih * i[5]
            vise.ui.draw_game_atlas(math.floor(w * shown.x - iw + 0.5), math.floor(h * y - ih / 2 + 0.5), iw, ih, i[1], i[2], i[3], i[4], 1, 1, 1, 1)
        end
    end
    for k, i in icons do
        draw(i, shown[k])
    end
    draw(icons.rb, shown.rb2)
end)
