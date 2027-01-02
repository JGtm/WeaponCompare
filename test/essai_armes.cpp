// Outside the game: a made-up VISE, inventory and shop script. The script part copies what the game's does, field by field.
//   essai_armes.exe weapon_compare.asi xinput1_4.dll
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "../src/vise.h"
#include "../src/rating.h"
#include "../src/variants.h"
typedef unsigned char u8; typedef unsigned u32; typedef unsigned long long u64;
static int bad = 0, done = 0; static void check(const std::string& n, bool ok) { done++; printf("%s : %s\n", ok ? "OK    " : "ECHEC ", n.c_str()); fflush(stdout); if (!ok) bad++; }
typedef u64 (*Changed)(void*, u64, const u32*, u32); typedef u64 (*Effects)(u32, u64, u32);

// ---- memory of the script ----
static u8* obj(size_t n = 0x140, u64 head = 0x1400001000ULL) { u8* o = (u8*)_aligned_malloc(n, 16); memset(o, 0, n); *(u64*)o = head; return o; }
template <class T> static T& at(u8* o, int f) { return *(T*)(o + f); }
template <class T> static u8* array(const std::vector<T>& v) { u8* a = obj(0x28 + v.size() * sizeof(T) + 16); at<u32>(a, 8) = at<u32>(a, 0xC) = (u32)v.size(); at<u32>(a, 0x10) = sizeof(T); if (!v.empty()) memcpy(a + 0x28, v.data(), v.size() * sizeof(T)); return a; }

// ---- items: pistols P1 (sold with part A) and P2 (parts B, C; default part D), rifle R ----
enum : u32 { P4 = 0xA0F6D6A7, P3 = 0x5875B5DC, P1 = 0xB46F4EFE, P1_PRESET = 0x80C910BE, P2 = 0x5694B416, P2_PRESET = 0xF454B5BA, R1 = 0x1CDD313E, R2 = 0x201, R3 = 0x202, T1 = 0x203, PA = 0x101, PB = 0x102, PC = 0x103, PD = 0x104, OFF_PART = 0x105, AMMO = 0x106, SKIN = 0x0CB1AC53 };  // AMMO: the stock model; SKIN: a variant of P2 in the table
static std::map<u32, Ratings> g_effects = {{P1, {{42, 50, 84, 40}}}, {PA, {{0, 2, 0, 4}}}, {P2, {{50, 46, 80, 46}}}, {PD, {{5, 2, 0, 0}}}, {PB, {{0, 6, 0, 0}}}, {PC, {{5, 0, -5, 0}}}, {OFF_PART, {{30, 30, 30, 30}}}, {R1, {{70, 60, 40, 80}}}, {P3, {{40, 42, 85, 38}}}, {P4, {{48, 50, 82, 42}}}, {AMMO, {{0, 0, 0, 0}}}, {SKIN, {{0, 0, 0, 0}}}, {R2, {{48, 78, 56, 70}}}, {R3, {{50, 60, 58, 62}}}, {T1, {{10, 40, 90, 20}}}};
static std::map<u32, std::string> g_names = {{P1, "FF-50"}, {P2, "Duke 1922"}, {R1, "Laird 350"}, {P3, "Klose K17"}, {P4, "Girardi ES9"}, {R2, "Mediator"}, {R3, "Duke 556"}, {T1, "Taser X26"}};
// The game's texts: "does this label exist" as in the game, with its lock and the function that finds the words. Words set by another mod: g_shown.
static std::map<u32, std::string> g_shown; static int g_locked = 0, g_unlocked_reads = 0; static bool g_reads_fail = false;
static void text_lock(void* t) { if (*(u32*)t != 0x7E475) g_unlocked_reads++; g_locked++; } static void text_unlock(void*) { g_locked--; }
static const char* text_words(u64* table, u32 label, bool) {
    if (g_locked != 1 || *table != 0xFFFFFFFF00000000ULL) g_unlocked_reads++; if (g_reads_fail) *(volatile int*)8 = 1;
    auto s = g_shown.find(label); if (s != g_shown.end()) return s->second.c_str(); auto f = g_names.find(label); return f == g_names.end() ? 0 : f->second.c_str();
}
static u8* g_code = 0;
// The shelves of the shops, as the game keeps them: a list, its shelves, their items. Pistols and the taser together; R1 and R3 on one shelf, R2 on another; P4 is sold nowhere.
static u64 kept(const std::vector<u64>& v) { u64* p = new u64[v.size()]; memcpy(p, v.data(), v.size() * 8); return (u64)p; }
static u64 shelf(u32 id, const std::vector<u32>& items, const std::vector<u64>& shelves = {}) {
    u32* own = new u32[items.size() * 6 + 1](); for (size_t i = 0; i < items.size(); i++) own[i * 6] = items[i];
    return kept({id, 0, 0, kept(shelves), shelves.size() | 0xBEEF0000, (u64)own, items.size() | 0xBEEF0000});  // the size kept in the next two bytes is not the count
}
static u64 g_lists[4] = {}; static void game_shelves(bool known) {
    static const u8 F[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x05, 0, 0, 0, 0, 0x48, 0x85, 0xC0, 0x75, 0x1F}; u8* f = g_code + 0x3E9BF10 - 0x1CD5270; memcpy(f, F, sizeof F); if (!known) f[0] = 0xE9;
    u8* at = g_code + 0x300; *(int*)(f + 14) = (int)(at - f) - 18; *(u64*)at = (u64)g_lists;
    const u64 all = shelf(0x11A918CA, {}, {shelf(0xF9E83DE3, {P1, P2, P3, T1}), shelf(0x5E35092A, {R1, R3}), shelf(0xE87F1D88, {R2})});
    g_lists[2] = kept({5, kept({shelf(6, {P1, R1, R2, R3})}), 1, 0, 0, 0xE7D23526, kept({all}), 1, 0, 0}); g_lists[3] = 2;
}
static vise_status_t VISE_CALL image(void*, vise_target_image_info_v1* i) { i->base_address = (u64)g_code - 0x1CD5270; return VISE_OK; }
static void game_code(bool known) {
    static const u8 E[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8D, 0x3D, 0, 0, 0, 0, 0x89, 0xCE, 0x48, 0x89, 0xF9, 0xE8, 0, 0, 0, 0, 0x48, 0xB8, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0x48, 0x8D, 0x4C, 0x24, 0x28, 0x89, 0xF2, 0x41, 0xB0, 0x01, 0x48, 0x89, 0x01, 0xE8, 0, 0, 0, 0, 0x48, 0x85, 0xC0, 0x48, 0x89, 0xF9, 0x0F, 0x95, 0xC3, 0xE8, 0, 0, 0, 0};
    g_code = 0x1CD5270 + (u8*)VirtualAlloc(0, 0xB000000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); memcpy(g_code, E, sizeof E); *(u32*)(g_code + 0x200) = 0x7E475; if (!known) g_code[0] = 0xE9;
    auto to = [](u32 at, u32 there) { *(int*)(g_code + at) = (int)there - (int)at - 4; }; auto far_jump = [](u32 at, void* f) { g_code[at] = 0x48; g_code[at + 1] = 0xB8; *(void**)(g_code + at + 2) = f; g_code[at + 10] = 0xFF; g_code[at + 11] = 0xE0; };
    to(0x0A, 0x200); to(0x14, 0x100); to(0x30, 0x120); to(0x3E, 0x140); far_jump(0x100, (void*)text_lock); far_jump(0x120, (void*)text_words); far_jump(0x140, (void*)text_unlock);
}
struct Own { u32 item; std::vector<Own> parts; bool on = true; u32 slot = 0; bool trunk = false; }; static std::vector<Own> g_own;
static bool g_french = true; static float g_speed = 0; static bool g_stick = false, g_other = false, g_l3 = false; static u32 g_hand = 0; static int g_wrong = 0; static bool g_equipped = true, g_no_data = false, g_holder = true, g_words = true;
#pragma pack(push, 1)
struct Record { u64 guid[2]; u32 item; u8 a[0x10]; u32 slot; u8 on; u8 b[0xF]; u32 children; u8 c[4]; };
#pragma pack(pop)
static void record(const Own* o, u64 out) { Record r = {}; r.guid[0] = (u64)o; r.guid[1] = 1; r.item = o->item; r.slot = o->slot; r.on = o->on; r.children = (u32)o->parts.size(); memcpy((void*)out, &r, sizeof r); }

static Effects h_effects = 0; static Changed h_notify = 0; static int g_registry_of_game;
static u64 real_effects(u32 item, u64 out, u32) {  // one effect per rating: id = item << 3 | rating
    std::vector<u32> v; auto f = g_effects.find(item); if (f != g_effects.end()) for (u32 i = 0; i < 4; i++) if (f->second.v[i]) v.push_back((u32)f->first << 3 | i);
    static std::map<u32, u8*> kept; u8*& a = kept[item]; if (!a) a = array(v); *(u64*)out = (u64)a; return f != g_effects.end();
}
static int g_lost = 0;  // calls that do not reach the game as they should
static const u32 FIELD = 0x3E97B7D7; static u64 real_notify(void* r, u64, const u32* what, u32 phase) { if (r != &g_registry_of_game || (phase == 2 && *what != FIELD)) g_lost++; return 0x1234; }
static void notify(void* f) { if (h_notify(&g_registry_of_game, (u64)f, &FIELD, 2) != 0x1234) g_lost++; }

static vise_event_fn g_event; static std::string g_told; static int icon(const char* n) { const size_t a = g_told.find("\"" + std::string(n) + "\":"); return a == std::string::npos ? -2 : atoi(g_told.c_str() + a + strlen(n) + 3); }  // where the script draws LB, RB and L3
static vise_status_t VISE_CALL sub(void*, vise_str_view_t n, vise_event_fn f, void*, vise_handle_t* h) { if (std::string(n.data, n.len) == "weapon_compare:buttons") g_event = f; *h = {92, 1}; return VISE_OK; }
static vise_status_t VISE_CALL emit(void*, vise_str_view_t n, vise_str_view_t p, uint32_t) { if (std::string(n.data, n.len) == "weapon_compare:command") g_told.assign(p.data, p.len); return VISE_OK; }
static void script() { const char p[] = "{\"lb\":1.4,\"rb\":1.4,\"l3\":1.1}"; g_event(0, {}, {p, sizeof p - 1}); }  // the script of the mod is there
static vise_tick_fn g_tick; static vise_hud_fn g_hud; static vise_key_fn g_key; static bool g_keyboard = false; static int g_drawn = 0, g_drawn_y = 0, g_pictures = 0;
static vise_status_t VISE_CALL reg_hud(void*, vise_hud_fn f, void*, vise_handle_t* h) { g_hud = f; *h = {90, 1}; return VISE_OK; }
static vise_status_t VISE_CALL reg_key(void*, vise_key_fn f, void*, vise_handle_t* h) { g_key = f; *h = {91, 1}; return VISE_OK; }
static uint32_t VISE_CALL canvas(void*, uint32_t, uint32_t) { return ++g_pictures; }
static int g_empty = 0; static int32_t VISE_CALL fill(void*, uint32_t, const uint8_t* p, size_t n, uint32_t pitch) { g_empty = 0; for (int x = (int)pitch / 4 - 1; x >= 0; x--, g_empty++) for (size_t y = 0; y < n / pitch; y++) if (p[y * pitch + x * 4 + 3] > 128 && p[y * pitch + x * 4] > 128) return 1; return 1; }  // empty columns on the right of the last picture made
static float g_wide = 1920, g_high = 1200, g_top = 590, g_card = 690;  // the screen; where the lines may be: above the card and its button R3
static int32_t VISE_CALL picture(void*, uint32_t, float x, float y, float w, float h, float, float, float, float) { const int m = (int)(y + h / 2); if (g_drawn && abs(m - g_drawn_y) < h) g_drawn = -9; if (x > 0 && x + w <= g_wide && y >= g_top && y + h <= g_card) g_drawn++; if (g_drawn == 1) g_drawn_y = m; return 1; }  // one over the other, or on the card (capture of 27/12: it starts at 690, with its pages): not drawn
static void VISE_CALL drop(void*, uint32_t) {}
static bool command() { vise_draw_api_v1 d = {}; d.size = sizeof d; d.viewport_width = g_wide; d.viewport_height = g_high; d.create_canvas = canvas; d.update_canvas = fill; d.draw_canvas = picture; d.destroy_canvas = drop; g_drawn = 0; g_hud(0, &d); return g_drawn > 0; }  // is the command on screen
static int g_refuse = 1; typedef u64 (*Refresh)(u64, u64); static Refresh h_text = 0; static bool g_follows = true; static int g_refreshed = 0; static u64 real_refresh(u64, u64 how) { g_refreshed++; return how + 7; }
static vise_status_t VISE_CALL reg_tick(void*, vise_tick_fn f, void*, vise_handle_t* h) { g_tick = f; *h = {1, 1}; return VISE_OK; }
static vise_status_t VISE_CALL unreg(void*, vise_handle_t) { return VISE_OK; }
struct KnownCall { u64* args; u64* result; int count; }; typedef void (*Known)(KnownCall*); static Known h_known = 0; static void real_known(KnownCall* c);  // the game's question about a car, when it makes a card
static vise_status_t VISE_CALL reg_hook(void*, const vise_hook_desc_v1* d, vise_handle_t* h) {
    if (g_refuse-- > 0) return VISE_ERR_UNAVAILABLE;
    if (d->target_rva == 0x1517F60) { h_notify = (Changed)d->detour; *d->original = (void*)real_notify; } else if (d->target_rva == 0x3E9DE50) { h_effects = (Effects)d->detour; *d->original = (void*)real_effects; } else if (d->target_rva == 0xB85300 && g_follows && d->expected_len == 19 && d->expected[0] == 0x41) { h_text = (Refresh)d->detour; *d->original = (void*)real_refresh; } else if (d->target_rva == 0x44FF800 && d->expected_len == 14) { h_known = (Known)d->detour; *d->original = (void*)real_known; } else return VISE_ERR_INVALID_ARG;
    static u32 n = 2; *h = {++n, 1}; return VISE_OK;
}
static std::map<u32, int> g_kept;  // the actions kept from the game, and how many times
static u64 g_focus = 0, g_which = 15; static std::vector<u64> g_known; static int g_set = 0; static u64 g_driving = 0; static std::map<u32, u64> g_kits; static std::map<u64, u32> g_classes;  // the car the player drives; the model of each kit; the class of each model
static std::set<u64> g_animals; static int g_bad_known = 0;
static void real_known(KnownCall* c) { if (c->count != 3 || c->args[0] != 3) g_bad_known++; *c->result = std::count(g_known.begin(), g_known.end(), c->args[1]); }
static void real_set_known(KnownCall* c) { if (c->count != 4 || c->args[0] != 3 || c->args[3] != 1 || std::count(g_known.begin(), g_known.end(), c->args[1])) g_bad_known++; g_known.push_back(c->args[1]); }
static void real_is_vehicle(KnownCall* c) { *c->result = !g_animals.count(c->args[0]); }
static bool ask_known(u64 which) { u64 a[3] = {3, which, 16}, r = 0; KnownCall c = {a, &r, 3}; h_known(&c); return r != 0; }
static vise_status_t VISE_CALL invoke(void*, u64 id, vise_native_ctx_v1* c) {
    c->return_count = 4; memset(c->returns, 0, sizeof c->returns); u64* a = c->args; u64& r = c->returns[0];
    switch (id) {
        case 0x23AA44196C86419FULL: r = h_effects((u32)a[0], a[1], 0); break;  // VISE calls the function of the game: through our own hook
        case 0x635B9DBEC306DF1DULL: notify((void*)a[0]); break;
        case 0xD802E54030D2C9F2ULL: { static const u32 T[4] = {0x274FD2E4, 0x923A16FE, 0x0E0EA75B, 0x1D7F9A9E}; u32* e = (u32*)a[1]; const u32 k = (u32)a[0] & 7; e[0] = (u32)a[0]; e[1] = T[k]; for (auto& f : g_effects) if ((f.first << 3 | k) == (u32)a[0]) e[2] = f.second.v[k]; r = 1; break; }
        case 0x2398539F4790833DULL: { static std::map<u32, u8*> kept; u8*& q = kept[(u32)a[0]]; if (!q) q = array<u64>({0x6226C76700000001ULL, 0x7318683200000000ULL | (u32)a[0]}); ((u64*)a[1])[2] = (u64)q; r = g_names.count((u32)a[0]); break; }
        case 0x5649534554584C47ULL: { auto f = g_names.find((u32)a[0]); if (g_words && f != g_names.end()) { strcpy_s((char*)a[1], a[2], f->second.c_str()); r = f->second.size(); } break; }
        case 0xA30CCB4C6C838EE9ULL: r = g_names.count((u32)a[0]); break;
        case 0xAE6600DA1235EB35ULL: r = a[0] == R1 || a[0] == R2 || a[0] == R3 ? 77 : a[0] == T1 ? 88 : 55; break;
        case 0x5908565E92A7BEBFULL: { static u8 *p1 = array<u32>({PA}), *p2 = array<u32>({PD}); *(u64*)a[1] = a[0] == P1_PRESET ? (u64)p1 : a[0] == P2_PRESET ? (u64)p2 : 0; break; }
        case 0x2E5B68EBD9A750A6ULL: r = AMMO; break;
        case 0xA52A97A900A04A9FULL: r = (a[0] == AMMO || a[0] == SKIN) && a[1] == 0x3AA8CD12; break;
        case 0x6471F11FF69D8A77ULL: c->returns[0] = 0x77; c->returns[1] = 0x88; break;
        case 0x5ACC207E04945AEFULL: memcpy(&r, &g_speed, 4); break;
        case 0x5C09919CEC2DCB5DULL: r = a[0] == 0x77 && a[1] == 0x88 && c->arg_count == 2 ? 5 : 0xFFFFFFFF; break;
        case 0x1CBF7518D855D957ULL: if (a[0] == 5 && a[1] == 1 && g_holder) { ((u64*)a[2])[0] = 3; ((u64*)a[2])[1] = 4; r = 1; } break;  // the holder of the weapons, not the character
        case 0x3A4F8A203A40DC55ULL: if (a[0] == 5) { ((u64*)a[1])[0] = 1; ((u64*)a[1])[1] = 2; } break;
        case 0x4DA0A53541FEDA8EULL: if (a[0] == 5 && ((u64*)a[1])[0] == 1 && a[2] == 0x23C538BE && !a[3]) { Record h = {}; h.guid[0] = 3; h.guid[1] = 4; memcpy((void*)a[4], &h, sizeof h); r = 1; } break;
        case 0xD4C7C4BB3265B7A0ULL: { Own* o = (Own*)((u64*)a[1])[0]; if ((u64)o == 1) break; if ((u64)o == 3) { if (a[2] < g_own.size()) { record(&g_own[a[2]], a[3]); r = 1; } break; } if (a[2] < o->parts.size()) { record(&o->parts[a[2]], a[3]); r = 1; } break; }
        case 0x4FC0409EFDA5E4E0ULL: { if (a[0] != 5 || c->arg_count != 2) { g_wrong++; break; } if (!g_equipped) return VISE_ERR_UNAVAILABLE; static u32 data[16][10]; u32 n = 0;  // the data of a weapon: place +10h (0: the trunk), owner +14h
            for (auto& o : g_own) { u32* d = data[n++ % 16]; if ((u64)&o != ((u64*)a[1])[0] || g_no_data) continue; d[2] = o.trunk ? 0xFFFFFFFF : 2; d[4] = o.trunk ? 0 : 5; d[5] = 5; r = (u64)d; } break; }
        case 0x397CA033246E825AULL: { u32 h = 0; for (const char* s = g_french ? "fr" : "en"; *s; s++) { h += (u8)*s; h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; r = h + (h << 15); break; }
        case 0x6A8DA5B50C5DE432ULL: r = (g_stick && a[1] == 0x110AD1D2) || (g_other && a[1] == 0xCBD5B26E) || (g_l3 && a[1] == 0xA8F6DE66); break;  // RB, not the stick
        case 0x465FE2ABC5781BB4ULL: if (a[0] == 0x77 && a[1] == 0x88 && c->arg_count == 5) { *(u32*)a[2] = g_hand; r = g_hand != 0; } break;
        case 0xF863094301664992ULL: if (a[0] != 0 || c->arg_count != 3 || a[2]) g_wrong++; else g_kept[(u32)a[1]]++; break;
        case 0xE5D157829F6B52FEULL: if (a[0] == 0x77 && c->arg_count == 3 && g_driving) { r = 5; c->returns[1] = 6; } break;
        case 0x6DEF2C9A2589560CULL: r = a[0] == 5 && a[1] == 6 ? g_driving : a[0] >= 15 && a[1] == 16 ? g_focus : 0; break;
        case 0x26A8372BB81C7A4FULL: r = 3; break;
        case 0xB845C964C7984C2EULL: if (a[0] != 3 || c->arg_count != 2) { g_wrong++; break; } if (g_focus) { ((u64*)a[1])[0] = g_which; ((u64*)a[1])[1] = 16; r = 1; } break;
        case 0xD77E69A98E3441C5ULL: if (a[0] != 3 || a[2] != 16 || c->arg_count != 3) g_wrong++; r = std::count(g_known.begin(), g_known.end(), a[1]); break;
        case 0xB75562FC1AFDD722ULL: { if (a[0] != 3 || a[2] != 16 || c->arg_count != 4) g_wrong++; g_set++; auto f = std::find(g_known.begin(), g_known.end(), a[1]); if (a[3]) { if (f != g_known.end()) g_wrong++; else g_known.push_back(a[1]); } else if (f != g_known.end()) g_known.erase(f); else g_wrong++; break; }
        case 0x745232A5EAF4CDBFULL: r = g_kits.count((u32)a[0]) ? g_kits[(u32)a[0]] : 0; break;
        case 0x295D8BE7A3545C70ULL: r = g_classes[a[0]]; break;
        case 0xD81D48E75A8E2B98ULL: r = g_keyboard; break;
        default: g_wrong++; return VISE_ERR_INVALID_ARG;
    }
    return VISE_OK;
}

// ---- the script of the shop ----
static const u32 LABELS[4] = {0x11C4AAB3, 0xE6802F30, 0xF0F0D04D, 0x7E67E7AB};
static u8 *g_shop, *g_panel; static std::vector<u8*> g_bars;
static void header(u8* p) { if (u8* l = (u8*)at<u64>(p, 0x98)) at<u32>(l, 0x10) = 0;  // every new card empties the list of bars
    for (int f : {0x29, 0x30, 0x40, 0xF8, 0x48, 0xC, 0x10, 9}) notify(p + f); }
static void link(u8* p) { std::vector<u64> w; for (u8* b : g_bars) { u8* o = obj(0x20); at<u64>(o, 8) = (u64)b; w.push_back((u64)o); } u8* l = (u8*)at<u64>(p, 0x98); at<u64>(l, 8) = (u64)array(w); at<u32>(l, 0x10) = (u32)w.size(); }
static void bars(u8* p, const Ratings& now, const Ratings* before, bool made) {  // func_53FBAB
    if (made) g_bars.clear();
    for (int i = 0; i < 4; i++) {
        if (made) { u8* b = obj(0x38, 0x1400002000ULL); at<int>(b, 0x2C) = -1; at<u8>(b, 0x24) = 1; g_bars.push_back(b); link(p); }
        u8* b = g_bars[i]; const int d = before ? now.v[i] - before->v[i] : 0;
        at<u32>(b, 8) = LABELS[i]; notify(b + 8); at<float>(b, 0x18) = 10; notify(b + 0x18); at<float>(b, 0x14) = 0; notify(b + 0x14);
        at<float>(b, 0x1C) = (now.v[i] - d) / 10.0f; notify(b + 0x1C); at<float>(b, 0x20) = now.v[i] / 10.0f; notify(b + 0x20); at<float>(b, 0x10) = now.v[i] / 10.0f; notify(b + 0x10); at<float>(b, 0xC) = d / 10.0f; notify(b + 0xC);
        const int colour = d ? d <= 0 : -1; if (at<int>(b, 0x2C) != colour) { at<int>(b, 0x2C) = colour; notify(b + 0x2C); }
        for (int f : {0x31, 0x30}) if (at<u8>(b, f)) { at<u8>(b, f) = 0; notify(b + f); }
    }
}
static void ask(u32 item) { u64 out = 0; h_effects(item, (u64)&out, 0); }
static void card(u32 weapon, const Ratings& now, const std::vector<u32>& parts = {}, const Ratings* before = 0) {
    header(g_panel); for (u32 x : parts) ask(x); ask(weapon); if (weapon == P1) ask(PA); if (weapon == P2) ask(PD); bars(g_panel, now, before, true);
    at<u32>(g_shop, 0xB4) = 0xFFD9F000; notify(g_shop + 0xB4);
}
static void ticks(int ms) { for (int i = 0; i < ms / 20; i++) { g_tick(0, 0.02); Sleep(20); } }
static void press() { g_stick = true; ticks(120); g_stick = false; ticks(160); }
static bool is(int i, int from, int to, int colour, int arrow) { u8* b = g_bars[i]; auto t = [&](int f) { return (int)lroundf(at<float>(b, f) * 10); }; return t(0x1C) == from && t(0x20) == to && t(0x10) == to && t(0xC) == to - from && at<int>(b, 0x2C) == colour && at<u8>(b, 0x30) == arrow && at<u8>(b, 0x31) == arrow; }
static bool plain(const Ratings& r) { for (int i = 0; i < 4; i++) if (!is(i, r.v[i], r.v[i], -1, 0)) return false; return true; }
static std::string g_logfile; static std::string band() {  // the upper line, as the log tells it: the weapon we are compared with
    std::string log; if (FILE* f = fopen(g_logfile.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) log.append(b, n); fclose(f); }
    const size_t a = log.rfind("on screen: ["); return a == std::string::npos ? "?" : log.substr(a + 12, log.find(']', a) - a - 12);
}
static void new_shop() { g_shop = obj(); g_panel = obj(); u8* l = obj(); at<u64>(g_panel, 0x98) = (u64)l; at<u8>(g_panel, 0x90) = 1; at<u64>(g_shop, 0x108) = (u64)g_panel; at<int>(g_shop, 0x3C) = 1; at<u8>(g_shop, 0x79) = at<u8>(g_shop, 0x78) = 1; at<u32>(g_shop, 0x7C) = 0x47F9E331; }
static bool l3_kept() { return at<u8>(g_shop, 0x79) == 1 && at<u8>(g_shop, 0x78) == 1 && at<u32>(g_shop, 0x7C) == 0x47F9E331; }  // the game turns the weapon with it

// ---- the card as the game lays it out: a text, its parents, up to the whole screen (3840 x 2160), as read in the game on 29/12 ----
struct Laid { std::vector<u8*> o; u8* text() { return o[0]; } void show(bool on) { for (u8* x : o) at<u8>(x, 0x155) = on; } void top(float y, float bottom = 1984) { at<float>(o[5], 0x124) = y; at<float>(o[5], 0x11C) = bottom - y; } };
static Laid laid(float y, float x = 2912, u32 label = 0x11C4AAB3) {
    static const u32 KIND[14] = {0x61A2C90, 0x63100A0, 0x63100A0, 0x6310470, 0x631AD00, 0x63100A0, 0x6310470, 0x6310470, 0x6312440, 0x61A16D0, 0x63112E0, 0x61A1AC0, 0x619F590, 0x6310BD0}; Laid l;
    for (int i = 0; i < 14; i++) { u8* n = obj(0x200, (u64)g_code - 0x1CD5270 + KIND[i]); if (i) at<u64>(l.o.back(), 0x70) = (u64)n; at<float>(n, 0x118) = i < 9 ? 864.f : 3840.f; at<float>(n, 0x11C) = 2160; at<float>(n, 0x120) = i < 9 ? x : 0; l.o.push_back(n); }
    at<u32>(l.text(), 0x198) = label; l.top(y); l.show(true); return l;
}
static void refresh(Laid& l) { if (h_text && h_text((u64)l.text(), 1) != 8) g_lost++; }

static void following(const Ratings& p1) {  // where the card is: the line stays 24 lines of 1080 above its top
    g_top = 0; g_card = 1200; script(); command(); card(P1, p1); ticks(60); auto near_to = [](int want) { script(); ticks(160); return command() && abs(icon("rb") - want) <= 1; }; const bool fixed = near_to(550);
    Laid other = laid(700, 2912, 0xE6802F30), shop = laid(1124.8f, 2940); refresh(other); ticks(60); check("fiche inconnue : hauteur fixe", fixed && near_to(550)); refresh(shop); check("fiche avec sa rangee de pages : la ligne juste au-dessus (capture du 29/12, 16 h 38)", near_to(548));
    shop.top(1229.4f); const bool tall = near_to(592); shop.top(1342); check("fiche sans pages, puis plus basse : la ligne suit", tall && near_to(639) && g_drawn == 2);
    Laid second = laid(1148.8f); second.show(false); refresh(second); const bool hidden = near_to(639); shop.show(false); second.show(true); const bool swapped = near_to(559); at<u8>(second.o[9], 0x155) = 0; shop.show(true); check("plusieurs fiches gardees par le jeu : seule celle a l'ecran compte", hidden && swapped && near_to(639)); at<u8>(second.o[9], 0x155) = 1; second.show(false);
    g_wide = 2560; g_high = 1440; g_card = 1440; command(); check("suivie aussi en 2560 x 1440", near_to(599)); g_wide = 1920; g_high = 1200; g_card = 1200; command();
    shop.show(false); ticks(100); const bool held = near_to(639); ticks(700); check("fiche introuvable : gardee un instant, puis hauteur fixe", held && near_to(550)); shop.show(true); check("puis suivie de nouveau", near_to(639));
    at<u8>(g_shop, 8) = 1; ticks(700); shop.show(false); at<u8>(g_shop, 8) = 0; ticks(60); const bool waits = !command(); shop.top(1229.4f); shop.show(true); const bool then = near_to(592); at<u8>(g_shop, 8) = 1; ticks(700); shop.show(false); at<u8>(g_shop, 8) = 0; ticks(600); check("a l'ouverture : attend la fiche, sans jamais rester cachee", waits && then && near_to(550)); shop.show(true); ticks(60);
    { shop.top(1229.4f); shop.show(true); at<u8>(g_shop, 8) = 1; ticks(700); at<u8>(g_shop, 8) = 0; ticks(60); const bool early = command(); shop.top(1124.8f); int wrong = 0, seen = 0; for (int i = 0; i < 20; i++) { script(); ticks(20); if (command()) { seen++; wrong += abs(icon("rb") - 548) > 1; } } check("la rangee des pages arrive apres : aucun saut a l'ouverture", !early && seen > 5 && !wrong); }
    const u64 kind = *(u64*)shop.o[5]; *(u64*)shop.o[5] = 5; ticks(700); const bool odd = near_to(550); *(u64*)shop.o[5] = kind; shop.top(100); ticks(700); const bool out = near_to(550); shop.top(1342); at<float>(shop.o[5], 0x120) = NAN; ticks(700); check("autre version du jeu, valeurs folles : hauteur fixe", odd && out && near_to(550)); at<float>(shop.o[5], 0x120) = 2940;
    for (int i = 0; i < 100; i++) { Laid old = laid(1000); old.show(false); refresh(old); } refresh(shop); check("beaucoup de vieilles fiches : la bonne est retrouvee", near_to(639));
    HANDLE t = CreateThread(0, 0, [](void* s) -> DWORD { for (int i = 0; i < 200000; i++) refresh(*(Laid*)s); return 0; }, &second, 0, 0); while (WaitForSingleObject(t, 0) == WAIT_TIMEOUT) g_tick(0, 0.01); CloseHandle(t); check("textes rafraichis par un autre fil du jeu : rien ne se perd", g_refreshed > 200000 && near_to(639));
    { u8* page = (u8*)VirtualAlloc(0, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); memcpy(page, shop.text(), 0x200); shop.show(false); at<u8>(page, 0x155) = 1; for (size_t i = 1; i < shop.o.size(); i++) at<u8>(shop.o[i], 0x155) = 1; h_text((u64)page, 1); const bool there = near_to(639); VirtualFree(page, 0, MEM_RELEASE); ticks(700); check("fiche rendue par le jeu : hauteur fixe, sans erreur", there && near_to(550)); }
    g_top = 590; g_card = 690;
}

// ---- cars ----
#include "../src/car_table.h"
static const CarModel& named(const char* n) { for (auto& c : CARS) if (!strcmp(c.name, n)) return c; printf("no car %s\n", n); exit(1); }
static u8* g_image_of() { return g_code - 0x1CD5270; }
static u8* g_bag = 0; static u64 find_inventory(u64 all, u32 who) { return all == 0x5150 && who == 0xC0000002u ? (u64)g_bag : 0; }
static u8* item(bool car, u32 key, const std::vector<u64>& under) {
    u8* o = obj(0x80, (u64)g_image_of() + 0x6396700 + 0x40); if (!under.empty()) { at<u64>(o, 8) = kept(under); at<unsigned short>(o, 0x10) = (unsigned short)under.size(); }
    if (car) at<u64>(o, 0x48) = (u64)g_image_of() + 0x655D0B0; at<u32>(o, 0x68) = key; return o;
}
static void garage(const std::vector<const char*>& mine) {  // the player's cars, two of the first; and a record of a car that is not theirs
    static const u8 F[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0xB1, 0x00, 0x78, 0x00, 0x00, 0x48, 0x83, 0xC4, 0x20, 0x5B, 0x5F, 0x5E, 0x48, 0xB8};
    u8* f = g_image_of() + 0xB44D50; memcpy(f, F, sizeof F); *(void**)(f + sizeof F) = (void*)find_inventory; f[sizeof F + 8] = 0xFF; f[sizeof F + 9] = 0xE0; *(u64*)(g_image_of() + 0xA922BD8) = 0x5150;
    std::vector<u64> cars, records; auto record_of = [&](u32 key, const char* n) { u8* r = obj(0x80, 0); at<u32>(r, 0x10) = key; at<u32>(r, 0x18) = 0x9000 + key; g_kits[0x9000 + key] = named(n).model; records.push_back((u64)r); };
    for (u32 i = 0; i < mine.size(); i++) { record_of(100 + i, mine[i]); cars.push_back((u64)item(true, 100 + i, {})); } if (!mine.empty()) { record_of(200, mine[0]); cars.push_back((u64)item(true, 200, {})); } record_of(300, "Baller ST-D"); records.push_back(0);
    g_bag = obj(0x150); at<u64>(g_bag, 0x18) = 1234567; at<u64>(g_bag, 0x20) = (u64)item(false, 0, {(u64)item(false, 7, {}), (u64)item(false, 0, cars)});
    *(u32*)(g_image_of() + 0xA4B9C2C) = (u32)records.size(); *(u64*)(g_image_of() + 0xA4B9C30) = kept(records);
}
static u8* g_car_panel = 0; static const u32 CAR_LABEL[5] = {0x0968799F, 0x87FA1F00, 0x2094CFEC, 0x9701E5DC, 0x11122C71};
static void scan(const int* now) {  // func_0433a9, five times, then the overall rating
    g_bars.clear(); if (!g_car_panel) { g_car_panel = obj(); at<u64>(g_car_panel, 0x98) = (u64)obj(); at<u8>(g_car_panel, 0x90) = 1; } else at<u32>((u8*)at<u64>(g_car_panel, 0x98), 0x10) = 0;
    for (int i = 0; i < 5; i++) {
        u8* b = obj(0x38, 0x1400002000ULL); at<int>(b, 0x2C) = -1; at<u8>(b, 0x24) = 1; at<u32>(b, 8) = CAR_LABEL[i]; notify(b + 8); at<float>(b, 0x14) = 0; notify(b + 0x14); at<float>(b, 0x18) = 10; notify(b + 0x18);
        for (int f : {0x10, 0x1C, 0x20}) { at<float>(b, f) = now[i] / 10.f; notify(b + f); } at<u8>(b, 0x25) = 1; notify(b + 0x25); at<float>(b, 0x28) = now[i] / 100.f; notify(b + 0x28); g_bars.push_back(b); link(g_car_panel);
    }
    at<u8>(g_car_panel, 0xE8) = 1; notify(g_car_panel + 0xE8);
}
static bool against(const int* now, const int* ref) { for (int i = 0; i < 5; i++) { const int d = now[i] - ref[i]; if (!is(i, ref[i], now[i], d > 0 ? 2 : d < 0 ? 1 : -1, d > 0)) return false; } return true; }
static bool g_said_hold = false;  // the lower line says that the button is held
static std::string lower() { std::string log; if (FILE* f = fopen(g_logfile.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) log.append(b, n); fclose(f); } const size_t a = log.rfind("on screen: ["), b = log.find("] [", a); if (a == std::string::npos) return "?"; std::string s = log.substr(b + 3, log.find(']', b + 3) - b - 3); g_said_hold = false; for (const char* h : {" (maintenir)", " (hold)"}) if (s.size() > strlen(h) && s.compare(s.size() - strlen(h), std::string::npos, h) == 0) { s.resize(s.size() - strlen(h)); g_said_hold = true; } return s; }
static void next_car() { press(); }  // RB pressed
static void other_list() { g_stick = true; ticks(600); g_stick = false; ticks(160); }  // RB held
static void cars(bool on) {
    #define TO "Compar\xC3\xA9 \xC3\xA0 : "
    const CarModel &comet = named("Comet S2"), &carbo = named("Carbonizzare"), &kamacho = named("Kamacho"), &retro = named("'88 Comet"), &baller = named("Baller ST-D"), &penumbra = named("'97 Penumbra FF");
    int same = 0; for (auto& a : CARS) for (auto& b : CARS) if (&a < &b && !memcmp(a.v, b.v, sizeof a.v)) { const bool air = !strcmp(a.name, b.name) || a.v[4] == 55; same += !air; } check("table : deux voitures n'ont jamais les memes notes", !same);
    g_top = 0; g_card = 1200; script(); command(); garage({}); Laid text = laid(1200, 2912, 0x0968799F), other = laid(900, 2912, 0x0968799F); other.show(false); refresh(other); refresh(text); ticks(1100);
    scan(comet.v); ticks(60); if (!on) { check("cars=0 : fiche du jeu, aucune ligne", against(comet.v, comet.v) && !command()); return; }
    check("aucune voiture possedee ni vue : fiche du jeu, aucune ligne", against(comet.v, comet.v) && !command() && band() == "?"); next_car(); other_list(); check("les boutons ne font rien", against(comet.v, comet.v) && !command());
    text.show(false); ticks(400); Sleep(300); 
    // the dealership of the mission: the five cars, one after the other
    text.show(true); scan(carbo.v); ticks(400); check("deuxieme voiture regardee : comparee a la premiere", against(carbo.v, comet.v) && band() == TO "Comet S2" && lower() == "Vues r\xC3\xA9" "cemment" && command());
    check("une seule voiture : pas de maintien a dire", (lower(), !g_said_hold) && icon("rb2") == -1); next_car(); check("une seule voiture : RB change de liste", lower() == "Comparer : non"); next_car(); check("et revient", lower() == "Vues r\xC3\xA9" "cemment"); g_other = true; ticks(200); g_other = false; ticks(160); check("LB ne fait rien", lower() == "Vues r\xC3\xA9" "cemment" && band() == TO "Comet S2"); { text.show(false); ticks(400); text.show(true); scan(carbo.v); int seen = 0; for (int i = 0; i < 5; i++) { ticks(16); seen += command(); } text.show(false); for (int i = 0; i < 20; i++) { ticks(16); seen += command(); } check("capot : fiche d'un instant, aucune ligne", !seen); } for (auto* x : {&retro, &kamacho, &baller}) { text.show(false); ticks(300); check("fiche fermee : lignes retirees", !command() && band().empty()); text.show(true); scan(x->v); ticks(400); }
    check("cinquieme : comparee a la quatrieme, 1 sur 4", against(baller.v, kamacho.v) && band() == TO "Kamacho (1/4)"); script(); ticks(100); check("deux fois RB, une image par ligne", (lower(), g_said_hold) && icon("rb") > 0 && icon("rb2") > 0 && icon("rb2") < icon("rb") - 30 && icon("lb") == -1);
    next_car(); check("RB : la suivante", against(baller.v, retro.v) && band() == TO "'88 Comet (2/4)"); next_car(); next_car(); check("RB : la derniere", against(baller.v, comet.v) && band() == TO "Comet S2 (4/4)");
    scan(carbo.v); check("fiche suivante : dessinee tout de suite, le choix est garde", against(carbo.v, comet.v)); ticks(60); next_car(); check("RB : revient au debut", band() == TO "Baller ST-D (1/4)" && against(carbo.v, baller.v));
    other_list(); check("RB maintenu : non, la fiche du jeu", against(carbo.v, carbo.v) && band().empty() && lower() == "Comparer : non" && command()); scan(comet.v); ticks(60); check("reste sur non", against(comet.v, comet.v)); other_list(); check("RB : de nouveau, sans la liste vide de mes voitures", lower() == "Vues r\xC3\xA9" "cemment" && band() != "");
    // the player's cars, read again after a minute at the latest: here by another program run
}
static void own_cars() {
    const CarModel &comet = named("Comet S2"), &carbo = named("Carbonizzare"), &kamacho = named("Kamacho"), &penumbra = named("'97 Penumbra FF"), &baller = named("Baller ST-D");
    g_top = 0; g_card = 1200; script(); command(); garage({"'97 Penumbra FF", "Kamacho", "Carbonizzare"}); g_classes = {{comet.model, 6}, {carbo.model, 6}, {kamacho.model, 9}, {penumbra.model, 5}}; g_driving = kamacho.model; ticks(1200); g_driving = 0;
    Laid text = laid(1200, 2912, 0x0968799F); refresh(text); scan(comet.v); ticks(400);
    check("mes voitures : la derniere conduite d'abord, sans doublon", against(comet.v, kamacho.v) && band() == TO "Kamacho (1/3)" && lower() == "Mes voitures" && command() && g_drawn == 2);
    next_car(); check("puis la meme categorie", against(comet.v, carbo.v) && band() == TO "Carbonizzare (2/3)"); next_car(); check("puis les mieux notees", against(comet.v, penumbra.v) && band() == TO "'97 Penumbra FF (3/3)");
    { std::vector<u8*> old = g_bars; for (u8*& b : g_bars) { u8* n = obj(0x38); memcpy(n, b, 0x38); b = n; } link(g_car_panel); next_car(); check("les barres ont bouge en memoire : la comparaison suit", against(comet.v, kamacho.v) && lroundf(at<float>(old[0], 0x1C) * 10) == penumbra.v[0]); }
    scan(kamacho.v); ticks(60); check("ma voiture : pas comparee a elle-meme", band() == TO "Carbonizzare (1/2)" && against(kamacho.v, carbo.v));
    const int tuned[5] = {80, 84, 75, 36, 35}; scan(tuned); ticks(60); check("voiture avec pieces : comparee quand meme", band() == TO "Kamacho (1/3)" && against(tuned, kamacho.v)); scan(baller.v); ticks(60); other_list(); check("RB : vues recemment", lower() == "Vues r\xC3\xA9" "cemment" && band() == TO "voiture modifi\xC3\xA9" "e (1/3)" && against(baller.v, tuned)); other_list(); other_list(); check("RB : non, puis mes voitures", lower() == "Mes voitures");
    { script(); ticks(260); const int y = icon("rb"); text.top(1000); script(); ticks(260); check("les lignes suivent le haut de la fiche", y > 0 && abs(y - icon("rb") - 83) <= 2 && command()); }
    { for (size_t i = 4; i < text.o.size(); i++) *(u64*)text.o[i] += 8; script(); ticks(300); check("autre sorte de fiche que celle des armes : trouvee par sa taille", command() && band() != ""); }
    // the workshop: other order, its own differences
    { g_bars.clear(); for (int i = 0; i < 5; i++) { u8* b = obj(0x38, 0x1400002000ULL); at<int>(b, 0x2C) = -1; at<u32>(b, 8) = CAR_LABEL[i]; notify(b + 8); for (int f : {0x18, 0x14, 0x1C, 0x20, 0x10}) { at<float>(b, f) = f == 0x18 ? 10.f : f == 0x14 ? 0 : comet.v[i] / 10.f; notify(b + f); } at<float>(b, 0xC) = 0; notify(b + 0xC); g_bars.push_back(b); link(g_car_panel); } notify(g_car_panel + 0xE8); ticks(300); check("atelier : laisse au jeu", against(comet.v, comet.v) && !command()); }
    // weapons still work, before and after a car
    const Ratings p1 = {{42, 52, 84, 44}}; g_own = {{P2, {{PB, {}}, {PC, {{PB, {}}}}, {PD, {}}, {OFF_PART, {}, false}, {AMMO, {}}}, true, 0x1D2757A5}}; new_shop(); card(P1, p1); ticks(60); check("les armes marchent apres une voiture", is(0, 60, 42, 1, 0) && band() == TO "Duke 1922" && command());
    at<u8>(g_shop, 8) = 1; scan(comet.v); ticks(300); check("une voiture apres les armes", against(comet.v, kamacho.v) && command() && band() == TO "Kamacho (1/3)"); g_french = false; text.show(false); ticks(400); text.show(true); scan(comet.v); ticks(400); check("anglais", band() == "Compared to: Kamacho (1/3)" && lower() == "My cars");
    const CarModel& retro = named("'88 Comet"); int more[5]; for (int i = 0; i < 5; i++) more[i] = retro.v[i] + 3; g_classes[retro.model] = 5; g_focus = retro.model; ticks(100); text.show(false); ticks(400); text.show(true); scan(more); ticks(400); next_car();
    check("voiture modifiee : ma voiture de la meme categorie avant les mieux notees", band() == "Compared to: '97 Penumbra FF (2/3)" && against(more, penumbra.v));
}

static void game_known(bool right) {  // the three functions, where the plugin looks for them
    auto put = [](u64 at, u64 hash_at, u64 hash, void* to) { u8* f = g_image_of() + at; f[0] = 0x48; f[1] = 0xB8; *(void**)(f + 2) = to; f[10] = 0xFF; f[11] = 0xE0; *(u64*)(f + hash_at) = hash; };
    put(0x44FF800, 0x6F, 0xD77E69A98E3441C5ULL, (void*)real_known); put(0x4506440, 0x70, right ? 0xB75562FC1AFDD722ULL : 1, (void*)real_set_known); put(0x3C0D8E0, 0x50, 0xA03313B33C26950BULL, (void*)real_is_vehicle);
}
static void aimed() {  // a car of the street: known to the game before it is aimed at, so that its card has the ratings
    const CarModel &comet = named("Comet S2"), &kamacho = named("Kamacho"); auto known = [](u64 k) { return std::count(g_known.begin(), g_known.end(), k) == 1; };
    g_top = 0; g_card = 1200; script(); command(); garage({"Kamacho"}); ticks(300); check("rien de regarde : rien d'ajoute", !g_set);
    g_focus = 0x1234; ticks(200); check("personne, ou modele inconnu : pas ajoute", !g_set);
    g_which = 20; g_focus = comet.model; g_driving = kamacho.model; ticks(200); check("au volant : pas ajoute", !g_set); g_driving = 0;
    ticks(100); check("voiture regardee a pied : ajoutee, une seule fois", known(20) && g_set == 1 && !command()); ticks(400); check("pas redemandee", g_set == 1);
    Laid text = laid(1200, 2912, 0x0968799F); refresh(text); scan(comet.v); ticks(400); check("sa fiche : les barres du jeu, comparees a ma voiture", against(comet.v, kamacho.v) && band() == TO "Kamacho" && command() && g_drawn == 2); text.show(false); ticks(300);
    g_known.push_back(21); g_which = 21; ticks(100); check("deja connue du jeu : laissee", g_set == 1);
    for (u64 k = 30; k < 52; k++) { g_which = k; ticks(80); } check("les plus anciennes ajoutees ici sont retirees, pas celle du jeu", !known(20) && known(21) && !known(31) && known(32) && known(51) && g_known.size() == 21);
    // the card made before the car is seen to be looked at: added when the game asks
    { const bool hooked = h_known != 0; check("question du jeu suivie", hooked); if (hooked) { g_focus = 0; ticks(100); const size_t n = g_known.size(); check("fiche creee trop tot : connue des la premiere question", ask_known(70) && known(70)); ticks(100); check("et les ajoutees restent comptees", g_known.size() == n && !known(32));
      check("deja connue : rien de plus", ask_known(70) && known(70)); g_animals.insert(71); check("un animal : reponse du jeu gardee", !ask_known(71) && !known(71)); g_driving = kamacho.model; ticks(100); check("au volant : reponse du jeu gardee", !ask_known(72) && !known(72)); g_driving = 0; ticks(100);
      g_which = 73; g_focus = comet.model; check("la question, puis le regard", ask_known(73)); ticks(100); check("une seule fois dans la liste", known(73)); check("appels du jeu bien formes", !g_bad_known); } }
    // with parts, the ratings no longer say which car it is: the car looked at does
    const CarModel &bison = named("'95 Bison 900"), &baller = named("Baller ST-D"); const int tuned[5] = {41, 46, 28, 67, 30}; g_french = true;
    auto show = [&](const int* v) { text.show(false); ticks(400); text.show(true); scan(v); ticks(400); }; auto log = [] { std::string t; if (FILE* f = fopen(g_logfile.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) t.append(b, n); fclose(f); } const size_t a = t.rfind("cars: card \""); return a == std::string::npos ? std::string() : t.substr(a + 12, t.find('"', a + 12) - a - 12); };
    g_which = 60; g_focus = bison.model; ticks(100); show(tuned); check("voiture modifiee : reconnue par la voiture regardee", log() == "'95 Bison 900, with parts");
    show(baller.v); check("les notes d'origine disent toujours le modele", log() == "Baller ST-D"); for (int i = 0; i < 3 && lower() != "Vues r\xC3\xA9" "cemment"; i++) other_list(); check("vues recemment : son nom, modifiee", band().find(TO "'95 Bison 900 (modifi\xC3\xA9" "e) (1/") == 0 && against(baller.v, tuned));
    g_focus = comet.model; g_which = 61; ticks(100); show(tuned); check("notes trop loin du modele regarde : pas de nom", log() == "unknown");
    g_focus = 0x1234; g_which = 62; ticks(100); show(tuned); check("modele hors de la table : pas de nom", log() == "unknown");
    g_focus = bison.model; g_which = 63; ticks(100); g_focus = 0; text.show(false); ticks(1800); show(tuned); check("regardee il y a trop longtemps : pas de nom", log() == "unknown");
    g_driving = bison.model; show(tuned); check("au volant, rien d'autre de regarde : la voiture conduite", log() == "'95 Bison 900, with parts"); g_focus = kamacho.model; g_which = 64; ticks(100); show(tuned); check("au volant, une autre regardee : pas de nom", log() == "unknown"); g_driving = 0;
}

int main(int c, char** v) {  // third argument, "fiche": only the lines that follow the card
    // A pad of our own: the one plugged into this PC must not press anything during the checks.
    HMODULE pad = c > 2 ? LoadLibraryA(v[2]) : 0; volatile LONG* buttons = pad ? (volatile LONG*)GetProcAddress(pad, "g_buttons") : 0; check("fausse manette", buttons != 0); if (!buttons) return 1;
    char full[MAX_PATH]; GetFullPathNameA(v[1], MAX_PATH, full, 0); std::string dir = full; dir = dir.substr(0, dir.find_last_of("\\/") + 1); g_logfile = dir + "weapon_compare.log"; DeleteFileA((dir + "WeaponCompare.ini").c_str());
    if (c > 3 && !strcmp(v[3], "sans")) WritePrivateProfileStringA("WeaponCompare", "cars", "0", (dir + "WeaponCompare.ini").c_str());
    HMODULE m = LoadLibraryA(v[1]); auto init = (vise_plugin_entry_fn)GetProcAddress(m, "vise_plugin_init"); check("module charge", m && init); if (!init) return 1;
    vise_host_api_v1 h = {}; h.size = sizeof h; h.abi_major = 1; h.abi_minor = 10; h.register_tick = reg_tick; h.unregister_tick = unreg; h.register_hook = reg_hook; h.unregister_hook = unreg; h.invoke_native = invoke; h.register_hud = reg_hud; h.unregister_hud = unreg; h.register_key = reg_key; h.unregister_key = unreg; h.subscribe_event = sub; h.unsubscribe_event = unreg; h.emit_event = emit;
    const bool known = !getenv("SANS_NOMS"); g_follows = known; game_code(known); game_shelves(known); game_known(known); h.target_image = image;  // SANS_NOMS=1: a game whose function is not the one expected
    vise_plugin_info_v1 info = {}; check("VISE accepte", init(&h, &info) == VISE_OK && g_tick); ticks(1200); check("accroches posees apres un refus", h_effects && h_notify); if (!h_notify) return 1;

    if (c > 3 && strcmp(v[3], "fiche")) { if (!strcmp(v[3], "miennes")) own_cars(); else if (!strcmp(v[3], "visee")) aimed(); else cars(strcmp(v[3], "sans") != 0); check("rien de perdu en route, aucune commande retenue", !g_lost && !g_wrong && g_kept.empty()); std::string log; if (FILE* f = fopen(g_logfile.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) log.append(b, n); fclose(f); } check("journal : aucune erreur", log.find("error") == std::string::npos); printf("%d controles, %d echec(s)\n", done, bad); return bad != 0; }
    const Ratings p1 = {{42, 52, 84, 44}}, r1 = {{70, 60, 40, 80}}, p2_stock = {{55, 48, 80, 46}}, p2_mine = {{60, 54, 75, 46}};
    // carried: a rifle first, then the pistol with B and C, its default part, a part in the bag but not on it; C holds B again (counted once)
    // around it, as in the game: something that is no weapon, and the same type put aside; the pistol itself is in none of the usual hands
    g_own = {{0x999, {}}, {P3, {}, true, 0xB0D77466}, {P2, {{PB, {}}, {PC, {{PB, {}}}}, {PD, {}}, {OFF_PART, {}, false}, {AMMO, {}}}, true, 0x1D2757A5}};
    new_shop(); card(P1, p1); ticks(40);
    check("fiche suivie : accroche posee, ou refusee sans gener le reste", (h_text != 0) == known);
    if (c > 3) { if (known) following(p1); check("rien de perdu en route, aucune commande retenue", !g_lost && !g_wrong && g_kept.empty()); printf("%d controles, %d echec(s)\n", done, bad); return bad != 0; }
    check("premiere fiche : degats en rouge", is(0, 60, 42, 1, 0)); check("precision en rouge", is(1, 54, 52, 1, 0)); check("maniabilite en bleu avec la fleche", is(2, 75, 84, 2, 1)); check("portee en rouge", is(3, 46, 44, 1, 0));
    check("arme comparee ecrite", band() == "Compar\xC3\xA9 \xC3\xA0 : Duke 1922");
    notify(g_shop + 0xB4); ticks(40); check("commande affichee, L3 laisse au jeu", command() && g_drawn == 2 && l3_kept());
    card(P1, p1); check("fiche suivante : dessinee tout de suite, sans attendre", is(0, 60, 42, 1, 0) && is(3, 46, 44, 1, 0));
    bars(g_panel, p1, 0, false); check("fiche redessinee par le jeu : la comparaison reste", is(0, 60, 42, 1, 0) && is(2, 75, 84, 2, 1) && is(3, 46, 44, 1, 0));
    ticks(40); press(); check("RB : d'origine", is(0, 55, 42, 1, 0) && is(1, 48, 52, 2, 1) && is(2, 80, 84, 2, 1) && is(3, 46, 44, 1, 0) && band() == "Compar\xC3\xA9 \xC3\xA0 : Duke 1922" && command());
    press(); check("RB : non, la fiche du jeu", plain(p1) && band().empty() && command());
    card(P1, p1); ticks(40); check("reste sur non", plain(p1));
    { // the script moves its objects: old copies stay behind
        std::vector<u8*> old = g_bars; for (u8*& b : g_bars) { u8* n = obj(0x38); memcpy(n, b, 0x38); b = n; } link(g_panel);
        press(); check("RB apres un deplacement des barres", is(0, 60, 42, 1, 0) && at<float>(old[0], 0xC) == 0); }
    { const Ratings tried = {{47, 52, 79, 44}}; card(P1, tried, {PC}, &p1); ticks(40); check("piece essayee : vert et rouge du jeu gardes", is(0, 42, 47, 0, 0) && is(1, 52, 52, -1, 0) && is(2, 84, 79, 1, 0) && is(3, 44, 44, -1, 0) && band().empty()); }
    card(P2, p2_mine); ticks(40); check("mon arme : pas comparee a elle-meme", plain(p2_mine) && band().empty() && !command());
    card(R1, r1); ticks(40); check("aucune arme portee de ce type", plain(r1) && band().empty() && !command());
    card(P1, p1); ticks(40); check("retour sur le pistolet", is(0, 60, 42, 1, 0) && !band().empty() && command());
    header(g_panel); at<u8>(g_panel, 0x90) = 0; notify(g_panel + 0x90); ticks(40); check("fiche sans barres : rappel et bouton retires", band().empty() && !command());
    at<u8>(g_panel, 0x90) = 1; card(P1, p1); ticks(40); check("revient avec les barres", !band().empty()); header(g_panel); ticks(260); check("autre fiche sans barres, sans avertir", band().empty() && !command());
    auto worn = [&](std::vector<Own> parts) { g_own[2].parts = parts; Sleep(1100); card(P1, p1); ticks(40); };
    worn({}); check("aucune piece dans l'inventaire : arme d'origine", is(0, 55, 42, 1, 0) && is(1, 48, 52, 2, 1) && is(2, 80, 84, 2, 1) && is(3, 46, 44, 1, 0));
    worn({{AMMO, {}}}); check("modele d'origine seul : arme d'origine", is(0, 55, 42, 1, 0) && is(1, 48, 52, 2, 1));
    worn({{AMMO, {}, false}, {SKIN, {}}}); check("variante seule : les pieces de son modele", is(0, 50, 42, 1, 0) && is(1, 50, 52, 2, 1) && is(2, 76, 84, 2, 1) && is(3, 43, 44, 2, 1));
    worn({{AMMO, {}}, {SKIN, {}, false}}); check("variante pas posee : arme d'origine", is(0, 55, 42, 1, 0) && is(2, 80, 84, 2, 1));
    worn({{SKIN, {}}, {PC, {}}}); check("variante modifiee a l'atelier : les pieces de l'inventaire", is(0, 55, 42, 1, 0) && is(1, 46, 52, 2, 1) && is(2, 75, 84, 2, 1));
    { const Ratings sold = {{50, 50, 76, 43}}; g_own[2].item = P3; worn({}); card(P2, sold); ticks(40); check("variante vendue en magasin : comparee", is(0, 40, 50, 2, 1) && is(2, 85, 76, 1, 0));
      press(); check("d'origine : une variante vendue en magasin est comparee aussi", is(0, 40, 50, 2, 1) && is(2, 85, 76, 1, 0) && !band().empty()); press(); press(); g_own[2].item = P2; }
    { struct { u32 item; Ratings bare, shown; } seen[] = {{0xF2ABAE5D, {{68, 76, 40, 75}}, {{68, 84, 27, 84}}}, {0x51D3A2E9, {{70, 40, 78, 50}}, {{70, 42, 74, 50}}}, {0x6DBBEA37, {{75, 38, 62, 20}}, {{75, 41, 59, 20}}}};  // cards of the game, 27/12/2026: SM-69, Kalinga .50, Gorse 425
      int ok = 0; for (auto& k : seen) for (auto& t : VARIANTS) if (t.item == k.item) { Ratings n = k.bare; for (int i = 0; i < 4; i++) n.v[i] += t.adds[i]; ok += n == k.shown; } check("trois fiches vues en jeu : notes exactes", ok == 3); }
    worn({{PB, {}}}); check("pieces changees : relues", is(0, 50, 42, 1, 0) && is(1, 52, 52, -1, 0));
    { new_shop(); g_french = false; ticks(5200); card(P1, p1); ticks(40); notify(g_shop + 0xB4); ticks(40); check("autre magasin, en anglais", band() == "Compared to: Duke 1922" && command()); }
    { // the game does not hand out its words, and the holder is found through the character
        g_holder = false; g_words = false; Sleep(1100); card(P1, p1); ticks(40); check("conteneur trouve par le personnage", is(0, 50, 42, 1, 0) && !band().empty()); g_holder = true; g_words = true; }
    { const Ratings custom = {{47, 52, 79, 44}}; press(); card(P1, custom); ticks(40); check("d'origine, arme du magasin a d'autres notes : les siennes, contre la mienne d'origine", is(0, 55, 47, 1, 0) && is(1, 48, 52, 2, 1)); press(); press(); }
    { // my weapon, with parts, against another of mine with parts: the three ways are there, "as sold" takes the parts off both
      const Ratings mine = {{47, 52, 79, 44}}; g_own.push_back({P1, {{PA, {}}, {PC, {}}}, true, 0x7A78C04D}); Sleep(1100); card(P1, mine); ticks(40); const bool parts = is(0, 50, 47, 1, 0) && is(2, 80, 79, 1, 0);
      press(); const bool stock = is(0, 55, 42, 1, 0) && is(1, 48, 52, 2, 1) && is(2, 80, 84, 2, 1) && is(3, 46, 44, 1, 0) && command() && g_drawn == 2; bars(g_panel, mine, 0, false); const bool again = is(0, 55, 42, 1, 0);
      press(); const bool off = plain(mine) && command(); press(); check("d'origine, mes deux armes ont des pieces : propose, sans les pieces, puis les vraies notes reviennent", parts && stock && again && off && is(0, 50, 47, 1, 0)); g_own.pop_back(); Sleep(1100); }
    { card(P1, p1); ticks(700); g_speed = 3; ticks(800); const bool open = command(); at<u8>(g_shop, 8) = 1; ticks(800); g_speed = 0; at<u8>(g_shop, 8) = 0; press(); check("ecran encore la pendant que le personnage bouge : la fiche reste", open); check("en marchant : la fiche est fermee, RB rendu au jeu", !command() && l3_kept() && GetPrivateProfileIntA("WeaponCompare", "mode", 0, (dir + "WeaponCompare.ini").c_str()) == 1); }
    { // memory gone under us
        card(P1, p1); ticks(40); u8* page = (u8*)VirtualAlloc(0, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); memcpy(page, g_panel, 0x140); at<u64>(g_shop, 0x108) = (u64)page; u8* old = g_panel; g_panel = page; card(P1, p1); ticks(40); VirtualFree(page, 0, MEM_RELEASE); for (u8* b : g_bars) memset(b, 0xCD, 0x38); press(); check("fiche disparue de la memoire : rien ne plante", true); g_panel = old; at<u64>(g_shop, 0x108) = (u64)old;
        card(P1, p1); ticks(40); int n = 0; while (!is(0, 50, 42, 1, 0) && n < 3) { press(); n++; } check("puis tout remarche", n < 3 && command()); }  // the button does nothing while the screen is gone: the mode can be any
    { u64 out = 0; check("le jeu recoit toujours ses effets et ses avertissements", h_effects(P1, (u64)&out, 0) == 1 && out && !g_lost); }
    { card(P1, p1); ticks(40); const float was = at<float>(g_bars[0], 0xC); // the rest of the game uses the same function: other threads, other events
      HANDLE t = CreateThread(0, 0, [](void*) -> DWORD { for (int i = 0; i < 20000; i++) { notify(g_bars[i & 3] + 8); u32 other = 5; h_notify(&g_registry_of_game, (u64)g_bars[0] + 8, &other, 0); } return 0; }, 0, 0, 0);
      while (WaitForSingleObject(t, 0) == WAIT_TIMEOUT) g_tick(0, 0.01); CloseHandle(t); press(); check("appels venus d'ailleurs : ignores, RB marche encore", was != 0 && is(0, 55, 42, 1, 0) && !g_lost); press(); press(); }
    { card(P1, p1); ticks(40); auto click = [&](LONG b) { *buttons = b; ticks(120); *buttons = 0; ticks(160); }; click(0x40); const bool stick = is(0, 50, 42, 1, 0); click(0x200); const bool stock = is(0, 55, 42, 1, 0); click(0x200); const bool off = plain(p1); click(0x200); check("manette : RB compare, L3 ne fait rien", stick && stock && off && l3_kept()); }
    { volatile LONG* slot = (volatile LONG*)GetProcAddress(pad, "g_slot"); *slot = 1; ticks(1200); card(P1, p1); ticks(40); *buttons = 0x200; ticks(120); *buttons = 0; ticks(160); check("deuxieme manette, la premiere que personne ne tient : RB marche", is(0, 55, 42, 1, 0)); press(); press(); *slot = 0; }
    { g_keyboard = true; card(P1, p1); ticks(40); const int before = g_pictures; const bool shown = command() && g_pictures > before; auto key = [](u32 k) { g_key(0, k, 1, 0); ticks(20); g_key(0, k, 0, 0); ticks(260); };
      key('Q'); const bool stock = is(0, 55, 42, 1, 0); key('V'); const bool other = is(0, 55, 42, 1, 0); g_stick = true; key('Q'); g_stick = false; ticks(40); const bool once = plain(p1); key('Q');  // the third: VODKA gives the key and the button together
      check("clavier : la touche Q, une seule fois par appui", shown && stock && other && once && is(0, 50, 42, 1, 0)); g_keyboard = false; }
    { at<u8>(g_shop, 8) = 1; ticks(40); const bool gone = !command(); press(); g_key(0, 'Q', 1, 0); ticks(40); at<u8>(g_shop, 8) = 0; ticks(260); check("ecran du magasin ferme : ni commande ni bouton", gone && command() && is(0, 50, 42, 1, 0)); }
    { // several of the same type: LB goes round those of the wheel, and only those
        g_own = {{P3, {}, true, 0xB0D77466}, {P2, {{PB, {}}}, true, 0x1D2757A5}, {P4, {}, true, 0x7A78C04D}, {R1, {}}, {P2, {{PC, {}}}, true, 0x2AE8F328}}; Sleep(1100); card(P1, p1); ticks(40);
        auto lb = [] { g_other = true; ticks(120); g_other = false; ticks(160); }; auto against = [](const char* n, int d) { return is(0, d, 42, d > 42 ? 1 : 2, d < 42) && band().find(n) != std::string::npos; };
        check("trois pistolets dans la roue : le principal d'abord, deux commandes", against("Girardi ES9", 48) && band().find("(1/3)") != std::string::npos && command() && g_drawn == 2);
        { check("sans le script : boutons dessines ici", icon("lb") == -1 && icon("rb") == -1); const int before = g_pictures; script(); ticks(40); check("avec le script : images du jeu, en face de leur ligne", command() && g_pictures == before + 2 && icon("rb") == 550 && icon("lb") == 510); g_keyboard = true; ticks(40); check("clavier : pas d'image de manette", icon("lb") == -1 && icon("rb") == -1); g_keyboard = false; ticks(40); }
        lb(); const bool second = against("Duke 1922", 50); lb(); const bool third = against("Duke 1922", 55); check("LB : chacune son tour, deux fois la meme arme comprise", second && third);
        card(P1, p1); ticks(40); const bool kept = against("Duke 1922", 55); lb(); check("LB : choix garde a la fiche suivante, puis retour a la premiere", kept && against("Girardi ES9", 48));
        g_stick = g_other = true; ticks(120); g_stick = g_other = false; ticks(160); check("LB et RB ensemble : rien", against("Girardi ES9", 48));
        *buttons = 0x100; ticks(120); *buttons = 0; ticks(160); const bool by_pad = against("Duke 1922", 50); g_key(0, VK_TAB, 1, VISE_KEY_MOD_ALT); ticks(260); const bool alt = against("Duke 1922", 50); g_other = true; g_key(0, VK_TAB, 1, 0); ticks(120); g_other = false; ticks(260); check("LB a la manette, Tab au clavier, pas Alt + Tab", by_pad && alt && against("Duke 1922", 55));
        g_own.pop_back(); Sleep(1100); card(P1, p1); ticks(40); check("arme choisie sortie de la roue : la premiere", against("Girardi ES9", 48) && command() && g_drawn == 2);
        press(); press(); lb(); script(); ticks(40); check("sur non : LB ne sert pas", plain(p1) && command() && g_drawn == 1 && icon("lb") == -1 && icon("rb") == 550); press();
        const Ratings p3 = {{40, 42, 85, 38}}, es9 = {{48, 50, 82, 42}};
        card(P3, p3); ticks(40); check("mon arme rangee : comparee a celles de la roue", is(0, 48, 40, 1, 0) && is(2, 82, 85, 2, 1) && band().find("Girardi ES9 (1/2)") != std::string::npos && command());
        card(P4, es9); ticks(40); check("mon arme de la roue : comparee a l'autre, jamais a elle-meme", is(0, 50, 48, 1, 0) && band().find("Duke 1922") != std::string::npos && band().find("(") == std::string::npos && icon("lb") == -1 && command());
        { const Ratings same = {{53, 50, 82, 42}}; card(P4, same, {PC}, &es9); ticks(40); const bool part = is(0, 48, 53, 0, 0) && band().empty() && !command();  // at the workshop
          card(P4, es9, {PC}); ticks(40); const bool quiet = plain(es9) && !command(); card(P3, p3); ticks(40); card(P4, es9); ticks(40); check("piece essayee sur mon arme : l'atelier garde sa fiche, jusqu'a une autre arme", part && quiet && is(0, 50, 48, 1, 0) && command()); }
        { g_own.push_back({P2, {{PC, {}}}, true, 0x2AE8F328}); Sleep(1100); card(P2, {{55, 46, 75, 46}}); ticks(40); const bool first = is(0, 48, 55, 2, 1); lb(); const bool twin = is(0, 50, 55, 2, 1) && band().find("Duke 1922 (2/2)") != std::string::npos; lb(); check("deux fois le meme modele : l'un contre l'autre", first && twin); g_own.pop_back(); Sleep(1100); }
        { for (int i = 0; i < 4; i++) at<u32>(g_bars[i], 8) = 0xD69B1071 + i; ticks(40); const bool gone = !command(); card(P4, es9); ticks(40); check("page suivante de la fiche (chargeur) : commandes retirees", gone && command()); }
        { // the screen of the player's own weapons: fewer fields written, in another order
          u8 *shop = g_shop, *panel = g_panel; new_shop(); notify(g_shop + 0x84); notify(g_panel + 0x2C); notify(g_panel + 0x30); ask(P4); bars(g_panel, es9, 0, true); ticks(40);
          const bool early = is(0, 50, 48, 1, 0) && command(); new_shop(); ask(P4); bars(g_panel, es9, 0, true); ticks(40); const bool none = !command(); notify(g_panel + 0x30); notify(g_shop + 0x81); ticks(40);
          check("ecran de mes armes : fiche et ecran trouves, avant ou apres", early && none && command()); g_shop = shop; g_panel = panel; card(P1, p1); ticks(40); }
        g_own = {{P3, {}, true, 0xB0D77466}}; Sleep(1100); card(P1, p1); ticks(40); card(P3, p3); ticks(40); check("mon arme, seule de son type : fiche du jeu", plain(p3) && !command()); card(P1, p1); ticks(40); check("seule arme du type rangee, hors de la roue : fiche du jeu", plain(p1) && !command());
        g_own = {{P2, {{PB, {}}}, true, 0x1D2757A5}}; Sleep(1100); card(P1, p1); ticks(40); lb(); script(); ticks(40); check("une seule arme : son nom, sans LB", against("Duke 1922", 50) && band().find("(") == std::string::npos && command() && g_drawn == 2 && icon("lb") == -1 && icon("rb") == 550); }
    { // 2560 x 1440, capture of 29/12: the button R3 of the card starts at 776
        script(); g_wide = 2560; g_high = 1440; g_top = 625; g_card = 770; card(P1, p1); ticks(40); command(); ticks(40); check("ecran 16:9 : les deux lignes au-dessus de R3", command() && g_drawn == 2 && icon("rb") == 500); g_wide = 1920; g_high = 1200; g_top = 590; g_card = 690; command(); ticks(40); }
    { // the weapon wheel, as read in the game on 29/12: an object made long before, 660 KB from its card
        u8 *shop = g_shop, *panel = g_panel, *heap = (u8*)VirtualAlloc(0, 0x200000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE), *root = heap + 0x54330, *other = heap + 0x120; g_panel = heap + 0xF5670; g_shop = obj();  // no shop around this card
        at<u64>(g_panel, 0x98) = (u64)obj(); at<u8>(g_panel, 0x90) = 1; at<u64>(other, 0x168) = at<u64>(g_panel, 0x148) = at<u64>(root, 0x168) = (u64)g_panel; at<u32>(root, 0x140) = 0xDD5535F5; at<u32>(root, 0x188) = 0xA4D062D4; at<int>(root, 0xFC) = 10;
        auto on = [&](int place) { at<int>(root, 0xFC) = place; at<u8>(root, 0x162) = place < 10; ticks(60); }; auto l3 = [] { g_l3 = true; ticks(120); g_l3 = false; ticks(160); };
        const Ratings es9 = {{48, 50, 82, 42}}, k17 = {{40, 42, 85, 38}}, duke = {{50, 52, 80, 46}};
        g_own = {{P4, {}, true, 0x7A78C04D}, {P3, {}, true, 0x7A78C04D}, {P2, {{PB, {}}}, true, 0x1D2757A5}}; Sleep(1100); g_hand = P2; script(); on(1); card(P3, k17); ticks(100);
        check("roue : comparee a l'arme en main, une seule ligne avec L3", is(0, 50, 40, 1, 0) && band() == "Compared to: Duke 1922 (2/2)" && command() && g_drawn == 1 && icon("l3") == 550 && icon("lb") == -1 && icon("rb") == -1);
        notify(g_panel + 0x29); ticks(400); check("roue : titre annonce apres les barres, la ligne reste", is(0, 50, 40, 1, 0) && band() == "Compared to: Duke 1922 (2/2)" && command());
        header(g_panel); ticks(260); const bool thrown = !command() && band().empty(); card(P3, k17); ticks(20); notify(g_panel + 0x29); ticks(260); check("roue : objet sans notes, puis une arme", thrown && is(0, 50, 40, 1, 0) && command());
        press(); { g_other = true; ticks(120); g_other = false; ticks(160); } check("roue : LB et RB restent au jeu", is(0, 50, 40, 1, 0) && band().find("Duke 1922") != std::string::npos);
        l3(); check("roue : L3 change d'arme", is(0, 48, 40, 1, 0) && band() == "Compared to: Girardi ES9 (1/2)");
        card(P2, duke); ticks(60); const bool kept = is(0, 48, 50, 2, 1); on(10); const bool closed = !command() && band().empty(); on(2); card(P2, duke); ticks(60); check("roue : choix garde jusqu'a sa fermeture ; l'arme en main n'est pas comparee", kept && closed && plain(duke) && !command());
        card(P4, es9); ticks(60); *buttons = 0x40; ticks(120); *buttons = 0; ticks(160); const bool by_pad = is(0, 40, 48, 2, 1); g_keyboard = true; g_key(0, VK_TAB, 1, 0); ticks(260); const bool tab = is(0, 40, 48, 2, 1); g_key(0, 'G', 1, 0); ticks(260); g_keyboard = false; check("roue : L3 a la manette, G au clavier, pas Tab", by_pad && tab && is(0, 50, 48, 1, 0));
        g_speed = 3; ticks(1300); const bool walk = command(); g_speed = 0; at<u8>(g_panel, 0x90) = 0; notify(g_panel + 0x90); ticks(60); const bool items = !command(); at<u8>(g_panel, 0x90) = 1; check("roue : ouverte en marchant, rien sur la page des objets", walk && items);
        { // Lucia on 29/12: the Duke on her, the others in the trunk, all in the same slot
          g_own[0].trunk = g_own[1].trunk = true; Sleep(1100); ticks(60); g_hand = P2; script(); card(P2, duke); ticks(60); l3(); const bool alone = plain(duke) && !command(); card(P3, k17); ticks(60);
          check("roue : armes du coffre jamais proposees, comparees a celle qu'elle porte", alone && is(0, 50, 40, 1, 0) && band() == "Compared to: Duke 1922" && command());
          { command(); const int alone_empty = g_empty; check("roue : une seule arme, pas de bouton, le texte va jusqu'au bord", alone_empty <= 6 && g_drawn == 1); }
          g_own[2].trunk = true; Sleep(1100); ticks(60); card(P4, es9); ticks(60); const bool none = plain(es9) && !command(); l3(); check("roue : rien sur elle, L3 ne fait rien", plain(es9) && !command() && band().empty()); g_equipped = false; Sleep(1100); ticks(60); card(P3, k17); ticks(60);
          check("roue : rien sur elle, fiche du jeu ; sans reponse du jeu, comme avant", none && command()); g_equipped = true; for (auto& o : g_own) o.trunk = false; g_no_data = true; Sleep(1100); ticks(60); card(P4, es9); ticks(60); check("roue : arme sans donnees chez le jeu, pas comparee", plain(es9) && !command()); g_no_data = false; Sleep(1100); ticks(60); }
        { g_own[2].parts.push_back({0x0CB1AC53, {}}); Sleep(1100); ticks(60); const Ratings twice = {{50, 56, 76, 43}}; g_hand = P3; script(); card(P2, twice); ticks(60); const bool own = is(0, 40, 50, 2, 1) && is(1, 42, 52, 2, 1);
          const Ratings other = {{50, 56, 75, 43}}; card(P2, other); ticks(60); check("roue : pieces de la variante comptees en trop par le jeu, retirees", own && is(1, 42, 56, 2, 1)); g_hand = P2; g_own[2].parts.pop_back(); Sleep(1100); ticks(60); }
        { on(10); u8* heap2 = (u8*)VirtualAlloc(heap + 0x400000, 0x200000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); if (!heap2) heap2 = (u8*)VirtualAlloc(0, 0x200000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);  // another game loaded: the old one stays in memory
          u8 *root2 = heap2 + 0x54330, *panel2 = heap2 + 0xF5670; memcpy(root2, root, 0x1D0); memcpy(panel2, g_panel, 0x140); at<u64>(panel2, 0x98) = (u64)obj(); at<u64>(root2, 0x168) = (u64)panel2; g_panel = panel2; root = root2; on(1); card(P4, es9); ticks(200); check("autre partie chargee : la nouvelle roue est trouvee", is(0, 50, 48, 1, 0) && command() && g_drawn == 1); }
        on(10); g_shop = shop; g_panel = panel; g_hand = P3; card(P1, p1); ticks(60); const bool hand = is(0, 40, 42, 2, 1) && command() && g_drawn == 2; g_hand = 0; ticks(60); check("magasin apres la roue : l'arme en main d'abord, deux lignes", hand && is(0, 48, 42, 1, 0));
        for (auto& o : g_own) o.trunk = true; g_own[2].trunk = false; Sleep(1100); card(P1, p1); ticks(60); const std::string first = band(); std::set<std::string> all = {first}; for (int i = 0; i < 5; i++) { g_other = true; ticks(120); g_other = false; ticks(160); all.insert(band()); }
        check("magasin : tout ce qu'on possede, l'arme portee d'abord, puis celles du coffre", first.find("Duke 1922 (1/") != std::string::npos && all.size() == g_own.size() && command());
        for (auto& o : g_own) o.trunk = true; Sleep(1100); card(P1, p1); ticks(60); check("magasin : rien sur elle, les armes du coffre sont comparees", !plain(p1) && command() && !band().empty());
        card(R1, {{70, 60, 40, 80}}); ticks(60); const bool none = plain({{70, 60, 40, 80}}) && !command() && band().empty(); press(); { g_other = true; ticks(120); g_other = false; ticks(160); } l3();
        check("magasin : aucune arme de ce type, fiche du jeu, boutons sans effet", none && plain({{70, 60, 40, 80}}) && !command() && band().empty());
        { const Ratings taser = {{10, 40, 90, 20}}, assault = {{50, 60, 58, 62}}, tactical = {{48, 78, 56, 70}}; auto see = [&](u32 w, const Ratings& r) { card(w, r); ticks(60); return band(); }; auto next = [&] { g_other = true; ticks(120); g_other = false; ticks(160); return band(); };
          g_own = {{T1, {}, true, 0x1D2757A5}, {P2, {{PB, {}}}, true, 0x1D2757A5, true}}; Sleep(1100); see(P1, p1); ticks(60);
          const std::string a = see(T1, taser); check("rayons du vendeur : le taser est compare au pistolet, sinon a rien", a == (known ? "Compared to: Duke 1922" : "") && command() == known);
          const std::string b = see(P1, p1); check("rayons : un pistolet est compare a un pistolet avant le taser, meme range", b == (known ? "Compared to: Duke 1922 (1/2)" : "Compared to: Duke 1922"));
          if (known) { const std::string n = next(); check("rayons : le taser vient ensuite", n == "Compared to: Taser X26 (2/2)" && is(0, 10, 42, 2, 1)); next(); }
          const std::string p4 = see(P4, {{48, 50, 82, 42}}); check("rayons : arme vendue nulle part, comparee a son type", p4 == "Compared to: Duke 1922");
          g_own = {{R2, {}, true, 0x1D2757A5}, {R1, {}, true, 0x1D2757A5}}; Sleep(1100); see(P1, p1); ticks(60);
          const std::string s = see(R3, assault); check("rayons : le fusil du meme rayon, pas celui d'un autre", s == (known ? "Compared to: Laird 350" : "Compared to: Mediator (1/2)"));
          const std::string t = see(R2, tactical); check("rayons : seul de son rayon, compare a son type", t == "Compared to: Laird 350" && command());
          g_own = {{R1, {}, true, 0x1D2757A5}, {R3, {}, true, 0x1D2757A5}}; Sleep(1100); see(P1, p1); ticks(60);
          const std::string first = see(R2, tactical), second = next(); see(P1, p1); check("rayons : sans arme du rayon, celles du type, et le choix est garde", first == "Compared to: Laird 350 (1/2)" && second == "Compared to: Duke 556 (2/2)" && see(R2, tactical) == second); }
        g_own = {{P2, {{PB, {}}}, true, 0x1D2757A5}}; Sleep(1100); }
    { // Realistic Guns: other words on the same labels, changed while the game runs
        g_shown[P2] = "Colt M1911"; Sleep(1100); card(P1, p1); ticks(60); const std::string real = band(); g_shown.clear(); Sleep(1100); card(P1, p1); ticks(60);
        check("noms d'un autre mod : affiches, puis ceux d'origine s'il les retire", (real == (known ? "Compared to: Colt M1911" : "Compared to: Duke 1922")) && band() == "Compared to: Duke 1922");
        g_shown[P2] = "Colt M1911"; g_reads_fail = true; Sleep(1100); card(P1, p1); ticks(60); const std::string kept = band(); g_reads_fail = false; ticks(60); check("noms : une erreur du jeu ne bloque rien", kept == "Compared to: Duke 1922" && is(0, 50, 42, 1, 0)); g_shown.clear();
        check("noms : lus sous le verrou du jeu, toujours rendu", !g_locked && !g_unlocked_reads); }
    card(P1, p1); ticks(40); check("toujours en marche a la fin", is(0, 50, 42, 1, 0)); check("aucune fonction inconnue appelee", !g_wrong);
    std::string log; if (FILE* f = fopen((dir + "weapon_compare.log").c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) log.append(b, n); fclose(f); }
    check("journal : controle des notes", log.find("\"FF-50\" 42 52 84 44, worked out as sold: 42 52 84 44, same; compared with Duke 1922") != std::string::npos && log.find("\"Duke 1922\" 60 54 75 46, worked out with my parts: 60 54 75 46, same") != std::string::npos);
    check("journal : armes portees", log.find("carried: 2 weapons among 3 items") != std::string::npos && log.find("\"Duke 1922\" in 1D2757A5") != std::string::npos);
    check("journal : variante reconnue", log.find("\"Duke 1922\" 50 50 76 43, worked out as sold: 55 48 80 46, a variant") != std::string::npos && log.find("parts of the variant 0CB1AC53") != std::string::npos);
    check("journal : rayons lus dans le jeu, ou absents sans gener", (log.find("shelves of the shops: 7 items sorted") != std::string::npos) == known && (log.find("shelves of the shops: not found") != std::string::npos) == !known);
    check("textes courts", against_text("Fortune & Son Moreland 850", 2, 3, true) == "Compar\xC3\xA9 \xC3\xA0 : Moreland 850 (2/3)" && against_text("Hawk & Little .38", 1, 1, false) == "Compared to: Hawk & Little .38" && against_text("", 1, 2, true) == "Compar\xC3\xA9 \xC3\xA0 : mon arme (1/2)");
    check("textes courts : noms du jeu, a espaces insecables", against_text("Fortune\xC2\xA0&\xC2\xA0Son Laird\xC2\xA0" "350", 1, 1, true) == "Compar\xC3\xA9 \xC3\xA0 : Laird 350" && against_text("Hawk\xC2\xA0&\xC2\xA0Little Mediator", 1, 1, false) == "Compared to: Mediator" && against_text("Hawk\xC2\xA0&\xC2\xA0Little .38", 1, 1, false) == "Compared to: Hawk & Little .38");
    check("la fiche du jeu ne recoit aucun texte", !at<u8>(g_panel, 0x50) && !at<u32>(g_panel, 0x54));
    { const char* made = "names: error in the function of the game"; const size_t at = log.find(made); if (known && at != std::string::npos) log.erase(at, strlen(made)); check("journal : aucune erreur, sauf celle provoquee", (at != std::string::npos) == known && log.find("error") == std::string::npos); }
    printf("%d controles, %d echec(s)\n", done, bad); return bad != 0;
}
