/*

    Zelda Navi's Quest

    Copyright (C) 2013-2014  Vincent Jouillat

    Please send bugreports with examples or suggestions to www.zeldaroth.fr

    Android port (The Soim): display and input go through the port layer (see port/).

*/

#ifndef __WINDOWMANAGER_H__
#define __WINDOWMANAGER_H__

#include <SDL/SDL.h>
#include <SDL/SDL_image.h>

#include "../common/Common.h"
#include "Event.h"

#include "../resources/WImage.h"

class WindowManager {
    public :
        static WindowManager* getInstance();
        int createWindow(string title, string icon);
        bool isOpened();
        Event* getEvent();
        void close();
        void display();

        void draw(WImage* image, int srcX, int srcY, int srcW, int srcH, int dstX, int dstY, int alpha = 255);
        void draw(SDL_Surface* object);

        void exit();

    private :
        WindowManager();
        ~WindowManager();
        static WindowManager instance;

        string name;
        Event* event;

        SDL_Surface* windowTmp;

        Uint32 lastAnimTime;
        bool open;
};

#endif  // WindowManager.h
