// The picture of the command at the bottom right, drawn like the game's own: narrow white capitals with a black edge, then the key.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#pragma comment(lib, "gdi32.lib")

struct Picture { int w = 0, h = 0, edge = 0; std::vector<unsigned char> rgba; };  // edge: width of the black edge, inside the picture

// White text on black with a font of Windows; returns its coverage, one byte per pixel. px: height of the capitals.
static std::vector<unsigned char> letters(const std::wstring& t, const wchar_t* font, float px, int* w, int* h) {
    std::vector<unsigned char> r; *w = *h = 0; HDC dc = CreateCompatibleDC(0); if (!dc) return r;
    HFONT f = CreateFontW(-(int)lroundf(px / 0.71f), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, font);
    HGDIOBJ of = f ? SelectObject(dc, f) : 0; SIZE s = {}; TEXTMETRICW m = {};
    if (GetTextExtentPoint32W(dc, t.c_str(), (int)t.size(), &s) && GetTextMetricsW(dc, &m) && s.cx > 0 && s.cx < 4000 && s.cy < 500) {
        BITMAPINFO b = {}; b.bmiHeader.biSize = sizeof b.bmiHeader; b.bmiHeader.biWidth = s.cx; b.bmiHeader.biHeight = -s.cy; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32; void* bits = 0;
        if (HBITMAP bmp = CreateDIBSection(dc, &b, DIB_RGB_COLORS, &bits, 0, 0)) {
            HGDIOBJ ob = SelectObject(dc, bmp); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255)); TextOutW(dc, 0, 0, t.c_str(), (int)t.size()); GdiFlush();
            r.resize((size_t)s.cx * s.cy); for (size_t i = 0; i < r.size(); i++) r[i] = ((unsigned char*)bits)[i * 4 + 1];
            *w = s.cx; *h = m.tmAscent; SelectObject(dc, ob); DeleteObject(bmp);
        }
    }
    if (of) SelectObject(dc, of); if (f) DeleteObject(f); DeleteDC(dc); return r;
}

// space: width kept empty for the game's own button, drawn by the script; 0 draws the key here; -1: no button, the text ends at the right. screen: height of the screen in pixels. The sizes come from the game's pause menu at 1920x1200.
static Picture command_picture(const std::wstring& text, const std::wstring& key, bool round, float screen, int space) {
    Picture p; const float cap = screen * 0.0153f, edge = (std::max)(1.f, screen * 0.0017f), keycap = cap * (key.size() > 1 ? 0.62f : 0.9f); int tw, tb, kw, kb;
    std::vector<unsigned char> t = letters(text, L"Bahnschrift SemiCondensed", cap, &tw, &tb), k = letters(key, L"Bahnschrift", keycap, &kw, &kb); if (t.empty() || k.empty()) return p;
    const int side = space < 0 ? 0 : space ? space : (std::max)((int)lroundf(screen * (round ? 0.0235f : 0.0204f)), kw + (int)lroundf(cap * 0.35f)), gap = space < 0 ? 0 : (int)lroundf(screen * 0.0135f), m = (int)ceilf(edge) + 1;
    p.edge = m; p.w = m + tw + gap + side + m; p.h = (int)lroundf(screen * 0.0254f) + 2 * m; const float mid = p.h / 2.f;
    std::vector<float> white((size_t)p.w * p.h), ink(white.size());
    auto put = [&](std::vector<float>& to, const std::vector<unsigned char>& g, int w, int base, float px, int x0) {  // capitals centred on the middle line
        const int rows = (int)g.size() / w, y0 = (int)lroundf(mid + px / 2) - base;
        for (int y = 0; y < rows; y++) for (int x = 0; x < w; x++) { int X = x0 + x, Y = y0 + y; if (X >= 0 && X < p.w && Y >= 0 && Y < p.h) to[(size_t)Y * p.w + X] = (std::max)(to[(size_t)Y * p.w + X], g[(size_t)y * w + x] / 255.f); }
    };
    put(white, t, tw, tb, cap, m);
    const int kx = m + tw + gap; const float half = side / 2.f, corner = round ? half : side * 0.2f;
    if (!space) for (int y = 0; y < p.h; y++) for (int x = kx - 1; x < p.w; x++) {  // the key: distance to a rounded square
        float dx = fabsf(x + 0.5f - (kx + half)) - (half - corner), dy = fabsf(y + 0.5f - mid) - (half - corner), d = hypotf((std::max)(dx, 0.f), (std::max)(dy, 0.f)) + (std::min)((std::max)(dx, dy), 0.f) - corner;
        float& v = white[(size_t)y * p.w + x]; v = (std::max)(v, (std::min)(1.f, (std::max)(0.f, 0.5f - d)));
    }
    if (!space) put(ink, k, kw, kb, keycap, kx + (side - kw) / 2);
    p.rgba.resize(white.size() * 4); const int R = (int)ceilf(edge);
    for (int y = 0; y < p.h; y++) for (int x = 0; x < p.w; x++) {
        float black = 0; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) {
            int X = x + i, Y = y + j; if (X < 0 || Y < 0 || X >= p.w || Y >= p.h) continue;
            black = (std::max)(black, white[(size_t)Y * p.w + X] * (std::min)(1.f, (std::max)(0.f, edge + 0.5f - hypotf((float)i, (float)j))));
        }
        const size_t n = (size_t)y * p.w + x; const float v = white[n], a = v + black * (1 - v); unsigned char* o = &p.rgba[n * 4];
        o[0] = o[1] = o[2] = a > 0 ? (unsigned char)lroundf(255 * v * (1 - ink[n]) / a) : 0; o[3] = (unsigned char)lroundf(255 * a);
    }
    return p;
}
