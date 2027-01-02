// Cars: the card with five ratings (scan of a car, bonnet, at the wheel) compared with the player's cars, or with the cars looked at lately.
// The card of a car is made of the same bars as the card of a weapon, but the script makes them in another order: label, lowest, highest, value,
// from, to. The workshop writes them as for a weapon and draws its own differences: left alone.
// The five ratings are enough to know the model: no two land vehicles of the game have the same. With parts, they no longer match: the car looked at gives the name.
// A car the player owns is rated as it leaves the factory: the game only works out the parts of a car that is there.
#pragma once
#include "car_table.h"

enum CarList { MINE, SEEN, CARS_OFF, CAR_LISTS };
static const u32 CAR_LABELS[5] = {0x0968799F, 0x87FA1F00, 0x2094CFEC, 0x9701E5DC, 0x11122C71};
static const u32 CAR_ORDER[6] = {0x8, 0x14, 0x18, 0x10, 0x1C, 0x20};  // the fields told about each bar, in this order
static const u64 N_USING = 0xE5D157829F6B52FEULL, N_MODEL = 0x6DEF2C9A2589560CULL, N_MODEL_OF_KIT = 0x745232A5EAF4CDBFULL, N_CLASS = 0x295D8BE7A3545C70ULL;
struct CarRatings { int v[5]; };
static bool operator==(const CarRatings& a, const CarRatings& b) { return !memcmp(a.v, b.v, sizeof a.v); }
struct Rival { u64 id; std::string name; CarRatings r; };  // id: the model, or for a car seen with parts a number made of its ratings
struct SeenCar { Rival car; ULONGLONG at; };
struct CarCard { u64 bar[5], head, panel; int now[5], max[5]; int row, step; bool complete, applied, fresh; Bar want[5]; const CarModel* model; const CarModel* built; ULONGLONG at; };  // built: with parts, the model it was made from

static bool g_cars_on = true; static CarList g_car_list = MINE; static CarCard g_car = {};
static std::vector<const CarModel*> g_mine; static ULONGLONG g_mine_at = 0; static std::vector<SeenCar> g_seen_cars; static u64 g_last_driven = 0;
static u64 g_car_choice[2] = {0, 0}; static std::map<u64, u32> g_class;
static const ULONGLONG SEEN_FOR = 30 * 60000; static const size_t SEEN_MOST = 10;

static const CarModel* model_of(u64 key) { for (auto& c : CARS) if (key && c.model == key) return &c; return 0; }
static const CarModel* model_by(const int v[5]) { for (auto& c : CARS) if (!memcmp(c.v, v, sizeof c.v)) return &c; return 0; }
static u64 id_of(const CarCard& c) { if (c.model) return c.model->model; u64 h = 1; for (int v : c.now) h = h * 101 + v; return h; }

// ---- the player's cars, as the game keeps them (the way found by ViceGaragePics, MIT, see THIRD-PARTY.txt): the items of both characters'
// inventories that are cars give keys; the records of the cars give the kit of each key; the game gives the model of a kit. Read only.
static const u64 A_RECORD_COUNT = 0xA4B9C2C, A_RECORDS = 0xA4B9C30, A_INVENTORIES = 0xA922BD8, A_FIND_INVENTORY = 0xB44D50, A_ITEM_FROM = 0x6396700, A_ITEM_TO = 0x6396B00, A_CAR_PART = 0x655D0B0;
static void cars_under(u64 item, int depth, int& left, std::vector<u32>& keys) {
    u8 o[0x70]; if (!item || item & 7 || depth > 8 || --left < 0 || !peek(item, o, sizeof o)) return;
    const u64 kind = *(u64*)o - g_image, list = *(u64*)(o + 8), part = *(u64*)(o + 0x48); const u32 key = *(u32*)(o + 0x68); u32 n = *(unsigned short*)(o + 0x10);
    if (kind < A_ITEM_FROM || kind >= A_ITEM_TO) return;
    if (part == g_image + A_CAR_PART) { if (key && std::find(keys.begin(), keys.end(), key) == keys.end()) keys.push_back(key); return; }
    if (!list || !n) return; std::vector<u64> under(n); if (!peek(list, under.data(), n * 8ULL)) return;
    for (u64 u : under) cars_under(u, depth + 1, left, keys);
}
static u64 inventory_of(u32 who) {
    static int good = 0; if (!good) {
        u8 c[12]; u64 h = 0xCBF29CE484222325ULL; const bool read = peek(g_image + A_FIND_INVENTORY, c, sizeof c); for (u8 b : c) h = (h ^ b) * 0x100000001B3ULL;
        good = read && h == 0xEDE0EA357F57C2F0ULL ? 1 : -1; if (good < 0) say("cars: the function of the inventories is not the one expected, your cars are not read");
    }
    u64 all = 0; if (good < 0 || !get(g_image + A_INVENTORIES, &all) || !all) return 0;
    __try { return ((u64(*)(u64, u32))(g_image + A_FIND_INVENTORY))(all, who); } __except (EXCEPTION_EXECUTE_HANDLER) { good = -1; return 0; }
}
static void read_mine() {
    const ULONGLONG from = GetTickCount64(); g_mine_at = from; std::vector<u32> keys; std::vector<const CarModel*> found; if (!g_image) return;
    for (u32 who : {0xC0000002u, 0xC0000003u}) {  // one per character
        const u64 at = inventory_of(who); int left = 20000; u64 slot;
        for (u32 o = 0x10; at && o < 0x148; o += 8) if (get(at + o, &slot)) cars_under(slot, 0, left, keys);
    }
    u32 n = 0; u64 list = 0; int unknown = 0; std::string names;
    if (get(g_image + A_RECORD_COUNT, &n) && get(g_image + A_RECORDS, &list) && list && n <= 1000) for (u32 i = 0; i < n; i++) {
        u64 at = 0, model[2] = {}; u32 r[8]; if (!get(list + 8ULL * i, &at) || !peek(at, r, sizeof r) || std::find(keys.begin(), keys.end(), r[4]) == keys.end()) continue;  // +10h the key, +18h the kit
        const CarModel* m = r[6] && native(N_MODEL_OF_KIT, {r[6]}, model) ? model_of(model[0]) : 0; if (!m) { unknown++; continue; }
        if (std::find(found.begin(), found.end(), m) == found.end()) { found.push_back(m); if (names.size() < 350) names += std::string(names.empty() ? "" : ", ") + m->name; }
    }
    static std::string was = "?"; if (was != names) { was = names; say("cars: %d keys, %d models, %d without ratings, %d ms: %s", (int)keys.size(), (int)found.size(), unknown, (int)(GetTickCount64() - from), names.c_str()); }
    g_mine = found;
}
static u32 class_of(u64 model) { auto f = g_class.find(model); if (f != g_class.end()) return f->second; u64 r[2] = {}; const u32 k = native(N_CLASS, {model}, r) ? (u32)r[0] : 0xFFFFFFFF; say("cars: class %d for %016llX", (int)k, model); return g_class[model] = k; }  // in the tick only

// ---- what the card is compared with ----
// The last one driven, then those of the same class, then the best ones. The classes are asked in the tick, before.
static std::vector<Rival> rivals_in(const CarCard& c, CarList which) {
    std::vector<Rival> r; const u64 own = id_of(c); const ULONGLONG now = GetTickCount64();
    if (which == SEEN) { for (auto& s : g_seen_cars) if (s.car.id != own && now - s.at < SEEN_FOR) r.push_back(s.car); return r; }
    if (which != MINE) return r; std::vector<const CarModel*> v; for (auto m : g_mine) if (m->model != own) v.push_back(m);
    auto kind = [](u64 m) { auto f = g_class.find(m); return f == g_class.end() ? 0xFFFFFFFF : f->second; }; const u32 mine = kind(c.built ? c.built->model : own);
    auto rank = [&](const CarModel* m) { return m->model == g_last_driven ? 0 : mine != 0xFFFFFFFF && kind(m->model) == mine ? 1 : 2; };
    std::stable_sort(v.begin(), v.end(), [&](auto a, auto b) { const int x = rank(a), y = rank(b); return x != y ? x < y : a->road > b->road; });
    for (auto m : v) { Rival k = {m->model, m->name, {}}; memcpy(k.r.v, m->v, sizeof k.r.v); r.push_back(k); } return r;
}
// The list chosen; the other one when it is empty. CAR_LISTS: both are, nothing is shown.
static CarList list_for(const CarCard& c) {
    if (g_car_list != CARS_OFF && !rivals_in(c, g_car_list).empty()) return g_car_list;
    const CarList other = g_car_list == MINE ? SEEN : MINE; if (g_car_list != CARS_OFF) return rivals_in(c, other).empty() ? CAR_LISTS : other;
    return rivals_in(c, MINE).empty() && rivals_in(c, SEEN).empty() ? CAR_LISTS : CARS_OFF;
}
static CarList next_list(const CarCard& c) { CarList l = list_for(c); for (int i = 0; i < CAR_LISTS; i++) { l = (CarList)((l + 1) % CAR_LISTS); if (l == CARS_OFF || !rivals_in(c, l).empty()) break; } return l; }
static int chosen_car(CarList l, const std::vector<Rival>& r) { if (l < CARS_OFF) for (size_t i = 0; i < r.size(); i++) if (r[i].id == g_car_choice[l]) return (int)i; return 0; }

// ---- the bars ----
static bool car_bars_there(const CarCard& c) { for (int i = 0; i < 5; i++) { u64 h; u32 l; if (!get(c.bar[i], &h) || h != c.head || !get(c.bar[i] + 8, &l) || l != CAR_LABELS[i]) return false; } return true; }
static bool car_bars_of(u64 panel, u64 head, u64 out[5]) {  // as bars_of, for five; the last five: the script can leave older ones before
    u64 list, array; u32 n, step; if (!panel || !get(panel + 0x98, &list) || !get(list + 0x10, &n) || n < 5 || n > 64 || !get(list + 8, &array) || !get(array + 0x10, &step) || step < 8 || step > 64) return false;
    for (int i = 0; i < 5; i++) {
        const u64 at = array + 0x28 + (u64)(n - 5 + i) * step; u64 tries[2] = {0, 0}, h; u32 l; bool ok = false; if (get(at, &tries[0])) get(tries[0] + 8, &tries[1]);
        for (u64 b : tries) if (!ok && get(b, &h) && h == head && get(b + 8, &l) && l == CAR_LABELS[i]) { out[i] = b; ok = true; }
        if (!ok) return false;
    }
    return true;
}
static bool apply_car() {  // false: the bars are not where they were
    CarCard& c = g_car; if (!c.complete) return false; const CarList l = g_cars_on ? list_for(c) : CAR_LISTS; const bool on = l < CARS_OFF; if (!on && !c.applied) return true;
    Rival k = {}; if (on) { const auto r = rivals_in(c, l); k = r[chosen_car(l, r)]; }
    { u64 b[5]; if (car_bars_of(c.panel, c.head, b)) memcpy(c.bar, b, sizeof b); } if (!car_bars_there(c)) return false;
    Inside in; for (int i = 0; i < 5; i++) { c.want[i] = bar(c.now[i], on ? k.r.v[i] : c.now[i], c.max[i]); write_bar(c.bar[i], c.want[i]); }
    c.applied = on; return true;
}
static void on_car_field(u64 p) {  // in the hook: before the game takes a changed field into account
    CarCard& c = g_car; if (!g_cars_on) return; u32 label = 0; if (!(p & 7)) label = *(u32*)p;
    if (label) for (int r = 0; r < 5; r++) if (label == CAR_LABELS[r]) {
        if (!r) { const u64 panel = c.panel; c = {}; c.panel = panel; c.head = *(u64*)(p - 8); } else if (c.row != r - 1 || c.step != 6) { c.complete = false; c.row = -9; return; }  // not the card, or in another order
        c.bar[r] = p - 8; c.row = r; c.step = 1; return;
    }
    if (c.row < 0 || c.complete) { u64 b[5]; if (c.complete && !c.panel && !((p - 0xE8) & 7) && car_bars_of(p - 0xE8, c.head, b)) { c.panel = p - 0xE8; say("cars: card found at %p", (void*)c.panel); } return; }
    const u64 b = c.bar[c.row]; if (!b || p < b || p >= b + 0x38 || c.step >= 6) return;
    if (p != b + CAR_ORDER[c.step]) { c.row = -9; return; }  // the workshop
    if (++c.step < 6) return;
    c.now[c.row] = (int)lroundf(*(float*)(b + 0x20) * 10); c.max[c.row] = (int)lroundf(*(float*)(b + 0x18) * 10);
    if (c.row < 4) return; c.panel = 0;  // the fifth bar is not in its list yet: found with the next field
    c.model = model_by(c.now); c.complete = c.fresh = true; c.at = GetTickCount64(); apply_car();
}

// ---- is the card on screen, and where: from its first text up to the whole screen ----
static volatile LONG64 g_car_texts[TEXTS] = {}; static volatile LONG g_car_text_at = 0;
static void note_car_text(u64 text) { for (auto& t : g_car_texts) if ((u64)t == text) return; InterlockedExchange64(&g_car_texts[(u32)(InterlockedIncrement(&g_car_text_at) - 1) % TEXTS], (LONG64)text); }
static bool car_top_of(u64 text, float* top) {  // top: from the bottom of the screen, in 1080 lines; 0: shown, but the card is not told from the rest
    u8 o[0x160]; u32 label; u64 at = text; struct Box { float w, h, x, y; } box, boxes[DEEPEST]; int n = 0; u32 kinds[DEEPEST]; if (!get(text + 0x198, &label) || label != CAR_LABELS[0]) return false;
    for (; n < DEEPEST; ) {
        if (!peek(at, o, sizeof o) || !o[0x155]) return false; memcpy(&box, o + 0x118, sizeof box); kinds[n] = (u32)(*(u64*)o - g_image); boxes[n++] = box; at = *(u64*)(o + 0x70); if (at) continue;
        if (!(box.w >= 640 && box.w < 100000 && box.h >= 360 && box.h < 100000)) return false;
        const float unit = (std::min)(box.w / 1920, box.h / 1080); int card = n > CARD_AT && kinds[CARD_AT] == V_CARD ? CARD_AT : -1;
        if (card < 0) for (int i = 1; i < n; i++) if (boxes[i].w > 100 * unit && boxes[i].w < box.w * 0.45f && boxes[i].h > 100 * unit && boxes[i].h < box.h * 0.9f) card = i;  // the largest one that is still a part of the screen
        *top = card < 0 ? 0 : (box.h - boxes[card].y) / unit; if (!(*top > 150 && *top < 1040)) *top = 0;
        static int told = 0; static u64 was = 0; if (was != text && told < 12) { was = text; told++; std::string t; char b[80]; for (int i = 0; i < n; i++) { snprintf(b, sizeof b, " %X[%.0f %.0f %.0f %.0f]", kinds[i], boxes[i].w, boxes[i].h, boxes[i].x, boxes[i].y); if (t.size() < 400) t += b; } say("cars: on screen, card %d, top %.1f:", card, *top); say("%s", t.c_str()); }
        return true;
    }
    return false;
}
static bool car_shown(float* top) {
    static u64 last = 0; if (last && car_top_of(last, top)) return true;
    for (auto& x : g_car_texts) { const u64 t = (u64)x; if (t && t != last && car_top_of(t, top)) { last = t; return true; } } return false;
}

// ---- the tick ----
static const CarModel* g_looked = 0; static ULONGLONG g_looked_at = 0;  // the car looked at, on foot or not; 0: none, or not in the table
// One button, RB (Q): pressed, another car; held, another list. LB is not used: in the street the game answers it by closing the card (31/12/2026).
static const ULONGLONG HOLD = 450, SETTLE = 300;  // settle: opening the bonnet makes the game show its card for a moment; no lines for that
static bool car_button() {
    if (xinput_buttons() & XINPUT_GAMEPAD_RIGHT_SHOULDER) { g_from = "pad"; return true; }
    if (g_way_key) { g_from = "keyboard"; return true; }
    u64 a[2] = {}; if (native(N_PRESSED, {2, joaat("INPUT_GAME_MENU_TAB_RIGHT")}, a) && (a[0] & 1)) { g_from = "game"; return true; } return false;
}
static std::string car_way(CarList l, bool french) { static const char* const T[2][CAR_LISTS] = {{"My cars", "Seen lately", "Compare: off"}, {"Mes voitures", "Vues r\xC3\xA9" "cemment", "Comparer : non"}}; return T[french][l]; }
static void remember_seen(const CarCard& c) {
    const u64 id = id_of(c); g_seen_cars.erase(std::remove_if(g_seen_cars.begin(), g_seen_cars.end(), [&](const SeenCar& s) { return s.car.id == id; }), g_seen_cars.end());
    const char* const with = g_french ? " (modifi\xC3\xA9" "e)" : " (modified)";
    SeenCar s = {{id, c.model ? c.model->name : c.built ? std::string(c.built->name) + with : g_french ? "voiture modifi\xC3\xA9" "e" : "modified car", {}}, GetTickCount64()}; memcpy(s.car.r.v, c.now, sizeof c.now);
    g_seen_cars.insert(g_seen_cars.begin(), s); if (g_seen_cars.size() > SEEN_MOST) g_seen_cars.pop_back();
}
static void watch_driven(ULONGLONG now) {
    static ULONGLONG at = 0; if (now - at < 1000) return; at = now; u64 ped[2] = {}, car[2] = {}, m[2] = {};
    if (native(N_PED, {}, ped) && ped[0] && native(N_USING, {ped[0], ped[1], 0}, car) && (car[0] || car[1]) && native(N_MODEL, {car[0], car[1]}, m) && model_of(m[0])) g_last_driven = m[0];
}
// The game keeps a list of the cars the player has been close to, and gives the page of the ratings only for those when a car is aimed at. The car looked at
// is added to it, with the native the game's own script uses, before it is aimed at: its card then has the page of the ratings (R3), as for the player's cars.
// Only the last cars added here stay: the older ones are taken out again.
static const u64 N_PLAYER = 0x26A8372BB81C7A4FULL, N_FOCUS = 0xB845C964C7984C2EULL, N_KNOWN = 0xD77E69A98E3441C5ULL, N_SET_KNOWN = 0xB75562FC1AFDD722ULL; static const size_t KNOWN_MOST = 20;
// The game asks whether it knows a car once, when it makes the card, and never again for that card: added a moment too late, the car has no page of the
// ratings until it is looked at again (01/01/2027). So its question is hooked as well: on foot, the car is added just before the answer.
struct Call { u64* args; u64* result; int count; };  // what the game hands to the function of a native
typedef void (*Native)(Call*);
static const u64 R_KNOWN = 0x44FF800, A_SET_KNOWN = 0x4506440, A_IS_VEHICLE = 0x3C0D8E0, N_IS_VEHICLE = 0xA03313B33C26950BULL;
static const u8 S_KNOWN[14] = {0x56, 0x48, 0x83, 0xEC, 0x30, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x5C};
static Native g_ask_known = 0; static volatile LONG g_on_foot = 0; static SRWLOCK g_late_lock = SRWLOCK_INIT; static std::vector<std::pair<u64, u64>> g_late;  // the cars added in the hook, for the tick
static bool add_asked(const u64* a) {  // thread of the scripts
    u64 out[4] = {}, car[4] = {a[1], a[2]}, set[4] = {a[0], a[1], a[2], 1}; Call is = {car, out, 2}, add = {set, out, 4};
    ((Native)(g_image + A_IS_VEHICLE))(&is); if (!(out[0] & 0xFF)) return false; ((Native)(g_image + A_SET_KNOWN))(&add); return true;
}
static void my_ask_known(Call* c) {
    g_ask_known(c); if (g_inside || !g_on_foot || !g_cars_on || !c || !c->args || !c->result || (*c->result & 0xFF) || !(c->args[1] || c->args[2])) return;
    const std::pair<u64, u64> car = {c->args[1], c->args[2]}; if (!add_asked(c->args)) return; g_ask_known(c);
    AcquireSRWLockExclusive(&g_late_lock); if (g_late.size() < 64) g_late.push_back(car); ReleaseSRWLockExclusive(&g_late_lock);
}
static void hook_known() {  // after the others. Not possible: the cars are still added when they are looked at
    static int state = 0, tries = 0; static ULONGLONG next = 0; const vise_host_api_v1* h = g_host; const ULONGLONG now = GetTickCount64(); if (state || !h || !g_follow || now < next) return; if (!next) { next = now + 200; return; } next = now + 1000;
    u64 a = 0, b = 0, c = 0; if (!g_image || !get(g_image + R_KNOWN + 0x6F, &a) || a != N_KNOWN || !get(g_image + A_SET_KNOWN + 0x70, &b) || b != N_SET_KNOWN || !get(g_image + A_IS_VEHICLE + 0x50, &c) || c != N_IS_VEHICLE) { state = -1; say("cars: the question of the card is not followed: not the game expected"); return; }
    static vise_handle_t hook = {0, 0}; vise_hook_desc_v1 d = {}; d.size = sizeof d; d.target_rva = R_KNOWN; d.detour = (void*)my_ask_known; d.original = (void**)&g_ask_known; d.expected = S_KNOWN; d.expected_len = sizeof S_KNOWN;
    const vise_status_t r = h->register_hook(h->ctx, &d, &hook); if (r == VISE_ERR_UNAVAILABLE && ++tries < 30) return; state = r == VISE_OK ? 1 : -1; say("cars: the question of the card is %s: %s", state > 0 ? "followed" : "not followed", vise_status_name(r));
}
static void know_car(ULONGLONG now) {
    static std::vector<std::pair<u64, u64>> added; static u64 done[2] = {}, looked[2] = {}; static ULONGLONG at = 0; static int told = 0; if (now - at < 30) return; at = now;
    u64 player[2] = {}, ped[2] = {}, car[2] = {}, focus[32] = {}, m[2] = {}; const bool foot = native(N_PED, {}, ped) && ped[0] && native(N_USING, {ped[0], ped[1], 0}, car) && !car[0] && !car[1]; InterlockedExchange(&g_on_foot, foot);
    if (!native(N_PLAYER, {}, player)) return; auto keep = [&](u64 a, u64 b) { added.push_back({a, b}); if (added.size() > KNOWN_MOST) { native(N_SET_KNOWN, {player[0], added[0].first, added[0].second, 0}); added.erase(added.begin()); } };
    std::vector<std::pair<u64, u64>> late; AcquireSRWLockExclusive(&g_late_lock); late.swap(g_late); ReleaseSRWLockExclusive(&g_late_lock);
    for (auto& l : late) { const CarModel* x = native(N_MODEL, {l.first, l.second}, m) ? model_of(m[0]) : 0; if (told++ < 200) say("cars: card made for %s, added just before", x ? x->name : "a car out of the table"); keep(l.first, l.second); }
    if (!yes(N_FOCUS, {player[0], (u64)focus}) || !(focus[0] || focus[1])) return;
    if (focus[0] != looked[0] || focus[1] != looked[1]) { looked[0] = focus[0]; looked[1] = focus[1]; g_looked = native(N_MODEL, {focus[0], focus[1]}, m) ? model_of(m[0]) : 0; } g_looked_at = now;
    if (focus[0] == done[0] && focus[1] == done[1]) return;
    if (!foot) return;  // on foot only
    done[0] = focus[0]; done[1] = focus[1]; const CarModel* x = g_looked; if (!x) return;
    const bool was = yes(N_KNOWN, {player[0], focus[0], focus[1]}); if (!was) native(N_SET_KNOWN, {player[0], focus[0], focus[1], 1}); const bool is = was || yes(N_KNOWN, {player[0], focus[0], focus[1]});
    if (told++ < 200) say("cars: looking at %s, %s", x->name, was ? "already known to the game" : is ? "now known to the game" : "NOT taken by the game"); if (was || !is) return;
    keep(focus[0], focus[1]);
}
// The model of a car with parts. Looked at within a second and a half; at the wheel of another car, which of the two the card shows is not known: no name.
// Parts move a rating by some points (23 tenths seen on 01/01/2027): farther than 30, it is another car.
static const CarModel* built_from(const int v[5], ULONGLONG now) {
    u64 ped[2] = {}, car[2] = {}, m[2] = {}; const CarModel* x = g_looked_at && now - g_looked_at < 1500 ? g_looked : 0;
    if (native(N_PED, {}, ped) && native(N_USING, {ped[0], ped[1], 0}, car) && (car[0] || car[1])) { const CarModel* d = native(N_MODEL, {car[0], car[1]}, m) ? model_of(m[0]) : 0; if (g_looked_at && now - g_looked_at < 1500 && x != d) return 0; x = d; }
    if (x) for (int i = 0; i < 5; i++) if (abs(v[i] - x->v[i]) > 30) return 0; return x;
}
static bool cars_tick() {  // true: the card of a car is on screen, the weapons wait
    static bool held = true, was = false; static ULONGLONG gone = 0, opened = 0, pressed = 0; CarCard& c = g_car; const ULONGLONG now = GetTickCount64(); if (!g_cars_on || !g_hooked) return false; hook_known(); watch_driven(now); know_car(now);
    float top = 0; bool there = c.complete && car_shown(&top);
    if (c.complete && !there && g_follow < 0) there = now - c.at < 8000;  // not known: long enough to read it
    if (there) gone = 0; else if (was && c.complete) { if (!gone) gone = now; there = now - gone < 200; top = -1; }  // from one card to the next
    if (!there) { if (was) { was = false; hide_commands(); InterlockedExchange(&g_in_car, 0); say("cars: card closed, shown for %d ms%s", (int)(now - opened), xinput_buttons() & XINPUT_GAMEPAD_LEFT_SHOULDER ? ", LB down" : ""); } return false; }
    if (!was) { was = held = true; pressed = 0; opened = now; InterlockedExchange(&g_in_car, 1); InterlockedExchange(&g_way_key, 0); for (auto& k : g_key_hit) InterlockedExchange(&k, 0); g_wheel = false; InterlockedExchange(&g_in_wheel, 0); u64 v[2] = {}; if (native(N_LANGUAGE, {}, v)) g_french = (u32)v[0] == joaat("fr") || (u32)v[0] == joaat("fr-fr"); }
    if (c.fresh) {
        c.fresh = false; if (!g_mine_at || now - g_mine_at > 60000) read_mine(); c.built = c.model ? 0 : built_from(c.now, now); if (c.model || c.built) class_of((c.model ? c.model : c.built)->model); for (auto m : g_mine) class_of(m->model); remember_seen(c); const bool ok = apply_car();
        say("cars: card \"%s%s\" %d %d %d %d %d, panel %s, last driven %s%s", c.model ? c.model->name : c.built ? c.built->name : "unknown", c.built ? ", with parts" : "", c.now[0], c.now[1], c.now[2], c.now[3], c.now[4], c.panel ? "known" : "not known", model_of(g_last_driven) ? model_of(g_last_driven)->name : "none", ok ? "" : ", the bars moved: drawn at the next card");
    }
    CarList l = list_for(c); if (l == CAR_LISTS) { hide_commands(); return true; }
    u64 kb[2] = {}; const bool keyboard = native(N_KEYBOARD, {0}, kb) && (kb[0] & 1); const bool key = InterlockedExchange(&g_key_hit[WAY], 0) != 0, d = car_button(); bool next = false, list = false, ok = true;
    if (top >= 0 && g_y < 0) InterlockedExchange(&g_line_at, top > 0 ? lroundf((top + GAP) * 10) : 0);
    if (now - opened < SETTLE) { held = true; pressed = 0; return true; }
    if (d && !held) pressed = now; else if (d && pressed && now - pressed >= HOLD) { list = true; pressed = 0; } else if (!d) { next = pressed || (key && !held); pressed = 0; } held = d;
    std::vector<Rival> r = rivals_in(c, l); if (next && r.size() < 2) { next = false; list = true; }  // nothing else in this list
    if (list) {
        l = g_car_list = next_list(c); char n[2] = {(char)('1' + g_car_list), 0}; WritePrivateProfileStringA("WeaponCompare", "cars_list", n, g_ini);
        ok = apply_car(); say("cars: button (%s): %s%s", g_from, car_way(l, false).c_str(), ok ? "" : ", the bars moved: drawn at the next card");
    } else if (next) {
        const int i = (chosen_car(l, r) + 1) % (int)r.size(); g_car_choice[l] = r[i].id; ok = apply_car(); say("cars: button (%s): compared with %s, %d of %d%s", g_from, r[i].name.c_str(), i + 1, (int)r.size(), ok ? "" : ", the bars moved: drawn at the next card");
    }
    Line line[COMMANDS]; r = rivals_in(c, l); line[WAY] = {car_way(l, g_french) + (r.size() > 1 ? g_french ? " (maintenir)" : " (hold)" : ""), true}; if (l < CARS_OFF && !r.empty()) { const int i = chosen_car(l, r); line[WEAPON] = {against_text(r[i].name, i + 1, (int)r.size(), g_french), r.size() > 1}; }
    static bool sony = false; static ULONGLONG looked = 0; if (now - looked > 5000) { looked = now; sony = sony_pad(); }
    InterlockedExchange(&g_pad, keyboard ? KEYBOARD : sony ? PLAYSTATION : XBOX); InterlockedExchange64(&g_until, (LONG64)now + 500); set_lines(line); tell_script(); return true;
}
static void car_field(u64 p) { __try { on_car_field(p); } __except (EXCEPTION_EXECUTE_HANDLER) { static int n = 0; g_car.complete = g_car.applied = false; g_car.row = -9; if (n++ < 5) say("cars: error while reading a field"); } }
static bool safe_cars_tick() { __try { return cars_tick(); } __except (EXCEPTION_EXECUTE_HANDLER) { static int n = 0; g_car.complete = g_car.applied = false; InterlockedExchange(&g_in_car, 0); if (++n < 5) say("cars: error in the tick"); else g_cars_on = false; return false; } }
