#include "Event.h"

Event::Event() {
    for (int i = 0; i < NB_KEYS; i++) {
         current[i] = false;
         past[i] = false;
     }
}

Event::~Event() {
}

void Event::update(const Uint8* kb, const bool* virt) {
    for (int i = 0; i < NB_KEYS; i++) {
        past[i] = current[i];
        current[i] = false;
    }

    if (kb != 0) {
        current[kUp] = kb[SDL_SCANCODE_UP];
        current[kDown] = kb[SDL_SCANCODE_DOWN];
        current[kLeft] = kb[SDL_SCANCODE_LEFT];
        current[kRight] = kb[SDL_SCANCODE_RIGHT];

    current[kA] = kb[SDL_SCANCODE_A];
    current[kB] = kb[SDL_SCANCODE_B];
    current[kC] = kb[SDL_SCANCODE_C];
    current[kD] = kb[SDL_SCANCODE_D];
    current[kE] = kb[SDL_SCANCODE_E];
    current[kF] = kb[SDL_SCANCODE_F];
    current[kG] = kb[SDL_SCANCODE_G];
    current[kH] = kb[SDL_SCANCODE_H];
    current[kI] = kb[SDL_SCANCODE_I];
    current[kJ] = kb[SDL_SCANCODE_J];
    current[kK] = kb[SDL_SCANCODE_K];
    current[kL] = kb[SDL_SCANCODE_L];
    current[kM] = kb[SDL_SCANCODE_M];
    current[kN] = kb[SDL_SCANCODE_N];
    current[kO] = kb[SDL_SCANCODE_O];
    current[kP] = kb[SDL_SCANCODE_P];
    current[kQ] = kb[SDL_SCANCODE_Q];
    current[kR] = kb[SDL_SCANCODE_R];
    current[kS] = kb[SDL_SCANCODE_S];
    current[kT] = kb[SDL_SCANCODE_T];
    current[kU] = kb[SDL_SCANCODE_U];
    current[kV] = kb[SDL_SCANCODE_V];
    current[kW] = kb[SDL_SCANCODE_W];
    current[kX] = kb[SDL_SCANCODE_X];
    current[kY] = kb[SDL_SCANCODE_Y];
    current[kZ] = kb[SDL_SCANCODE_Z];

        current[k0] = kb[SDL_SCANCODE_0] || kb[SDL_SCANCODE_KP_0];
        current[k1] = kb[SDL_SCANCODE_1] || kb[SDL_SCANCODE_KP_1];
        current[k2] = kb[SDL_SCANCODE_2] || kb[SDL_SCANCODE_KP_2];
        current[k3] = kb[SDL_SCANCODE_3] || kb[SDL_SCANCODE_KP_3];
        current[k4] = kb[SDL_SCANCODE_4] || kb[SDL_SCANCODE_KP_4];
        current[k5] = kb[SDL_SCANCODE_5] || kb[SDL_SCANCODE_KP_5];
        current[k6] = kb[SDL_SCANCODE_6] || kb[SDL_SCANCODE_KP_6];
        current[k7] = kb[SDL_SCANCODE_7] || kb[SDL_SCANCODE_KP_7];
        current[k8] = kb[SDL_SCANCODE_8] || kb[SDL_SCANCODE_KP_8];
        current[k9] = kb[SDL_SCANCODE_9] || kb[SDL_SCANCODE_KP_9];

        current[kComma] = kb[SDL_SCANCODE_COMMA];
        current[kEscape] = kb[SDL_SCANCODE_ESCAPE];
        current[kTab] = kb[SDL_SCANCODE_TAB];
        current[kShift] = kb[SDL_SCANCODE_CAPSLOCK] || kb[SDL_SCANCODE_LSHIFT] || kb[SDL_SCANCODE_RSHIFT];
        current[kCtrl] = kb[SDL_SCANCODE_LCTRL] || kb[SDL_SCANCODE_RCTRL];
        current[kAlt] = kb[SDL_SCANCODE_LALT] || kb[SDL_SCANCODE_RALT];
        current[kSpace] = kb[SDL_SCANCODE_SPACE];
        current[kReturn] = kb[SDL_SCANCODE_RETURN] || kb[SDL_SCANCODE_KP_ENTER];

        /* PC behaviour: the physical Return key also opens the item menu in play (key G on the console build) */
        if (kb[SDL_SCANCODE_RETURN] || kb[SDL_SCANCODE_KP_ENTER]) {
            current[kG] = true;
        }

        current[QUIT_FORCED] = current[kAlt] && kb[SDL_SCANCODE_F4];
        current[kF1] = kb[SDL_SCANCODE_F1];
    }

    // keys injected by the port layer (touch controls, gamepad). Same logical keys as the keyboard,
    // so every virtual button drives exactly the original game function bound to that key.
    if (virt != 0) {
        for (int i = 0; i < NB_KEYS; i++) {
            if (virt[i]) {
                current[i] = true;
            }
        }
    }

    current[QUIT] = false;
}

bool Event::isDown(Keys key) {
    if (current == 0) {
        return false;
    }
    return current[key];
}

bool Event::isPushed(Keys key) {
    if (current == 0 || past == 0) {
        return false;
    }
    return current[key] && !past[key];
}

void Event::setEvent(Keys key, bool b) {
    if (current != 0) {
        current[key] = b;
    }
}
