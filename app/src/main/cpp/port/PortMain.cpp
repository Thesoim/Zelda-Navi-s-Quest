/*
 * Zelda Navi's Quest - Android port (The Soim)
 * Port life cycle: storage, settings, window, input, UI; per-frame present.
 */
#include "PortInternal.h"

#include <cstdio>

namespace Port {

static bool g_ready = false;

/* shown only while the assets are extracted on the very first launch */
static void progressBar(float p) {
    SDL_Renderer* r = renderer();
    if (r == NULL) return;
    const View& v = view();
    int w = v.outW / 3, h = v.outH / 40 > 4 ? v.outH / 40 : 4;
    SDL_Rect frame = { (v.outW - w) / 2 - 2, v.outH / 2 - h / 2 - 2, w + 4, h + 4 };
    SDL_Rect fill = { (v.outW - w) / 2, v.outH / 2 - h / 2, (int)(w * p), h };
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawColor(r, 239, 195, 140, 255);
    SDL_RenderFillRect(r, &frame);
    SDL_SetRenderDrawColor(r, 74, 97, 74, 255);
    SDL_Rect inner = { frame.x + 2, frame.y + 2, w, h };
    SDL_RenderFillRect(r, &inner);
    SDL_SetRenderDrawColor(r, 255, 243, 181, 255);
    SDL_RenderFillRect(r, &fill);
    SDL_RenderPresent(r);
    SDL_PumpEvents();
}

bool init(const char* title) {
    if (g_ready) return true;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return false;
    }
    if (!displayInit(title)) {
        return false;
    }
    if (!prepareStorage(progressBar)) {
        SDL_Log("storage preparation failed");
        return false;
    }
    loadSettings();
    touchInit();
    inputInit();
    uiInit();
    g_ready = true;
    return true;
}

void shutdown() {
    if (!g_ready) return;
    saveSettings();
    uiShutdown();
    inputShutdown();
    displayShutdown();
    g_ready = false;
}

#ifdef ZNSQ_TEST_HOOKS
void testHookFrame();
#endif

void present(SDL_Surface* frame) {
    displayPresentGame(frame);
    touchDraw();
    uiDraw();
#ifdef ZNSQ_TEST_HOOKS
    testHookFrame();
#endif
    displayEndFrame();
}

} // namespace Port
