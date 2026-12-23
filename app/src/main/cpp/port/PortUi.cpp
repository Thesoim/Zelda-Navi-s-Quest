/*
 * Zelda Navi's Quest - Android port (The Soim)
 * Port elements drawn around the 4:3 game picture on the title and selection screens only:
 *   Telegram icon (top-left, opens the Telegram app), "Port By: The Soim" (bottom-left),
 *   "Release: v1.0.0" (bottom-right). The original menus are never touched.
 * Texts use the game's own bitmap font (pre-rendered by tools/gen_port_assets.py).
 */
#include "PortInternal.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace Port {

static SDL_Rect g_tgRect = { 0, 0, 0, 0 };
static bool g_tgVisible = false;
static SDL_FingerID g_pressFinger = -1;

static std::map<std::string, SDL_Rect> g_index;
static SDL_Texture* g_atlas = NULL;
static bool g_loaded = false;

static void loadIndex() {
    if (g_loaded && g_atlas != NULL) return;
    g_index.clear();
    g_atlas = texture("port/ui_en.png");          /* "Port By" / "Release" are identical in every language */
    std::ifstream f("port/ui_en.txt");
    std::string line;
    while (std::getline(f, line)) {
        std::istringstream is(line);
        std::string key;
        SDL_Rect r;
        if (is >> key >> r.x >> r.y >> r.w >> r.h) g_index[key] = r;
    }
    g_loaded = true;
}

/* align: 0 = x is the left edge, 2 = x is the right edge; y is the vertical centre */
static void drawText(const char* key, int x, int y, int k, int align) {
    std::map<std::string, SDL_Rect>::iterator it = g_index.find(key);
    if (it == g_index.end() || g_atlas == NULL) return;
    int w = it->second.w * k, h = it->second.h * k;
    SDL_Rect dst = { align == 0 ? x : x - w, y - h / 2, w, h };
    drawTex(g_atlas, &it->second, &dst);
}

void uiInit() { g_pressFinger = -1; }
void uiShutdown() {}
void uiReloadTextures() { g_loaded = false; g_atlas = NULL; }

void uiDraw() {
    g_tgVisible = false;
    Screen s = currentScreen();
    if (s != SCR_TITLE && s != SCR_MENU) return;
    loadIndex();

    const View& v = view();
    int bar = v.game.x > v.insetL ? v.game.x - v.insetL : 0;            /* free width beside the picture */
    int k = (int)std::floor((float)bar * 0.92f / 112.0f);
    int maxK = (int)std::floor(v.scale);
    if (k > maxK) k = maxK;
    if (k < 1) k = 1;
    int m = 3 * k + 4;

    /* Telegram: large pixel-art icon (one source pixel = f screen pixels) */
    int f = (int)std::floor(0.34f * (float)v.outH / 50.0f);   /* ~1.8x bigger than before, still capped by the free side bar below */
    int fmax = (int)std::floor((float)(bar > 0 ? bar : 50 * 2) * 0.9f / 50.0f);
    if (f > fmax) f = fmax;
    if (f < 2) f = 2;
    g_tgRect.x = v.insetL + m;
    g_tgRect.y = v.insetT + m;
    g_tgRect.w = g_tgRect.h = 50 * f;
    drawTex(texture("port/telegram.png"), NULL, &g_tgRect);
    g_tgVisible = true;

    int base = v.outH - v.insetB - m - 8 * k;
    drawText("port_by", v.insetL + m, base, k, 0);
    drawText("release", v.outW - v.insetR - m, base, k, 2);
}

static void openTelegram() {
    /* the Telegram app itself first; the web link only if the app is not installed */
    if (SDL_OpenURL(ZNSQ_TELEGRAM_APP_URL) != 0) {
        SDL_OpenURL(ZNSQ_TELEGRAM_URL);
    }
}

static bool onIcon(float x, float y) {
    return g_tgVisible && x >= g_tgRect.x && x < g_tgRect.x + g_tgRect.w &&
           y >= g_tgRect.y && y < g_tgRect.y + g_tgRect.h;
}

bool uiPointerDown(SDL_FingerID id, float x, float y) {
    if (g_pressFinger == -1 && onIcon(x, y)) {
        g_pressFinger = id;
        return true;
    }
    return false;
}

bool uiPointerMove(SDL_FingerID, float, float) { return true; }

bool uiPointerUp(SDL_FingerID id, float x, float y) {
    if (id != g_pressFinger) return true;
    g_pressFinger = -1;
    if (onIcon(x, y)) openTelegram();
    return true;
}

bool uiPageOpen() { return false; }
void uiClosePage() {}

} // namespace Port
