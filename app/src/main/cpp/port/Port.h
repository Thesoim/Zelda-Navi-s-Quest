/*
 * Zelda Navi's Quest - Android port (The Soim)
 * Public interface of the port layer. The original game code only talks to the port through
 * WindowManager (display + input) and a few small hooks (language, storage, autosave).
 */
#ifndef ZNSQ_PORT_H
#define ZNSQ_PORT_H

#include <SDL.h>
#include <string>
#include "engine/window/Event.h"

#define ZNSQ_RELEASE      "v1.0.0"
#define ZNSQ_TELEGRAM_URL "https://t.me/thesoim"
#define ZNSQ_TELEGRAM_APP_URL "tg://resolve?domain=thesoim"   /* opens the Telegram app directly */

namespace Port {

/* ---- life cycle (called by WindowManager) ------------------------------------------------ */
bool init(const char* title);                  /* storage, settings, window, renderer, input */
void shutdown();
void pollInput(Event* event, bool* quitRequested);
void present(SDL_Surface* frame);              /* frame = the game's 320x240 canvas (top-left of the surface) */

/* ---- language ---------------------------------------------------------------------------- */
enum UiLang { UI_EN = 0, UI_AR = 1, UI_RU = 2 };
int uiLanguage();                              /* port UI language, from the phone language */
int gameLanguageForPhone();                    /* 0 = French, 1 = English, 2 = Arabic (phone language, default English) */

/* ---- what the original game is showing (PortContext.cpp) ---------------------------------- */
enum Screen {
    SCR_NONE,         /* logo / opening / ending / transitions: no port UI                        */
    SCR_TITLE,        /* title screen                                                              */
    SCR_MENU,         /* main selection screen (slots / options / records)                          */
    SCR_GAMEPLAY,     /* real play: Link can be controlled                                           */
    SCR_GAME_OTHER    /* in-game sub screens: dialogue, item menu, map, help, barter, game over...  */
};
Screen currentScreen();
bool   cinematicRunning();                     /* scripted in-game animation (cut-scene)             */
void   autosaveIfPossible();                   /* same routine as the game's own "save"             */
bool   hasNaviSpell(int spell);                /* 0 heal, 1 attack, 2 defense, 3 ulti                */
bool   hasBarterBag();
bool   hasBoots();
bool   naviMovable();
bool   oniLinkUnlocked();

} // namespace Port

#endif
