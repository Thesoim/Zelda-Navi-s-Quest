/*

    Zelda Navi's Quest

    Copyright (C) 2013-2014  Vincent Jouillat

    Please send bugreports with examples or suggestions to www.zeldaroth.fr

    Android port (The Soim): display and input go through the port layer (see port/).

*/

#include "WindowManager.h"

#include "Port.h"

WindowManager WindowManager::instance=WindowManager();

WindowManager::WindowManager() : name(""), event(0), windowTmp(0), lastAnimTime(0), open(false) {
}

WindowManager::~WindowManager() {
}

WindowManager* WindowManager::getInstance() {
    return &instance;
}

int WindowManager::createWindow(string title, string icon) {
    if (icon.size() == 0); // the window icon is the application icon on Android

    name = title;

    if (!Port::init(title.c_str())) {
        return -1;
    }

    // the game draws in the top-left 320x240 area of this surface (as in the original engine)
    windowTmp = SDL_CreateRGBSurface(SDL_HWSURFACE, 640, 480, 32, 0, 0, 0, 0);
    if (windowTmp == 0) {
        return -1;
    }

    event = new Event();

    lastAnimTime = SDL_GetTicks();
    open = true;
    return 0;
}

bool WindowManager::isOpened() {
    return open;
}

Event* WindowManager::getEvent() {
    bool quit = false;
    Port::pollInput(event, &quit);
    if (quit) {
        event->setEvent(QUIT, true);
    }
    return event;
}

void WindowManager::close() {
    open = false;
}

void WindowManager::display() {
    Port::present(windowTmp);

    if (SDL_GetTicks() < lastAnimTime + (1000 / 60)) SDL_Delay(lastAnimTime + (1000 / 60) - SDL_GetTicks());
    lastAnimTime = SDL_GetTicks();
}

void WindowManager::draw(SDL_Surface* object) {
    SDL_BlitSurface(object, NULL, windowTmp, NULL);
}

void WindowManager::draw(WImage* image, int srcX, int srcY, int srcW, int srcH, int dstX, int dstY, int alpha) {
    SDL_Rect src;
    src.x = srcX;
    src.y = srcY;
    src.w = srcW;
    src.h = srcH;

    SDL_Rect dst;
    dst.x = dstX;
    dst.y = dstY;

    SDL_BlitSurface(image->getImage(), &src, windowTmp, &dst);
}

void WindowManager::exit() {
    SDL_FreeSurface(windowTmp);
    windowTmp = 0;
    Port::shutdown();
    SDL_Quit();
}
