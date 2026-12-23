/* Zelda Navi's Quest - Android port (The Soim) - internal declarations shared by the port modules */
#ifndef ZNSQ_PORT_INTERNAL_H
#define ZNSQ_PORT_INTERNAL_H

#include "Port.h"
#include <map>
#include <vector>

namespace Port {

/* ---- settings (config/port.cfg) ---------------------------------------------------------- */
enum ControlId {
    C_STICK, C_NAVI_STICK, C_SWORD, C_ITEM, C_CARRY, C_TALK, C_RUN,
    C_HEAL, C_ATTACK, C_DEFENSE, C_ULTI,
    C_MENU, C_MAP, C_BARTER, C_ONI, C_HELP, C_PAUSE,
    NCTRL
};

struct ControlLayout {
    bool  custom;      /* false: use the default position */
    float x, y;        /* centre, as a fraction of the screen width / height */
    float scale;       /* per button size multiplier */
};

struct Settings {
    int  opacity;      /* 20..100 (%) */
    int  size;         /* 60..160 (%) */
    bool autosave;
    int  filter;       /* 0 = sharp (integer pre-scale + bilinear), 1 = pixel perfect (integer only) */
    ControlLayout layout[NCTRL];
};
Settings& settings();
void loadSettings();
void saveSettings();
void resetLayout();

/* ---- storage ---------------------------------------------------------------------------- */
typedef void (*ProgressFn)(float);
bool prepareStorage(ProgressFn progress);      /* extracts assets (Android), chdir, creates saves/ and config/ */

/* ---- display ---------------------------------------------------------------------------- */
struct View {
    int outW, outH;           /* renderer output size in pixels */
    SDL_Rect game;            /* where the 4:3 game picture is drawn */
    float scale;              /* game pixel -> screen pixel */
    int insetL, insetT, insetR, insetB;   /* display cut-out / system bars */
};
const View& view();
SDL_Renderer* renderer();
SDL_Texture* texture(const std::string& file);                 /* cached, NEAREST filtered */
void drawTex(SDL_Texture* t, const SDL_Rect* src, const SDL_Rect* dst, int alpha = 255);
bool displayInit(const char* title);
void displayShutdown();
void displayPresentGame(SDL_Surface* frame);                   /* uploads + draws the game picture */
void displayEndFrame();
void displayHandleEvent(const SDL_Event& e);
void drawRect(const SDL_Rect& r, int R, int G, int B, int A);

/* ---- input ------------------------------------------------------------------------------ */
struct TouchPoint { SDL_FingerID id; float x, y; };            /* pixels */
void inputInit();
void inputShutdown();
bool inputHandleEvent(const SDL_Event& e);                     /* true if consumed */
void inputFillVirtualKeys(bool* virt);                         /* NB_KEYS entries */
bool padRecentlyUsed();
void pulseKey(Keys k);

/* ---- touch controls -------------------------------------------------------------------- */
void touchInit();
void touchDown(SDL_FingerID id, float x, float y);
void touchMove(SDL_FingerID id, float x, float y);
void touchUp(SDL_FingerID id, float x, float y);
void touchReleaseAll();
void touchFill(bool* virt);
void touchDraw();
bool touchOwns(SDL_FingerID id);
void touchSetEditMode(bool on);
bool touchEditMode();

/* ---- port UI (Telegram / credits / settings screens) ----------------------------------- */
void uiInit();
void uiShutdown();
void uiDraw();
bool uiPointerDown(SDL_FingerID id, float x, float y);         /* true if the UI consumed the touch */
bool uiPointerMove(SDL_FingerID id, float x, float y);
bool uiPointerUp(SDL_FingerID id, float x, float y);
bool uiPageOpen();
void uiClosePage();
void uiReloadTextures();

} // namespace Port

#endif
