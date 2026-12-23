/*
 * Zelda Navi's Quest - Android port (The Soim)
 * Window / renderer / scaling of the original 320x240 (4:3) picture.
 *
 * The game keeps its original software rendering into an SDL surface; the port only uploads that
 * surface and scales it. The 4:3 ratio is never stretched: on 16:9 phones the picture is centred and
 * the side areas stay free for the touch controls and the port UI.
 */
#include "PortInternal.h"

#include <SDL_image.h>
#include <cmath>
#include <cstdlib>
#include <cstring>

#ifdef __ANDROID__
#include <jni.h>
#endif

namespace Port {

static const int GW = 320;
static const int GH = 240;

static SDL_Window* g_win = NULL;
static SDL_Renderer* g_ren = NULL;
static SDL_Texture* g_gameTex = NULL;
static SDL_Texture* g_upTex = NULL;
static int g_upFactor = 0;
static Uint32 g_frameFormat = SDL_PIXELFORMAT_ARGB8888;   /* texture format in use */
static Uint32 g_srcFormat = 0;                             /* pixel format of the game surface */
static View g_view;
static int g_insetTimer = 0;

struct CachedTex {
    SDL_Surface* surf;
    SDL_Texture* tex;
};
static std::map<std::string, CachedTex> g_cache;

const View& view() { return g_view; }
SDL_Renderer* renderer() { return g_ren; }

/* ---------------------------------------------------------------- safe area (notch / cut-out) */
static void queryInsets() {
    int ins[4] = { 0, 0, 0, 0 };
#ifdef __ANDROID__
    JNIEnv* env = (JNIEnv*)SDL_AndroidGetJNIEnv();
    jobject act = (jobject)SDL_AndroidGetActivity();
    if (env != NULL && act != NULL) {
        jclass cls = env->GetObjectClass(act);
        jmethodID m = env->GetMethodID(cls, "getSafeInsets", "()[I");
        if (m != NULL) {
            jintArray arr = (jintArray)env->CallObjectMethod(act, m);
            if (arr != NULL) {
                jint v[4] = { 0, 0, 0, 0 };
                env->GetIntArrayRegion(arr, 0, 4, v);
                for (int i = 0; i < 4; i++) ins[i] = v[i];
                env->DeleteLocalRef(arr);
            }
        }
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
        }
        env->DeleteLocalRef(cls);
        env->DeleteLocalRef(act);
    }
#else
    const char* e = getenv("ZNSQ_TEST_INSETS");
    if (e != NULL) {
        sscanf(e, "%d,%d,%d,%d", &ins[0], &ins[1], &ins[2], &ins[3]);
    }
#endif
    g_view.insetL = ins[0] < 0 ? 0 : ins[0];
    g_view.insetT = ins[1] < 0 ? 0 : ins[1];
    g_view.insetR = ins[2] < 0 ? 0 : ins[2];
    g_view.insetB = ins[3] < 0 ? 0 : ins[3];
}

/* ---------------------------------------------------------------- textures */
static SDL_Texture* makeTexture(SDL_Surface* s) {
    SDL_Texture* t = SDL_CreateTextureFromSurface(g_ren, s);
    if (t != NULL) {
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest);
    }
    return t;
}

SDL_Texture* texture(const std::string& file) {
    std::map<std::string, CachedTex>::iterator it = g_cache.find(file);
    if (it != g_cache.end()) {
        return it->second.tex;
    }
    CachedTex c;
    c.surf = IMG_Load(file.c_str());
    c.tex = NULL;
    if (c.surf != NULL) {
        SDL_Surface* conv = SDL_ConvertSurfaceFormat(c.surf, SDL_PIXELFORMAT_ABGR8888, 0);
        if (conv != NULL) {
            SDL_FreeSurface(c.surf);
            c.surf = conv;
        }
        c.tex = makeTexture(c.surf);
    } else {
        SDL_Log("port texture missing: %s", file.c_str());
    }
    g_cache[file] = c;
    return c.tex;
}

void drawTex(SDL_Texture* t, const SDL_Rect* src, const SDL_Rect* dst, int alpha) {
    if (t == NULL) return;
    SDL_SetTextureAlphaMod(t, (Uint8)(alpha < 0 ? 0 : (alpha > 255 ? 255 : alpha)));
    SDL_RenderCopy(g_ren, t, src, dst);
}

void drawRect(const SDL_Rect& r, int R, int G, int B, int A) {
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(g_ren, (Uint8)R, (Uint8)G, (Uint8)B, (Uint8)A);
    SDL_RenderFillRect(g_ren, &r);
}

static void createGameTextures() {
    if (g_gameTex != NULL) SDL_DestroyTexture(g_gameTex);
    g_gameTex = SDL_CreateTexture(g_ren, g_frameFormat, SDL_TEXTUREACCESS_STREAMING, GW, GH);
    if (g_gameTex != NULL) {
        SDL_SetTextureScaleMode(g_gameTex, SDL_ScaleModeNearest);
    }
    if (g_upTex != NULL) {
        SDL_DestroyTexture(g_upTex);
        g_upTex = NULL;
    }
    g_upFactor = 0;
}

static void recreateAllTextures() {
    createGameTextures();
    for (std::map<std::string, CachedTex>::iterator it = g_cache.begin(); it != g_cache.end(); ++it) {
        if (it->second.tex != NULL) SDL_DestroyTexture(it->second.tex);
        it->second.tex = it->second.surf != NULL ? makeTexture(it->second.surf) : NULL;
    }
    uiReloadTextures();
}

/* ---------------------------------------------------------------- init / shutdown */
bool displayInit(const char* title) {
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    SDL_SetHint(SDL_HINT_ANDROID_BLOCK_ON_PAUSE, "1");

    Uint32 flags = SDL_WINDOW_SHOWN;
#ifdef __ANDROID__
    flags |= SDL_WINDOW_FULLSCREEN | SDL_WINDOW_ALLOW_HIGHDPI;
    g_win = SDL_CreateWindow(title, 0, 0, 0, 0, flags);
#else
    flags |= SDL_WINDOW_RESIZABLE;
    int w = 1280, h = 720;
    const char* tw = getenv("ZNSQ_TEST_WINDOW");
    if (tw != NULL) sscanf(tw, "%dx%d", &w, &h);
    g_win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags);
#endif
    if (g_win == NULL) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }

    g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (g_ren == NULL) {
        g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_SOFTWARE);
    }
    if (g_ren == NULL) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        return false;
    }
    SDL_ShowCursor(SDL_DISABLE);
    memset(&g_view, 0, sizeof(g_view));
    queryInsets();
    SDL_GetRendererOutputSize(g_ren, &g_view.outW, &g_view.outH);
    SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 255);
    SDL_RenderClear(g_ren);
    SDL_RenderPresent(g_ren);
    return true;
}

void displayShutdown() {
    for (std::map<std::string, CachedTex>::iterator it = g_cache.begin(); it != g_cache.end(); ++it) {
        if (it->second.tex != NULL) SDL_DestroyTexture(it->second.tex);
        if (it->second.surf != NULL) SDL_FreeSurface(it->second.surf);
    }
    g_cache.clear();
    if (g_upTex != NULL) SDL_DestroyTexture(g_upTex);
    if (g_gameTex != NULL) SDL_DestroyTexture(g_gameTex);
    if (g_ren != NULL) SDL_DestroyRenderer(g_ren);
    if (g_win != NULL) SDL_DestroyWindow(g_win);
    g_upTex = g_gameTex = NULL;
    g_ren = NULL;
    g_win = NULL;
}

void displayHandleEvent(const SDL_Event& e) {
    if (e.type == SDL_RENDER_DEVICE_RESET || e.type == SDL_RENDER_TARGETS_RESET) {
        recreateAllTextures();
    } else if (e.type == SDL_WINDOWEVENT &&
               (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED || e.window.event == SDL_WINDOWEVENT_RESIZED ||
                e.window.event == SDL_WINDOWEVENT_RESTORED || e.window.event == SDL_WINDOWEVENT_EXPOSED)) {
        queryInsets();
    }
}

/* ---------------------------------------------------------------- game picture */
static void computeView() {
    SDL_GetRendererOutputSize(g_ren, &g_view.outW, &g_view.outH);
    if (++g_insetTimer >= 120) {
        g_insetTimer = 0;
        queryInsets();
    }
    float sx = (float)g_view.outW / GW;
    float sy = (float)g_view.outH / GH;
    float s = sx < sy ? sx : sy;
    if (settings().filter == 1 && s >= 1.0f) {
        s = std::floor(s);                      /* pixel perfect: integer scale only */
    }
    int w = (int)std::floor(GW * s + 0.5f);
    int h = (int)std::floor(GH * s + 0.5f);
    g_view.scale = s;
    g_view.game.w = w;
    g_view.game.h = h;
    g_view.game.x = (g_view.outW - w) / 2;
    g_view.game.y = (g_view.outH - h) / 2;
}

void displayPresentGame(SDL_Surface* frame) {
    if (g_ren == NULL || frame == NULL) {
        return;
    }
    if (g_gameTex == NULL || g_srcFormat != frame->format->format) {
        g_srcFormat = frame->format->format;
        g_frameFormat = frame->format->format;
        createGameTextures();
        if (g_gameTex == NULL) {                /* format not supported as a texture: fall back */
            g_frameFormat = SDL_PIXELFORMAT_ARGB8888;
            createGameTextures();
        }
    }
    computeView();

    SDL_Rect region = { 0, 0, GW, GH };
    if (g_frameFormat == frame->format->format) {
        SDL_UpdateTexture(g_gameTex, &region, frame->pixels, frame->pitch);
    } else {
        SDL_Surface* conv = SDL_ConvertSurfaceFormat(frame, g_frameFormat, 0);
        if (conv != NULL) {
            SDL_UpdateTexture(g_gameTex, &region, conv->pixels, conv->pitch);
            SDL_FreeSurface(conv);
        }
    }

    SDL_SetRenderTarget(g_ren, NULL);
    SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 255);
    SDL_RenderClear(g_ren);

    bool integer = std::fabs(g_view.scale - std::floor(g_view.scale + 0.0001f)) < 0.001f;
    if (settings().filter == 0 && !integer && g_view.scale > 1.0f) {
        /* "sharp": integer nearest pre-scale, then a bilinear step to the exact size (no shimmering) */
        int n = (int)std::ceil(g_view.scale);
        if (n != g_upFactor || g_upTex == NULL) {
            if (g_upTex != NULL) SDL_DestroyTexture(g_upTex);
            g_upTex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, GW * n, GH * n);
            if (g_upTex != NULL) SDL_SetTextureScaleMode(g_upTex, SDL_ScaleModeLinear);
            g_upFactor = n;
        }
        if (g_upTex != NULL && SDL_SetRenderTarget(g_ren, g_upTex) == 0) {
            SDL_RenderCopy(g_ren, g_gameTex, NULL, NULL);
            SDL_SetRenderTarget(g_ren, NULL);
            SDL_RenderCopy(g_ren, g_upTex, NULL, &g_view.game);
            return;
        }
        SDL_SetRenderTarget(g_ren, NULL);
    }
    SDL_RenderCopy(g_ren, g_gameTex, NULL, &g_view.game);
}

void displayEndFrame() {
    SDL_RenderPresent(g_ren);
}

} // namespace Port
