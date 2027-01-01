// The two lines this mod shows above the card, each with its button, and what works them: the way to compare (RB) and the weapon to compare
// with (LB, or L3 in the weapon wheel; no button when there is only one). The game has no command of its own for these buttons on this screen, so they are drawn
// here, like the game's; the pictures of the buttons are the game's, drawn by scripts\weapon_compare.luau. Nothing here touches the game's memory.
#pragma once
#include <xinput.h>
#include "command.h"
#pragma comment(lib, "user32.lib")

enum Pad { KEYBOARD, XBOX, PLAYSTATION };
enum Command { WAY, WEAPON, COMMANDS };
enum Button { LB, RB, L3, PICTURES };
struct Line { std::string text; bool button = false; };  // no text: hidden
static Line g_line[COMMANDS]; static SRWLOCK g_line_lock = SRWLOCK_INIT;  // written by the tick, read by the drawing
static volatile LONG g_pad = XBOX; static volatile LONG64 g_until = 0;
static volatile LONG g_in_wheel = 0;  // the weapon wheel: one line, with L3
static int g_x = 982, g_y = -1, g_key[COMMANDS + 1] = {'Q', VK_TAB, 'G'}; static bool g_swap = false;  // Q and Tab: what VODKA makes RB and LB of; G: for the wheel, where Tab is held. Thousandths of the screen: right end and middle of the lower line; -1: just above the card; swap: LB and RB the other way round
static volatile LONG g_key_hit[COMMANDS + 1] = {0, 0, 0}, g_way_key = 0;  // way key: the one of RB is held
static volatile LONG g_in_car = 0;  // the card of a car: RB for both lines, pressed or held. LB opens the weapon wheel in the street, which closes the card
static bool on_left(int k) { return !g_in_car && (k == WEAPON) != g_swap; }
static int picture_of(int k) { return g_in_wheel ? L3 : on_left(k) ? LB : RB; }
// The game lays its interface out for 1920 x 1080, keeps its shape and pins the card to the bottom: 1200 lines or 1440, what is above the card is not at the same part of the height.
struct Screen { float w, h, unit; };  // unit: one of these 1080 lines, in pixels
static volatile LONG g_screen[2] = {1920, 1080};
static Screen screen_of(float w, float h) { return {w, h, (std::min)(w / 1920, h / 1080)}; }
static Screen screen() { return screen_of((float)g_screen[0], (float)g_screen[1]); }
static const float ABOVE_CARD = 540, LINE = 48, LETTERS = 1200;  // middle of the lower line, from the bottom: the button of the pages (R3) ends at 498; between the lines; the height the letters were measured for
static volatile LONG g_line_at = 0;  // the same height for the card on screen, in tenths (follow.h); 0: not known
static double line_y(int k, const Screen& s) { return (g_y < 0 ? s.h - (g_line_at ? g_line_at / 10.0 : ABOVE_CARD) * s.unit : s.h * g_y / 1000.0) - (g_in_wheel ? 0 : k) * LINE * s.unit; }

static const u32 DRAW_NEEDS = offsetof(vise_draw_api_v1, destroy_canvas) + sizeof(void*);
static struct { u32 id; std::string what; Picture p; } g_canvas[COMMANDS] = {};  // the picture VISE holds: made again only when it changes
static std::wstring wide(const std::string& s) { std::wstring w(s.size(), 0); w.resize(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], (int)w.size())); return w; }
static std::string button_name(int k, LONG pad) {
    if (g_in_wheel) return pad == KEYBOARD ? std::string(1, (char)g_key[COMMANDS]) : "L3";
    if (g_in_car) k = WAY; if (pad == KEYBOARD) return g_key[k] == VK_TAB ? "TAB" : std::string(1, (char)g_key[k]);
    return pad == PLAYSTATION ? (on_left(k) ? "L1" : "R1") : on_left(k) ? "LB" : "RB";
}
// The game's own pictures: the script says every second how wide they are, against the height of a round button, and is told where to draw.
static const char BUTTONS[] = "weapon_compare:buttons", COMMAND[] = "weapon_compare:command";
static vise_handle_t g_buttons_event = {0, 0}; static volatile LONG g_wide[PICTURES] = {0, 0, 0}; static volatile LONG64 g_wide_at = 0;  // thousandths; L3 can be missing
static void VISE_CALL on_buttons(void*, vise_str_view_t, vise_str_view_t p) {
    const std::string s(p.data ? p.data : "", p.data ? p.len : 0); double v[PICTURES]; static const char* const N[PICTURES] = {"\"lb\":", "\"rb\":", "\"l3\":"};
    for (int i = 0; i < PICTURES; i++) { const size_t a = s.find(N[i]); v[i] = a == std::string::npos ? 0 : atof(s.c_str() + a + 5); if (!(v[i] > 0.3 && v[i] < 4)) { if (i != L3) return; v[i] = 0; } }
    for (int i = 0; i < PICTURES; i++) InterlockedExchange(&g_wide[i], (LONG)(v[i] * 1000));
    InterlockedExchange64(&g_wide_at, (LONG64)GetTickCount64());
}
static bool game_pictures() { return g_pad == XBOX && g_wide[g_in_wheel ? L3 : LB] && (LONG64)GetTickCount64() - g_wide_at < 3000; }
static void VISE_CALL on_hud(void*, const vise_draw_api_v1* d) {
    if (!d || d->size < DRAW_NEEDS || d->viewport_height < 1 || d->viewport_width < 1) return;
    InterlockedExchange(&g_screen[0], (LONG)d->viewport_width); InterlockedExchange(&g_screen[1], (LONG)d->viewport_height); const Screen s = screen_of(d->viewport_width, d->viewport_height); const float high = LETTERS * s.unit;
    if ((LONG64)GetTickCount64() > g_until) return;
    Line line[COMMANDS]; AcquireSRWLockShared(&g_line_lock); for (int k = 0; k < COMMANDS; k++) line[k] = g_line[k]; ReleaseSRWLockShared(&g_line_lock);
    const bool theirs = game_pictures(); const LONG pad = g_pad;
    for (int k = 0; k < COMMANDS; k++) {
        if (line[k].text.empty()) continue;
        // room kept empty: for the picture of the game, or for no button at all, so that both lines end at the same place. The line of the wheel is alone: no room
        const LONG thousandths = theirs ? (LONG)g_wide[picture_of(k)] : 1000; const int space = g_in_wheel && !line[k].button ? -1 : theirs || !line[k].button ? (std::max)(1, (int)lroundf(high * 0.0254f * thousandths / 1000)) : 0;
        const std::string key = button_name(k, pad), what = line[k].text + "|" + key + "|" + std::to_string((int)high) + "|" + std::to_string(space);
        auto& c = g_canvas[k]; Picture& p = c.p;
        if (what != c.what) {
            if (c.id) d->destroy_canvas(d->ctx, c.id);
            std::wstring w = wide(line[k].text); CharUpperBuffW(&w[0], (DWORD)w.size());
            c.id = 0; c.what = what; p = command_picture(w, wide(key), false, high, space);
            if (!p.rgba.empty()) c.id = d->create_canvas(d->ctx, p.w, p.h);
            if (c.id && !d->update_canvas(d->ctx, c.id, p.rgba.data(), p.rgba.size(), p.w * 4)) { d->destroy_canvas(d->ctx, c.id); c.id = 0; }
            static bool told = false; if (!c.id && !told) { told = true; say("the command cannot be drawn"); }
        }
        if (!c.id) continue;
        const float x = floorf(d->viewport_width * g_x / 1000 + 0.5f) - p.w + p.edge, y = floorf((float)line_y(k, s) - p.h / 2.f + 0.5f);
        d->draw_canvas(d->ctx, c.id, (std::max)(0.f, x), (std::max)(0.f, y), (float)p.w, (float)p.h, 1, 1, 1, 1);
    }
}
static void VISE_CALL on_key(void*, uint32_t vk, int32_t down, uint32_t mods) {  // may be another thread: only notes it
    if (vk == (uint32_t)g_key[WAY]) InterlockedExchange(&g_way_key, down != 0);
    if (!down || mods & (VISE_KEY_MOD_REPEAT | VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT)) return;
    for (int k = 0; k <= COMMANDS; k++) if (vk == (uint32_t)g_key[k]) InterlockedExchange(&g_key_hit[k], 1);
}
static bool sony_pad() {  // is a pad made by Sony plugged in, by cable or Bluetooth
    UINT n = 0; if (GetRawInputDeviceList(0, &n, sizeof(RAWINPUTDEVICELIST)) || !n || n > 256) return false;
    std::vector<RAWINPUTDEVICELIST> v(n); n = GetRawInputDeviceList(v.data(), &n, sizeof v[0]); if (n == (UINT)-1) return false;
    for (UINT i = 0; i < n && i < v.size(); i++) {
        RID_DEVICE_INFO d = {}; d.cbSize = sizeof d; UINT z = sizeof d; if (v[i].dwType != RIM_TYPEHID || (int)GetRawInputDeviceInfoW(v[i].hDevice, RIDI_DEVICEINFO, &d, &z) <= 0) continue;
        if (d.hid.dwVendorId == 0x054C && d.hid.usUsagePage == 1 && (d.hid.usUsage == 4 || d.hid.usUsage == 5)) return true;
    }
    return false;
}
static WORD xinput_buttons() {
    typedef DWORD(WINAPI * Get)(DWORD, XINPUT_STATE*); static Get state = 0; static bool looked = false; static ULONGLONG next = 0; static bool there[4] = {};
    if (!looked) { looked = true; HMODULE m = LoadLibraryW(L"xinput1_4.dll"); if (m) state = (Get)GetProcAddress(m, "XInputGetState"); }
    XINPUT_STATE s = {}; ULONGLONG now = GetTickCount64(); if (!state) return 0;
    const bool look = now >= next; if (look) next = now + 1000; WORD all = 0;  // asking for a pad that is not there is slow. All of them count: the first can be one nobody holds
    for (int i = 0; i < 4; i++) if (there[i] || look) { there[i] = state(i, &s) == 0; if (there[i]) all |= s.Gamepad.wButtons; }
    return all;
}
static void prompt_settings(const char* ini) {
    char b[16] = ""; static const char* const NAME[COMMANDS + 1] = {"key", "key_weapon", "key_wheel"};
    for (int i = 0; i <= COMMANDS; i++) {
        GetPrivateProfileStringA("WeaponCompare", NAME[i], "", b, sizeof b, ini); const char k = b[0] >= 'a' && b[0] <= 'z' ? b[0] - 32 : b[0];
        if (!_stricmp(b, "tab")) g_key[i] = VK_TAB; else if (!b[1] && ((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9'))) g_key[i] = k;
    }
    GetPrivateProfileStringA("WeaponCompare", "button", "rb", b, sizeof b, ini); g_swap = !_stricmp(b, "lb");
    auto at = [&](const char* n, int d) { char t[16]; GetPrivateProfileStringA("WeaponCompare", n, "", t, sizeof t, ini); char* e; const double v = strtod(t, &e); return e != t && !*e && v >= 0 && v <= 100 ? (int)lround(v * 10) : d; };
    g_x = at("prompt_x", 982); g_y = at("prompt_y", -1);
}
