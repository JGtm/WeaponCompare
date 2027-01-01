// Where the game has laid out the weapon card, so that our lines stay just above it: in the weapon wheel its height changes from one weapon to
// the next. The game refreshes a text through one function: hooked to keep the last texts that say "Damage"; the card is a few parents above the
// one on screen. Read only. Anything unexpected (another version of the game): not followed, and the lines keep their fixed height.
#pragma once
typedef u64 (*Refresh)(u64 text, u64 how);
static const u64 R_REFRESH = 0xB85300, V_TEXT = 0x61A2C90, V_BARS = 0x631AD00, V_CARD = 0x63100A0;  // the function; the kinds of the text, of the list of bars, of the card
static const u8 S_REFRESH[19] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x89, 0xD6, 0x8A, 0x91, 0xDC, 0x01, 0x00, 0x00};
static const int BARS_AT = 4, CARD_AT = 5, DEEPEST = 24, TEXTS = 32; static const float GAP = 24;  // parents above the text; from the top of the card to the middle of the lower line: the row of the pages (dots and button), when there is one, is part of the card
static Refresh g_refresh = 0; static u64 g_image = 0; static volatile LONG64 g_texts[TEXTS] = {}; static volatile LONG g_text_at = 0;
static int g_follow = 0;  // 1: hooked; -1: not possible

static u64 my_refresh(u64 text, u64 how) {  // any thread, for every text of the game: the game reads the same object right after
    if (*(const u32*)(text + 0x198) == 0x0968799F) note_car_text(text);  // "Speed", on the card of a car
    if (*(const u32*)(text + 0x198) == 0x11C4AAB3) {
        bool known = false; for (int i = 0; i < TEXTS && !known; i++) known = (u64)g_texts[i] == text;
        if (!known) InterlockedExchange64(&g_texts[(u32)(InterlockedIncrement(&g_text_at) - 1) % TEXTS], (LONG64)text);
    }
    return g_refresh(text, how);
}
// From the text up to the whole screen, all of it shown: how far the top of the card is from the bottom, in 1080 lines.
static bool top_of(u64 text, float* top) {
    u8 o[0x160]; u32 label; u64 at = text; float card[4] = {}, box[4];  // width, height, x, y
    if (!get(text + 0x198, &label) || label != 0x11C4AAB3) return false;
    for (int up = 0; up < DEEPEST; up++) {
        if (!peek(at, o, sizeof o) || !o[0x155]) return false;
        const u64 kind = *(u64*)o - g_image; memcpy(box, o + 0x118, sizeof box);
        if ((!up && kind != V_TEXT) || (up == BARS_AT && kind != V_BARS) || (up == CARD_AT && kind != V_CARD)) return false;
        if (up == CARD_AT) memcpy(card, box, sizeof card);
        at = *(u64*)(o + 0x70); if (at) continue;
        if (up <= CARD_AT || !(box[0] >= 640 && box[0] < 100000 && box[1] >= 360 && box[1] < 100000)) return false;
        const float unit = (std::min)(box[0] / 1920, box[1] / 1080), t = (box[1] - card[3]) / unit; if (!(t > 200 && t < 900 && card[2] > box[0] / 2)) return false;
        *top = t; return true;
    }
    return false;
}
static bool find_top(float* top) {  // the wheel keeps several cards and shows one
    static u64 last = 0; if (last && top_of(last, top)) return true;
    for (int i = 0; i < TEXTS; i++) { const u64 t = (u64)g_texts[i]; if (t && t != last && top_of(t, top)) { last = t; return true; } }
    return false;
}
static void hook_refresh() {  // after the two others, which the mod cannot do without
    static ULONGLONG next = 0; static int tries = 0; const vise_host_api_v1* h = g_host; const ULONGLONG now = GetTickCount64(); if (g_follow || !h || now < next) return; if (!next) { next = now + 200; return; } next = now + 1000;
    vise_target_image_info_v1 i = {}; i.size = sizeof i; if (!h->target_image || h->target_image(h->ctx, &i) != VISE_OK || !i.base_address) { g_follow = -1; say("the card is not followed: no image"); return; }
    g_image = i.base_address; static vise_handle_t hook = {0, 0}; vise_hook_desc_v1 d = {}; d.size = sizeof d; d.target_rva = R_REFRESH; d.detour = (void*)my_refresh; d.original = (void**)&g_refresh; d.expected = S_REFRESH; d.expected_len = sizeof S_REFRESH;
    const vise_status_t r = h->register_hook(h->ctx, &d, &hook); if (r == VISE_ERR_UNAVAILABLE && ++tries < 30) return;
    g_follow = r == VISE_OK ? 1 : -1; say("the card is %s: %s", g_follow > 0 ? "followed" : "not followed", vise_status_name(r));
}
// Before the lines are shown. False: wait a little, the card just opened is not laid out yet (the row of its pages can come 70 ms after the rest).
static bool place_lines(ULONGLONG since) {
    static ULONGLONG seen = 0; static bool wheel = false; static int told = 0; static ULONGLONG opened = 0, steady = 0; static float was = 0; static bool out = false; if (g_follow <= 0 || g_y >= 0) return true;
    const ULONGLONG now = GetTickCount64(); float top; if (opened != since) { opened = since; steady = now; out = false; }
    if (find_top(&top)) {
        if (fabsf(top - was) > 0.5f) { was = top; steady = now; } if (!out && now - since < 400 && now - steady < 120) return false; out = true;
        const LONG line = lroundf((top + GAP) * 10); seen = now; wheel = g_wheel; if (InterlockedExchange(&g_line_at, line) != line && told++ < 200) say("card: its top is at %.1f, the line at %.1f", top, line / 10.0);
        return true;
    }
    if (seen && now - seen < 500 && wheel == g_wheel) return out = true;  // from one card to the next
    if (seen && !out && now - since < 400) return false; out = true;
    if (InterlockedExchange(&g_line_at, 0) && told++ < 200) say("card: not found on screen, the line at its fixed height");
    return true;
}
