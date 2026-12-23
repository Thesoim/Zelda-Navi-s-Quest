/*
 * Zelda Navi's Quest - Android port (The Soim)
 *
 * Minimal SDL 1.2 -> SDL2 compatibility layer. Only the SDL 1.2 behaviours that the
 * original engine really uses are provided (surface flags, colour key, per-surface alpha,
 * SDL_gfx filledEllipseRGBA). Everything else in the original code is plain SDL API that
 * has the same signature in SDL2 (SDL_CreateRGBSurface, SDL_BlitSurface, SDL_FillRect...).
 */
#ifndef ZNSQ_SDL12_COMPAT_H
#define ZNSQ_SDL12_COMPAT_H

#include <SDL.h>

/* SDL 1.2 surface flags. SDL2 ignores surface flags in SDL_CreateRGBSurface (must be 0). */
#define SDL_SWSURFACE   0
#define SDL_HWSURFACE   0
#define SDL_DOUBLEBUF   0
#define SDL_FULLSCREEN  0
#define SDL_SRCCOLORKEY 0x00001000
#define SDL_SRCALPHA    0x00010000

/* SDL_SetColorKey(surface, SDL_SRCCOLORKEY, key) -> SDL2 boolean form.
 * NOTE: these inline wrappers must stay *before* the #define lines below. */
static inline int Znsq_SetColorKey(SDL_Surface* surface, Uint32 flag, Uint32 key) {
    if (surface == NULL) {
        return -1;
    }
    return SDL_SetColorKey(surface, (flag & SDL_SRCCOLORKEY) ? SDL_TRUE : SDL_FALSE, key);
}

/* SDL_SetAlpha(surface, SDL_SRCALPHA, alpha) -> alpha modulation + blend mode. */
static inline int Znsq_SetAlpha(SDL_Surface* surface, Uint32 flag, Uint8 alpha) {
    if (surface == NULL) {
        return -1;
    }
    if (flag & SDL_SRCALPHA) {
        SDL_SetSurfaceBlendMode(surface, SDL_BLENDMODE_BLEND);
        return SDL_SetSurfaceAlphaMod(surface, alpha);
    }
    SDL_SetSurfaceBlendMode(surface, SDL_BLENDMODE_NONE);
    return SDL_SetSurfaceAlphaMod(surface, 255);
}

#define SDL_SetColorKey Znsq_SetColorKey
#define SDL_SetAlpha    Znsq_SetAlpha

#ifdef __cplusplus
extern "C" {
#endif
/* SDL_gfx filledEllipseRGBA (re-implemented, same integer algorithm as SDL_gfx 2.0.x). */
int filledEllipseRGBA(SDL_Surface* dst, Sint16 x, Sint16 y, Sint16 rx, Sint16 ry,
                      Uint8 r, Uint8 g, Uint8 b, Uint8 a);
#ifdef __cplusplus
}
#endif

#endif
