// The comparison itself: no game, no VISE. Ratings are in tenths, as the game counts them.
#pragma once
#include <cmath>
#include <string>

enum Mode { WITH_PARTS, STOCK, OFF, MODES };
struct Ratings { int v[4]; };  // damage, accuracy, handling, range
inline bool operator==(const Ratings& a, const Ratings& b) { for (int i = 0; i < 4; i++) if (a.v[i] != b.v[i]) return false; return true; }

// Which rating an item effect changes; -1: none.
static int rating_of(unsigned effect_type) {
    switch (effect_type) { case 0x274FD2E4: return 0; case 0x923A16FE: return 1; case 0x0E0EA75B: return 2; case 0x1D7F9A9E: return 3; }
    return -1;
}

struct Shown { unsigned weapon; Ratings now, stock; bool part_preview, changed; };  // the card of the game; stock: that weapon as sold; changed: a weapon of the player, given parts at the workshop
struct Mine { unsigned weapon; Ratings worn, stock; };                     // the weapon of the same type the player carries

// What the card shows, and what it is compared with; false: the card stays as the game draws it. "As sold" takes the parts off both weapons.
static bool reference(Mode mode, const Shown& s, const Mine* m, Ratings* now, Ratings* out) {
    *now = s.now; if (mode == OFF || !m || s.part_preview) return false;  // a part being tried keeps the game's green and red
    if (mode == STOCK && s.changed) *now = s.stock;
    *out = mode == STOCK ? m->stock : m->worn; return true;
}

// One bar. The game draws "from -> to" by itself; colour -1 none, 1 red, 2 the blue of nitro. The arrow goes with the blue.
struct Bar { float from, to, change; int colour; bool arrow; };
static Bar bar(int now, int ref, int max) {
    if (ref < 0) ref = 0; if (ref > max) ref = max;
    const int d = now - ref;
    return {ref / 10.0f, now / 10.0f, d / 10.0f, d > 0 ? 2 : d < 0 ? 1 : -1, d > 0};
}

// The two lines on screen: against which weapon, then how. They read as one: "COMPARE A : KLOSE K17", "AVEC SES PIECES".
static std::string way_text(Mode m, bool french) {
    static const char* const T[2][MODES] = {{"With its parts", "As sold", "Compare: off"}, {"Avec ses pi\xC3\xA8" "ces", "D'origine", "Comparer : non"}};
    return T[french][m];
}
static std::string short_name(const std::string& n) {  // "Fortune & Son Moreland 850": the model is enough. The game writes these names with no-break spaces, C2 A0
    std::string t; for (size_t i = 0; i < n.size(); i++) if (n.compare(i, 2, "\xC2\xA0") == 0) { t += ' '; i++; } else t += n[i];
    const size_t a = t.find(" & "), b = a == std::string::npos ? a : t.find(' ', a + 3); return t.size() > 18 && b != std::string::npos ? t.substr(b + 1) : t;
}
static std::string against_text(const std::string& name, int rank, int count, bool french) {
    std::string t = (french ? "Compar\xC3\xA9 \xC3\xA0 : " : "Compared to: ") + (name.empty() ? french ? "mon arme" : "my weapon" : short_name(name));
    return count > 1 ? t + " (" + std::to_string(rank) + "/" + std::to_string(count) + ")" : t;
}
