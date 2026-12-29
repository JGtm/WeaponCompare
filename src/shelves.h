// How the gun shops sort the weapons: the taser with the pistols, assault and tactical rifles apart. Read from the game, never written here:
// a list holds shelves, a shelf holds items or other shelves. Without them, the type of the weapon alone counts.
#pragma once
static const u64 R_SHELVES = 0x3E9BF10; static const u32 ALL_WEAPONS = 0xE7D23526;  // the function that finds a list; the list with every weapon sold
static const short S_SHELVES[0x17] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x05, ANY, ANY, ANY, ANY, 0x48, 0x85, 0xC0, 0x75, 0x1F};
static std::map<u32, u32> g_shelf;  // by weapon

template <class T> static std::vector<T> run_of(u64 at) {  // where the items are, then how many
    std::vector<T> r; u64 p; unsigned short n; if (!get(at, &p) || !get(at + 8, &n) || !n || n > 2000) return r;
    r.resize(n); if (!peek(p, r.data(), n * sizeof(T))) r.clear(); return r;
}
struct List { u32 id, a; u64 shelves; u32 count, b; u64 own[2]; };  // a list of the game
struct Sold { u32 item, other[5]; };
static_assert(sizeof(List) == 0x28 && sizeof(Sold) == 0x18, "lists of the shops");
static void read_shelf(u64 at, int depth) {
    u32 id; if (depth > 6 || !get(at, &id)) return;
    for (auto& s : run_of<Sold>(at + 0x28)) if (s.item) g_shelf.insert({s.item, id});
    for (u64 s : run_of<u64>(at + 0x18)) read_shelf(s, depth + 1);
}
static void read_shelves() {  // in the tick, until the game has them
    static int tries = 0; if (!g_shelf.empty() || tries >= 5) return; tries++;
    const vise_host_api_v1* h = g_host; vise_target_image_info_v1 i = {}; i.size = sizeof i; u8 c[sizeof S_SHELVES / sizeof *S_SHELVES];
    bool ok = h->target_image && h->target_image(h->ctx, &i) == VISE_OK && i.base_address && peek(i.base_address + R_SHELVES, c, sizeof c); for (size_t k = 0; ok && k < sizeof c; k++) ok = S_SHELVES[k] == ANY || S_SHELVES[k] == c[k];
    if (!ok) { tries = 5; say("shelves of the shops: not found, the type of the weapons alone counts"); return; }
    int d; memcpy(&d, c + 14, 4); u64 all; if (!get(i.base_address + R_SHELVES + 18 + d, &all) || !all) return;
    for (auto& l : run_of<List>(all + 0x10)) if (l.id == ALL_WEAPONS) for (u64 s : run_of<u64>((u64)&l.shelves)) read_shelf(s, 0);
    if (!g_shelf.empty()) say("shelves of the shops: %d items sorted", (int)g_shelf.size());
}
static u32 shelf_of(u32 weapon) { auto f = g_shelf.find(weapon); return f == g_shelf.end() ? 0 : f->second; }
