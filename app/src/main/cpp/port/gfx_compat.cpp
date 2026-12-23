/*
 * Zelda Navi's Quest - Android port (The Soim)
 * filledEllipseRGBA: used only by the original circular scene transition.
 * Integer algorithm equivalent to SDL_gfx's filledEllipseColor (opaque colour, 32-bit surface).
 */
#include <SDL.h>
#include "sdl12_compat.h"

static void znsqHLine(SDL_Surface* dst, int x1, int x2, int y, Uint32 color) {
    if (y < 0 || y >= dst->h) return;
    if (x1 > x2) { int t = x1; x1 = x2; x2 = t; }
    if (x2 < 0 || x1 >= dst->w) return;
    if (x1 < 0) x1 = 0;
    if (x2 >= dst->w) x2 = dst->w - 1;
    SDL_Rect r;
    r.x = x1; r.y = y; r.w = x2 - x1 + 1; r.h = 1;
    SDL_FillRect(dst, &r, color);
}

extern "C" int filledEllipseRGBA(SDL_Surface* dst, Sint16 x, Sint16 y, Sint16 rx, Sint16 ry,
                                 Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    if (dst == NULL || rx < 0 || ry < 0) return -1;
    Uint32 color = SDL_MapRGBA(dst->format, r, g, b, a);

    if (rx == 0) { SDL_Rect v = { x, y - ry, 1, 2 * ry + 1 }; SDL_FillRect(dst, &v, color); return 0; }
    if (ry == 0) { znsqHLine(dst, x - rx, x + rx, y, color); return 0; }

    int ix, iy, h, i, j, k;
    int oh = 0xFFFF, oi = 0xFFFF, oj = 0xFFFF, ok = 0xFFFF;
    int xph, xmh, xpi, xmi, xpj, xmj, xpk, xmk;

    if (rx > ry) {
        ix = 0;
        iy = rx * 64;
        do {
            h = (ix + 32) >> 6;
            i = (iy + 32) >> 6;
            j = (h * ry) / rx;
            k = (i * ry) / rx;
            if ((ok != k) && (oj != k)) {
                xph = x + h; xmh = x - h;
                if (k > 0) { znsqHLine(dst, xmh, xph, y + k, color); znsqHLine(dst, xmh, xph, y - k, color); }
                else { znsqHLine(dst, xmh, xph, y, color); }
                ok = k;
            }
            if ((oj != j) && (ok != j) && (k != j)) {
                xmi = x - i; xpi = x + i;
                if (j > 0) { znsqHLine(dst, xmi, xpi, y + j, color); znsqHLine(dst, xmi, xpi, y - j, color); }
                else { znsqHLine(dst, xmi, xpi, y, color); }
                oj = j;
            }
            ix = ix + iy / rx;
            iy = iy - ix / rx;
        } while (i > h);
    } else {
        ix = 0;
        iy = ry * 64;
        do {
            h = (ix + 32) >> 6;
            i = (iy + 32) >> 6;
            j = (h * rx) / ry;
            k = (i * rx) / ry;
            if ((oi != i) && (oh != i)) {
                xmj = x - j; xpj = x + j;
                if (i > 0) { znsqHLine(dst, xmj, xpj, y + i, color); znsqHLine(dst, xmj, xpj, y - i, color); }
                else { znsqHLine(dst, xmj, xpj, y, color); }
                oi = i;
            }
            if ((oh != h) && (oi != h) && (i != h)) {
                xmk = x - k; xpk = x + k;
                if (h > 0) { znsqHLine(dst, xmk, xpk, y + h, color); znsqHLine(dst, xmk, xpk, y - h, color); }
                else { znsqHLine(dst, xmk, xpk, y, color); }
                oh = h;
            }
            ix = ix + iy / ry;
            iy = iy - ix / ry;
        } while (i > h);
    }
    return 0;
}
