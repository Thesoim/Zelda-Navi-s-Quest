/*
 * Zelda Navi's Quest - Android port (The Soim)
 * On-screen touch controls: virtual stick(s) and pixel-art buttons.
 *
 * Every control produces the same logical key the keyboard has in the original game, so each one is
 * bound to its real function:
 *   stick          -> arrows (Link, 8 directions)            sword  -> Z   (hit / charge)
 *   navi stick     -> arrows + Ctrl (Navi)                   item   -> X   (selected object)
 *   carry          -> C (lift / throw)                       talk   -> Space (talk / read / open)
 *   run            -> Shift (boots)                          spells -> Ctrl + Z / X / C / V (Navi)
 *   menu -> G, map -> P, barter bag -> I, Oni Link -> O, help -> F1, pause (save / quit prompt) -> Esc
 * Shown only during real play (never on the title screen, menus, dialogues or cut-scenes).
 */
#include "PortInternal.h"

#include <cmath>
#include <cstring>

namespace Port {

enum Kind { K_STICK, K_NAVISTICK, K_BUTTON, K_SPELL };

struct Def {
    const char* name;
    int  rightAnchor;      /* 1: x measured from the right edge */
    float off;             /* horizontal distance from the anchored edge, in screen heights */
    float y;               /* vertical centre, in screen heights */
    float r;               /* radius, in screen heights */
    int  icon;             /* index in port/icons.png (-1: none) */
    int  key;              /* Keys */
    Kind kind;
};

static const Def DEF[NCTRL] = {
    /* C_STICK      */ { "stick",      0, 0.215f, 0.70f, 0.175f, -1, 0, K_STICK },
    /* C_NAVI_STICK */ { "navi_stick", 1, 0.100f, 0.45f, 0.085f, 15, 0, K_NAVISTICK },
    /* C_SWORD      */ { "sword",      1, 0.115f, 0.76f, 0.095f, 0, kZ, K_BUTTON },
    /* C_ITEM       */ { "item",       1, 0.335f, 0.76f, 0.075f, 1, kX, K_BUTTON },
    /* C_CARRY      */ { "carry",      1, 0.225f, 0.89f, 0.075f, 2, kC, K_BUTTON },
    /* C_TALK       */ { "talk",       1, 0.225f, 0.62f, 0.075f, 3, kSpace, K_BUTTON },
    /* C_RUN        */ { "run",        1, 0.075f, 0.60f, 0.050f, 4, kShift, K_BUTTON },
    /* C_HEAL       */ { "heal",       0, 0.070f, 0.30f, 0.045f, 5, kZ, K_SPELL },
    /* C_ATTACK     */ { "attack",     0, 0.165f, 0.30f, 0.045f, 6, kX, K_SPELL },
    /* C_DEFENSE    */ { "defense",    0, 0.260f, 0.30f, 0.045f, 7, kC, K_SPELL },
    /* C_ULTI       */ { "ulti",       0, 0.355f, 0.30f, 0.045f, 8, kV, K_SPELL },
    /* C_MENU       */ { "menu",       1, 0.055f, 0.185f, 0.045f, 9, kG, K_BUTTON },
    /* C_MAP        */ { "map",        1, 0.150f, 0.185f, 0.045f, 10, kP, K_BUTTON },
    /* C_BARTER     */ { "barter",     1, 0.055f, 0.300f, 0.045f, 11, kI, K_BUTTON },
    /* C_ONI        */ { "oni",        1, 0.150f, 0.300f, 0.045f, 12, kO, K_BUTTON },
    /* C_HELP       */ { "help",       1, 0.150f, 0.070f, 0.045f, 13, kF1, K_BUTTON },
    /* C_PAUSE      */ { "pause",      1, 0.055f, 0.070f, 0.045f, 14, kEscape, K_BUTTON },
};

struct Hold {
    SDL_FingerID id;
    int ctl;
    float dx, dy;          /* stick displacement in pixels */
};
static std::vector<Hold> g_holds;
static bool g_edit = false;

/* edit mode */
static SDL_FingerID g_dragId = -1;
static int g_dragCtl = -1;
static float g_dragOffX = 0, g_dragOffY = 0;
static SDL_FingerID g_pinchId = -1;
static float g_pinchStartDist = 0, g_pinchStartScale = 1;
static float g_pinchPrevX = 0, g_pinchPrevY = 0, g_dragLastX = 0, g_dragLastY = 0;

static int g_cineFrames = 0;

void touchInit() { g_holds.clear(); }
void touchSetEditMode(bool on) {
    g_edit = on;
    touchReleaseAll();
    g_dragId = g_pinchId = -1;
    g_dragCtl = -1;
}
bool touchEditMode() { return g_edit; }

/* ---------------------------------------------------------------- geometry */
static float ctlRadius(int i) {
    const View& v = view();
    const Settings& s = settings();
    return DEF[i].r * (float)v.outH * ((float)s.size / 100.0f) * s.layout[i].scale;
}

static void ctlCenter(int i, float* cx, float* cy) {
    const View& v = view();
    const Settings& s = settings();
    if (s.layout[i].custom) {
        *cx = s.layout[i].x * (float)v.outW;
        *cy = s.layout[i].y * (float)v.outH;
        return;
    }
    float H = (float)v.outH;
    if (DEF[i].rightAnchor) {
        *cx = (float)(v.outW - v.insetR) - DEF[i].off * H;
    } else {
        *cx = (float)v.insetL + DEF[i].off * H;
    }
    *cy = DEF[i].y * H;
    float minY = (float)v.insetT + ctlRadius(i), maxY = (float)(v.outH - v.insetB) - ctlRadius(i);
    if (*cy < minY) *cy = minY;
    if (*cy > maxY) *cy = maxY;
}

static bool ctlVisible(int i) {
    if (g_edit) return true;
    switch (i) {
        case C_NAVI_STICK: return naviMovable();
        case C_RUN: return hasBoots();
        case C_HEAL: return hasNaviSpell(0);
        case C_ATTACK: return hasNaviSpell(1);
        case C_DEFENSE: return hasNaviSpell(2);
        case C_ULTI: return hasNaviSpell(3);
        case C_BARTER: return hasBarterBag();
        case C_ONI: return oniLinkUnlocked();
        default: return true;
    }
}

static int hitTest(float x, float y, bool forEdit) {
    int best = -1;
    float bestRatio = 1e9f;
    for (int i = 0; i < NCTRL; i++) {
        if (!ctlVisible(i)) continue;
        float cx, cy;
        ctlCenter(i, &cx, &cy);
        float r = ctlRadius(i) * (DEF[i].kind == K_STICK ? 1.15f : 1.12f);
        if (forEdit) r = ctlRadius(i) * 1.1f;
        float d = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
        if (d <= r && d / r < bestRatio) {
            bestRatio = d / r;
            best = i;
        }
    }
    return best;
}

static int holdIndex(SDL_FingerID id) {
    for (size_t i = 0; i < g_holds.size(); i++) if (g_holds[i].id == id) return (int)i;
    return -1;
}

bool touchOwns(SDL_FingerID id) {
    return holdIndex(id) >= 0 || id == g_dragId || id == g_pinchId;
}

/* ---------------------------------------------------------------- finger events */
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

void touchDown(SDL_FingerID id, float x, float y) {
    if (g_edit) {
        int c = hitTest(x, y, true);
        if (c < 0) return;
        if (g_dragId == -1) {
            float cx, cy;
            ctlCenter(c, &cx, &cy);
            g_dragId = id;
            g_dragCtl = c;
            g_dragOffX = cx - x;
            g_dragOffY = cy - y;
            g_dragLastX = x; g_dragLastY = y;
        } else if (c == g_dragCtl && g_pinchId == -1) {
            g_pinchId = id;
            g_pinchPrevX = x; g_pinchPrevY = y;
            float d = std::sqrt((g_pinchPrevX - g_dragLastX) * (g_pinchPrevX - g_dragLastX) +
                                (g_pinchPrevY - g_dragLastY) * (g_pinchPrevY - g_dragLastY));
            g_pinchStartDist = d < 1.0f ? 1.0f : d;
            g_pinchStartScale = settings().layout[c].scale;
        }
        return;
    }
    int c = hitTest(x, y, false);
    if (c < 0) return;
    for (size_t i = 0; i < g_holds.size(); i++) {
        if (g_holds[i].ctl == c) return;               /* already held by another finger */
    }
    Hold h;
    h.id = id; h.ctl = c; h.dx = h.dy = 0;
    if (DEF[c].kind == K_STICK || DEF[c].kind == K_NAVISTICK) {
        float cx, cy;
        ctlCenter(c, &cx, &cy);
        h.dx = x - cx; h.dy = y - cy;
        float R = ctlRadius(c), m = std::sqrt(h.dx * h.dx + h.dy * h.dy);
        if (m > R) { h.dx = h.dx * R / m; h.dy = h.dy * R / m; }
    }
    g_holds.push_back(h);
}

void touchMove(SDL_FingerID id, float x, float y) {
    if (g_edit) {
        const View& v = view();
        if (id == g_dragId && g_dragCtl >= 0) {
            g_dragLastX = x; g_dragLastY = y;
            ControlLayout& l = settings().layout[g_dragCtl];
            l.custom = true;
            l.x = clampf((x + g_dragOffX) / (float)v.outW, 0.02f, 0.98f);
            l.y = clampf((y + g_dragOffY) / (float)v.outH, 0.03f, 0.97f);
        } else if (id == g_pinchId && g_dragCtl >= 0) {
            g_pinchPrevX = x; g_pinchPrevY = y;
            float d = std::sqrt((x - g_dragLastX) * (x - g_dragLastX) + (y - g_dragLastY) * (y - g_dragLastY));
            ControlLayout& l = settings().layout[g_dragCtl];
            l.custom = true;
            l.scale = clampf(g_pinchStartScale * d / g_pinchStartDist, 0.5f, 2.5f);
        }
        return;
    }
    int hi = holdIndex(id);
    if (hi < 0) return;
    Hold& h = g_holds[hi];
    if (DEF[h.ctl].kind == K_STICK || DEF[h.ctl].kind == K_NAVISTICK) {
        float cx, cy;
        ctlCenter(h.ctl, &cx, &cy);
        h.dx = x - cx; h.dy = y - cy;
        float R = ctlRadius(h.ctl), m = std::sqrt(h.dx * h.dx + h.dy * h.dy);
        if (m > R) { h.dx = h.dx * R / m; h.dy = h.dy * R / m; }
    }
}

void touchUp(SDL_FingerID id, float, float) {
    if (g_edit) {
        if (id == g_pinchId) {
            g_pinchId = -1;
        } else if (id == g_dragId) {
            g_dragId = -1;
            g_dragCtl = -1;
            g_pinchId = -1;
            saveSettings();
        }
        return;
    }
    int hi = holdIndex(id);
    if (hi >= 0) g_holds.erase(g_holds.begin() + hi);
}

void touchReleaseAll() {
    g_holds.clear();
}

/* ---------------------------------------------------------------- key output */
static void stickKeys(const Hold& h, float R, bool* up, bool* down, bool* left, bool* right) {
    float m = std::sqrt(h.dx * h.dx + h.dy * h.dy);
    if (m < 0.30f * R) return;                          /* dead zone */
    float nx = h.dx / m, ny = h.dy / m;
    if (nx > 0.38f) *right = true;
    if (nx < -0.38f) *left = true;
    if (ny > 0.38f) *down = true;
    if (ny < -0.38f) *up = true;
}

void touchFill(bool* virt) {
    if (g_edit) return;
    bool lu = false, ld = false, ll = false, lr = false;     /* Link */
    bool nu = false, nd = false, nl = false, nr = false;     /* Navi */
    bool naviMode = false;

    for (size_t i = 0; i < g_holds.size(); i++) {
        const Hold& h = g_holds[i];
        const Def& d = DEF[h.ctl];
        switch (d.kind) {
            case K_STICK: stickKeys(h, ctlRadius(h.ctl), &lu, &ld, &ll, &lr); break;
            case K_NAVISTICK:
                stickKeys(h, ctlRadius(h.ctl), &nu, &nd, &nl, &nr);
                naviMode = true;
                break;
            case K_BUTTON: virt[d.key] = true; break;
            case K_SPELL: virt[kCtrl] = true; virt[d.key] = true; naviMode = true; break;
        }
    }
    /* same rule as the original console mapping: while Navi is used the left stick is ignored */
    if (!naviMode) {
        if (lu) virt[kUp] = true;
        if (ld) virt[kDown] = true;
        if (ll) virt[kLeft] = true;
        if (lr) virt[kRight] = true;
    }
    if (nu) virt[kUp] = true;
    if (nd) virt[kDown] = true;
    if (nl) virt[kLeft] = true;
    if (nr) virt[kRight] = true;
    if (nu || nd || nl || nr) virt[kCtrl] = true;
}

/* ---------------------------------------------------------------- drawing */
static void drawControl(int i, bool edit) {
    SDL_Texture* up = texture("port/btn_up.png");
    SDL_Texture* down = texture("port/btn_down.png");
    SDL_Texture* icons = texture("port/icons.png");
    SDL_Texture* sbase = texture("port/stick_base.png");
    SDL_Texture* sknob = texture("port/stick_knob.png");
    float cx, cy;
    ctlCenter(i, &cx, &cy);
    float r = ctlRadius(i);
    int alpha = settings().opacity * 255 / 100;
    int hi = -1;
    for (size_t k = 0; k < g_holds.size(); k++) if (g_holds[k].ctl == i) hi = (int)k;
    bool pressed = hi >= 0;
    if (edit && i == g_dragCtl) pressed = true;

    if (DEF[i].kind == K_STICK || DEF[i].kind == K_NAVISTICK) {
        SDL_Rect b = { (int)(cx - r), (int)(cy - r), (int)(2 * r), (int)(2 * r) };
        drawTex(sbase, NULL, &b, alpha);
        float kx = cx, ky = cy;
        if (hi >= 0) {
            float lim = 0.55f * r, m = std::sqrt(g_holds[hi].dx * g_holds[hi].dx + g_holds[hi].dy * g_holds[hi].dy);
            float sc = m > lim ? lim / m : 1.0f;
            kx += g_holds[hi].dx * sc;
            ky += g_holds[hi].dy * sc;
        }
        float kr = 0.42f * r;
        SDL_Rect k = { (int)(kx - kr), (int)(ky - kr), (int)(2 * kr), (int)(2 * kr) };
        drawTex(sknob, NULL, &k, alpha);
        if (DEF[i].icon >= 0) {
            int s = 16 * (int)std::max(1.0f, std::floor(kr * 1.1f / 16.0f));
            SDL_Rect src = { (DEF[i].icon % 4) * 16, (DEF[i].icon / 4) * 16, 16, 16 };
            SDL_Rect dst = { (int)(kx - s / 2), (int)(ky - s / 2), s, s };
            drawTex(icons, &src, &dst, alpha);
        }
        return;
    }
    SDL_Rect b = { (int)(cx - r), (int)(cy - r), (int)(2 * r), (int)(2 * r) };
    drawTex(pressed ? down : up, NULL, &b, alpha);
    int s = 16 * (int)std::max(1.0f, std::floor(r * 1.15f / 16.0f));
    if (s > 2 * r * 0.8f) s = 16 * (int)std::max(1.0f, std::floor(r * 1.0f / 16.0f));
    SDL_Rect src = { (DEF[i].icon % 4) * 16, (DEF[i].icon / 4) * 16, 16, 16 };
    SDL_Rect dst = { (int)(cx - s / 2), (int)(cy - s / 2), s, s };
    drawTex(icons, &src, &dst, pressed ? 255 : alpha);
}

void touchDraw() {
    if (g_edit) {
        for (int i = 0; i < NCTRL; i++) drawControl(i, true);
        return;
    }
    if (currentScreen() != SCR_GAMEPLAY || padRecentlyUsed()) {
        g_cineFrames = 0;
        return;
    }
    if (cinematicRunning()) {
        if (g_cineFrames < 30) g_cineFrames++;
        if (g_cineFrames >= 30) return;                 /* long scripted scene: hide the buttons */
    } else {
        g_cineFrames = 0;
    }
    for (int i = 0; i < NCTRL; i++) {
        if (ctlVisible(i)) drawControl(i, false);
    }
}

} // namespace Port
