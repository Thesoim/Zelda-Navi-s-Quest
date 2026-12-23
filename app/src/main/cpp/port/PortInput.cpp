/*
 * Zelda Navi's Quest - Android port (The Soim)
 * Input: touch routing, menu gestures, gamepads, Android back button, background autosave.
 *
 * Everything here ends up as the SAME logical keys the original game reads from the keyboard
 * (kUp, kZ, kX, kC, kSpace, kCtrl ...). Nothing in the game's own input code is replaced, so every
 * button is bound to exactly the function the original key has.
 */
#include "PortInternal.h"

#include <cmath>
#include <cstring>

namespace Port {

/* ---------------------------------------------------------------- pulses (one-shot key presses) */
struct Pulse { int hold; int cool; int queued; };
static Pulse g_pulse[NB_KEYS];

void pulseKey(Keys k) {
    Pulse& p = g_pulse[k];
    if (p.hold == 0 && p.cool == 0) {
        p.hold = 2;
    } else if (p.queued < 4) {
        p.queued++;
    }
}

static void pulsesStep(bool* virt) {
    for (int k = 0; k < NB_KEYS; k++) {
        Pulse& p = g_pulse[k];
        if (p.hold > 0) {
            virt[k] = true;
            p.hold--;
            if (p.hold == 0) p.cool = 1;
        } else if (p.cool > 0) {
            p.cool--;
        } else if (p.queued > 0) {
            p.queued--;
            p.hold = 2;
            virt[k] = true;
            p.hold--;
            if (p.hold == 0) p.cool = 1;
        }
    }
}

/* ---------------------------------------------------------------- fingers */
enum Owner { OWN_NONE, OWN_UI, OWN_TOUCH, OWN_NAV };
struct FingerState {
    SDL_FingerID id;
    Owner owner;
    float startX, startY, lastX, lastY, accX, accY;
    Uint32 startTicks;
    bool moved;
};
static std::vector<FingerState> g_fingers;
static Uint32 g_lastTouchTicks = 0;
static Uint32 g_lastPadTicks = 0;

static FingerState* findFinger(SDL_FingerID id) {
    for (size_t i = 0; i < g_fingers.size(); i++) {
        if (g_fingers[i].id == id) return &g_fingers[i];
    }
    return NULL;
}

static void removeFinger(SDL_FingerID id) {
    for (size_t i = 0; i < g_fingers.size(); i++) {
        if (g_fingers[i].id == id) {
            g_fingers.erase(g_fingers.begin() + i);
            return;
        }
    }
}

/* ---------------------------------------------------------------- gamepads */
static std::vector<SDL_GameController*> g_pads;

static void openPad(int index) {
    if (!SDL_IsGameController(index)) return;
    SDL_GameController* c = SDL_GameControllerOpen(index);
    if (c != NULL) g_pads.push_back(c);
}

static void closePad(SDL_JoystickID id) {
    for (size_t i = 0; i < g_pads.size(); i++) {
        if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g_pads[i])) == id) {
            SDL_GameControllerClose(g_pads[i]);
            g_pads.erase(g_pads.begin() + i);
            return;
        }
    }
}

bool padRecentlyUsed() {
    return !g_pads.empty() && g_lastPadTicks != 0 && g_lastPadTicks >= g_lastTouchTicks &&
           SDL_GetTicks() - g_lastPadTicks < 6000;
}

static const int AXIS_ON = 12000;

static void padFill(bool* virt) {
    Screen scr = currentScreen();
    bool gameplay = (scr == SCR_GAMEPLAY);
    bool anyActivity = false;

    for (size_t i = 0; i < g_pads.size(); i++) {
        SDL_GameController* c = g_pads[i];
        #define BTN(b) (SDL_GameControllerGetButton(c, b) != 0)
        #define AX(a)  ((int)SDL_GameControllerGetAxis(c, a))
        bool A = BTN(SDL_CONTROLLER_BUTTON_A), B = BTN(SDL_CONTROLLER_BUTTON_B);
        bool X = BTN(SDL_CONTROLLER_BUTTON_X), Y = BTN(SDL_CONTROLLER_BUTTON_Y);
        bool L1 = BTN(SDL_CONTROLLER_BUTTON_LEFTSHOULDER), R1 = BTN(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
        bool dU = BTN(SDL_CONTROLLER_BUTTON_DPAD_UP), dD = BTN(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        bool dL = BTN(SDL_CONTROLLER_BUTTON_DPAD_LEFT), dR = BTN(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        bool start = BTN(SDL_CONTROLLER_BUTTON_START), back = BTN(SDL_CONTROLLER_BUTTON_BACK);
        int lx = AX(SDL_CONTROLLER_AXIS_LEFTX), ly = AX(SDL_CONTROLLER_AXIS_LEFTY);
        int rx = AX(SDL_CONTROLLER_AXIS_RIGHTX), ry = AX(SDL_CONTROLLER_AXIS_RIGHTY);
        int lt = AX(SDL_CONTROLLER_AXIS_TRIGGERLEFT), rt = AX(SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
        #undef BTN
        #undef AX

        bool lup = ly < -AXIS_ON, ldown = ly > AXIS_ON, lleft = lx < -AXIS_ON, lright = lx > AXIS_ON;
        bool rup = ry < -AXIS_ON, rdown = ry > AXIS_ON, rleft = rx < -AXIS_ON, rright = rx > AXIS_ON;
        bool ctrl = L1 || lt > AXIS_ON;
        bool run = R1 || rt > AXIS_ON;

        if (A || B || X || Y || L1 || R1 || dU || dD || dL || dR || start || back ||
            lup || ldown || lleft || lright || rup || rdown || rleft || rright || ctrl || run) {
            anyActivity = true;
        }

        if (gameplay) {
            /* identical to the original console mapping of the game (left stick = Link,
             * right stick / L = Navi, face buttons = sword / item / carry / talk) */
            bool navi = ctrl || rup || rdown || rleft || rright;
            if ((!navi && lup) || rup) virt[kUp] = true;
            if ((!navi && ldown) || rdown) virt[kDown] = true;
            if ((!navi && lleft) || rleft) virt[kLeft] = true;
            if ((!navi && lright) || rright) virt[kRight] = true;
            if (X) virt[kZ] = true;                    /* hit / charge */
            if (Y) virt[kX] = true;                    /* use the selected object */
            if (A) virt[kC] = true;                    /* carry */
            if (B) virt[kSpace] = true;                /* talk / read / open */
            if (navi) virt[kCtrl] = true;              /* Navi */
            if (dL) virt[kI] = true;                   /* barter bag */
            if (dU) virt[kP] = true;                   /* map */
            if (dD) virt[kO] = true;                   /* Oni Link */
            if (ctrl && B) virt[kV] = true;            /* Navi ultimate */
            if (run) virt[kShift] = true;
            if (!navi && dR) virt[kG] = true;          /* item menu */
            if (!navi && A) virt[kReturn] = true;
            if (start) virt[kEscape] = true;           /* quit / save prompt */
            if (back) virt[kF1] = true;                /* help */
        } else {
            /* menus, dialogues, title: d-pad / sticks move the cursor, A or Start confirms */
            if (dU || lup) virt[kUp] = true;
            if (dD || ldown) virt[kDown] = true;
            if (dL || lleft) virt[kLeft] = true;
            if (dR || lright) virt[kRight] = true;
            if (A || start) virt[kReturn] = true;
            if (scr == SCR_GAME_OTHER) {
                if (B) virt[kEscape] = true;           /* cancel in map / ocarina screens */
                if (back) virt[kF1] = true;
                if (Y) virt[kP] = true;
            }
        }
    }
    if (anyActivity) {
        g_lastPadTicks = SDL_GetTicks();
    }
}

/* ---------------------------------------------------------------- menu gestures (no buttons on screen) */
static void navMove(FingerState& f, float x, float y) {
    const View& v = view();
    float step = 0.055f * (float)v.outH;
    f.accX += x - f.lastX;
    f.accY += y - f.lastY;
    f.lastX = x;
    f.lastY = y;
    float dx = std::fabs(f.accX), dy = std::fabs(f.accY);
    if (dx > 0.02f * v.outH || dy > 0.02f * v.outH) f.moved = true;
    for (int guard = 0; guard < 4; guard++) {
        dx = std::fabs(f.accX);
        dy = std::fabs(f.accY);
        if (dy >= step && dy >= dx) {
            pulseKey(f.accY > 0 ? kDown : kUp);
            f.accY += (f.accY > 0 ? -step : step);
            f.accX = 0;
        } else if (dx >= step && dx > dy) {
            pulseKey(f.accX > 0 ? kRight : kLeft);
            f.accX += (f.accX > 0 ? -step : step);
            f.accY = 0;
        } else {
            break;
        }
    }
}

/* ---------------------------------------------------------------- events */
static void handleBack() {
    if (uiPageOpen()) {
        uiClosePage();
    } else if (touchEditMode()) {
        touchSetEditMode(false);
        saveSettings();
    } else {
        pulseKey(kEscape);
    }
}

static int SDLCALL appWatch(void*, SDL_Event* e) {
    /* called synchronously on the game thread, also while the app is being paused */
    if (e->type == SDL_APP_WILLENTERBACKGROUND || e->type == SDL_APP_TERMINATING || e->type == SDL_APP_LOWMEMORY) {
        touchReleaseAll();
        if (settings().autosave) {
            autosaveIfPossible();
        }
        saveSettings();
    }
    return 1;
}

void inputInit() {
    memset(g_pulse, 0, sizeof(g_pulse));
    SDL_AddEventWatch(appWatch, NULL);
    for (int i = 0; i < SDL_NumJoysticks(); i++) openPad(i);
}

void inputShutdown() {
    SDL_DelEventWatch(appWatch, NULL);
    for (size_t i = 0; i < g_pads.size(); i++) SDL_GameControllerClose(g_pads[i]);
    g_pads.clear();
}

static void fingerEvent(const SDL_Event& e) {
    const View& v = view();
    float x = e.tfinger.x * (float)v.outW;
    float y = e.tfinger.y * (float)v.outH;
    SDL_FingerID id = e.tfinger.fingerId;

    if (e.type == SDL_FINGERDOWN) {
        g_lastTouchTicks = SDL_GetTicks();
        FingerState f;
        f.id = id; f.owner = OWN_NONE;
        f.startX = f.lastX = x; f.startY = f.lastY = y; f.accX = f.accY = 0;
        f.startTicks = SDL_GetTicks(); f.moved = false;
        if (uiPointerDown(id, x, y)) {
            f.owner = OWN_UI;
        } else if (touchEditMode() || (currentScreen() == SCR_GAMEPLAY && !padRecentlyUsed() && !cinematicRunning())) {
            touchDown(id, x, y);
            f.owner = touchOwns(id) ? OWN_TOUCH : OWN_NONE;
        } else {
            f.owner = OWN_NAV;
        }
        g_fingers.push_back(f);
    } else if (e.type == SDL_FINGERMOTION) {
        FingerState* f = findFinger(id);
        if (f == NULL) return;
        if (f->owner == OWN_UI) uiPointerMove(id, x, y);
        else if (f->owner == OWN_TOUCH) touchMove(id, x, y);
        else if (f->owner == OWN_NAV) navMove(*f, x, y);
        f->lastX = x; f->lastY = y;
    } else if (e.type == SDL_FINGERUP) {
        FingerState* f = findFinger(id);
        if (f == NULL) return;
        if (f->owner == OWN_UI) {
            uiPointerUp(id, x, y);
        } else if (f->owner == OWN_TOUCH) {
            touchUp(id, x, y);
        } else if (f->owner == OWN_NAV) {
            Uint32 dt = SDL_GetTicks() - f->startTicks;
            if (!f->moved && dt < 450) {
                pulseKey(kReturn);                       /* tap = confirm / next text */
            }
        }
        removeFinger(id);
    }
}

bool inputHandleEvent(const SDL_Event& e) {
    switch (e.type) {
        case SDL_FINGERDOWN:
        case SDL_FINGERMOTION:
        case SDL_FINGERUP:
            fingerEvent(e);
            return true;
        case SDL_KEYDOWN:
            if (e.key.repeat == 0 && e.key.keysym.sym == SDLK_AC_BACK) {
                handleBack();
                return true;
            }
            break;
        case SDL_CONTROLLERDEVICEADDED:
            openPad(e.cdevice.which);
            return true;
        case SDL_CONTROLLERDEVICEREMOVED:
            closePad(e.cdevice.which);
            return true;
        default:
            break;
    }
    return false;
}

static bool g_prevGameplay = false;

void inputFillVirtualKeys(bool* virt) {
    memset(virt, 0, sizeof(bool) * NB_KEYS);
    bool gp = (currentScreen() == SCR_GAMEPLAY);
    if (g_prevGameplay && !gp && !touchEditMode()) {
        /* leaving real play (dialogue, menu, map...): nothing may stay pressed */
        touchReleaseAll();
        for (size_t i = 0; i < g_fingers.size(); i++) {
            if (g_fingers[i].owner == OWN_TOUCH) g_fingers[i].owner = OWN_NONE;
        }
    }
    g_prevGameplay = gp;
    if (touchEditMode() || (currentScreen() == SCR_GAMEPLAY)) {
        touchFill(virt);
    }
    padFill(virt);
    pulsesStep(virt);
}

/* ---------------------------------------------------------------- Event pump used by WindowManager */
void pollInput(Event* event, bool* quitRequested) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            *quitRequested = true;
            continue;
        }
        displayHandleEvent(e);
        inputHandleEvent(e);
    }
    bool virt[NB_KEYS];
    inputFillVirtualKeys(virt);
    event->update(SDL_GetKeyboardState(NULL), virt);
}

} // namespace Port
