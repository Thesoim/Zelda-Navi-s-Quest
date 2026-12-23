/*
 * Zelda Navi's Quest - Android port (The Soim)
 * Desktop test hooks. Compiled ONLY in the Linux verification build (ZNSQ_TEST_HOOKS), never on Android.
 *
 * ZNSQ_TEST="60:shot a;120:pulse Return;130:fd 1 0.5 0.5;140:fu 1 0.5 0.5;200:quit"
 *   shot <name>        save the rendered frame to $ZNSQ_SHOTS/<name>.bmp
 *   pulse <Key>        one key press through the virtual keys (Return, Up, Down, Left, Right, Escape, Z, ...)
 *   fd/fm/fu id x y    real SDL finger events (normalised coordinates) -> goes through the same code as a phone
 *   quit               stop
 */
#include "PortInternal.h"

#include <cstdlib>
#include <cstring>
#include <sstream>

namespace Port {

struct Step { int frame; std::string cmd; };
static std::vector<Step> g_steps;
static bool g_loaded = false;
static int g_frame = 0;

static void load() {
    g_loaded = true;
    const char* t = getenv("ZNSQ_TEST");
    if (t == NULL) return;
    std::stringstream all(t);
    std::string item;
    while (std::getline(all, item, ';')) {
        size_t c = item.find(':');
        if (c == std::string::npos) continue;
        Step s;
        s.frame = atoi(item.substr(0, c).c_str());
        s.cmd = item.substr(c + 1);
        g_steps.push_back(s);
    }
}

static Keys keyByName(const std::string& n) {
    if (n == "Return") return kReturn;
    if (n == "Up") return kUp;
    if (n == "Down") return kDown;
    if (n == "Left") return kLeft;
    if (n == "Right") return kRight;
    if (n == "Escape") return kEscape;
    if (n == "Space") return kSpace;
    if (n == "G") return kG;
    if (n == "Z") return kZ;
    return kReturn;
}

static void shot(const std::string& name) {
    SDL_Renderer* r = renderer();
    const View& v = view();
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, v.outW, v.outH, 32, SDL_PIXELFORMAT_ARGB8888);
    if (s == NULL) return;
    SDL_RenderReadPixels(r, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
    const char* dir = getenv("ZNSQ_SHOTS");
    std::string path = std::string(dir != NULL ? dir : "/tmp") + "/" + name + ".bmp";
    SDL_SaveBMP(s, path.c_str());
    SDL_FreeSurface(s);
}

static SDL_Joystick* g_vjoy = NULL;

static void padCommand(const std::string& what, int a, int b) {
    if (what == "attach") {
        SDL_VirtualJoystickDesc d;
        SDL_zero(d);
        d.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        d.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
        d.naxes = SDL_CONTROLLER_AXIS_MAX;
        d.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
        d.name = "ZNSQ virtual pad";
        int idx = SDL_JoystickAttachVirtualEx(&d);
        g_vjoy = SDL_JoystickOpen(idx);
    } else if (g_vjoy != NULL && what == "btn") {
        SDL_JoystickSetVirtualButton(g_vjoy, a, (Uint8)b);
    } else if (g_vjoy != NULL && what == "axis") {
        SDL_JoystickSetVirtualAxis(g_vjoy, a, (Sint16)b);
    }
}

static void finger(Uint32 type, int id, float x, float y) {
    SDL_Event e;
    memset(&e, 0, sizeof(e));
    e.type = type;
    e.tfinger.fingerId = id;
    e.tfinger.x = x;
    e.tfinger.y = y;
    SDL_PushEvent(&e);
}

void testHookFrame() {
    if (!g_loaded) load();
    g_frame++;
    for (size_t i = 0; i < g_steps.size(); i++) {
        if (g_steps[i].frame != g_frame) continue;
        std::stringstream is(g_steps[i].cmd);
        std::string c;
        is >> c;
        if (c == "shot") { std::string n; is >> n; shot(n); }
        else if (c == "pulse") { std::string n; is >> n; pulseKey(keyByName(n)); }
        else if (c == "fd" || c == "fm" || c == "fu") {
            int id; float x, y;
            is >> id >> x >> y;
            finger(c == "fd" ? SDL_FINGERDOWN : (c == "fm" ? SDL_FINGERMOTION : SDL_FINGERUP), id, x, y);
        } else if (c == "pad") {
            std::string w; int a = 0, b = 0;
            is >> w >> a >> b;
            padCommand(w, a, b);
        } else if (c == "back") {
            SDL_Event e; memset(&e, 0, sizeof(e)); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_AC_BACK;
            e.key.keysym.scancode = SDL_SCANCODE_AC_BACK; SDL_PushEvent(&e);
        } else if (c == "bg") {
            SDL_Event e; memset(&e, 0, sizeof(e)); e.type = SDL_APP_WILLENTERBACKGROUND; SDL_PushEvent(&e);
        } else if (c == "quit") {
            SDL_Event e; memset(&e, 0, sizeof(e)); e.type = SDL_QUIT; SDL_PushEvent(&e);
        }
    }
}

} // namespace Port
