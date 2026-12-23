/*
 * Zelda Navi's Quest - Android port (The Soim)
 * Read-only view on the state of the original game: what is on screen, what Link owns.
 * Used to show the touch buttons only during real play and to autosave with the game's own routine.
 */
#include "Port.h"

#include "game/MainController.h"
#include "game/GlobalSave.h"
#include "game/content/CommonGame.h"

namespace Port {

static Scene* sceneOrNull() {
    MainController* mc = MainController::getInstance();
    if (mc->getStep() != GAME) return 0;
    return mc->getGameController()->getSceneController()->getScene();
}

Screen currentScreen() {
    static Screen last = SCR_NONE;
    MainController* mc = MainController::getInstance();
    Screen result = SCR_NONE;
    switch (mc->getStep()) {
        case TITRE: result = SCR_TITLE; break;
        case MENU: result = SCR_MENU; break;
        case GAME: {
            GameController* g = mc->getGameController();
            switch (g->getStep()) {
                case GAME_MAIN: {
                    Scene* sc = g->getSceneController()->getScene();
                    bool dead = sc->getLink()->getStatus()->getVirtualLife() <= 0;
                    result = dead ? SCR_GAME_OTHER : SCR_GAMEPLAY;
                    break;
                }
                case GAME_SWITCH_MAP: case GAME_SWITCH_ROOM: case GAME_TELEPORT:
                    /* short automatic transitions: keep what was shown (no flicker of the buttons) */
                    result = (last == SCR_GAMEPLAY) ? SCR_GAMEPLAY : SCR_GAME_OTHER;
                    break;
                default:
                    result = SCR_GAME_OTHER;
                    break;
            }
            break;
        }
        default: result = SCR_NONE; break;
    }
    last = result;
    return result;
}

bool cinematicRunning() {
    Scene* sc = sceneOrNull();
    if (sc == 0) return false;
    MainController* mc = MainController::getInstance();
    if (mc->getGameController()->getStep() != GAME_MAIN) return false;
    return sc->getAnimationInGame()->isRunning();
}

void autosaveIfPossible() {
    MainController* mc = MainController::getInstance();
    if (mc->getStep() != GAME) return;
    GameController* g = mc->getGameController();
    if (g->getStep() != GAME_MAIN || g->getSave() == 0) return;
    Scene* sc = g->getSceneController()->getScene();
    if (sc->getLink()->getStatus()->getVirtualLife() <= 0) return;      /* never save a dead Link */
    if (sc->getAnimationInGame()->isRunning()) return;                  /* nor the middle of a cut-scene */
    g->saveData();                                                     /* the game's own save routine */
}

bool hasNaviSpell(int spell) {
    Scene* sc = sceneOrNull();
    if (sc == 0) return false;
    Inventory* inv = sc->getLink()->getInventory();
    switch (spell) {
        case 0: return inv->hasObject(NAVI_HEAL);
        case 1: return inv->hasObject(NAVI_ATT);
        case 2: return inv->hasObject(NAVI_DEF);
        case 3: return inv->hasObject(NAVI_ULT);
    }
    return false;
}

bool hasBarterBag() {
    Scene* sc = sceneOrNull();
    return sc != 0 && sc->getLink()->getInventory()->hasObject(SAC_TROC);
}

bool hasBoots() {
    Scene* sc = sceneOrNull();
    return sc != 0 && sc->getLink()->getInventory()->hasObject(BOTTES);
}

bool naviMovable() {
    Scene* sc = sceneOrNull();
    return sc != 0 && sc->getAvancement() >= AV_NAVI_IS_MOVABLE;
}

bool oniLinkUnlocked() {
    return GlobalSave::getInstance()->isOniLinkUnlocked();
}

} // namespace Port
