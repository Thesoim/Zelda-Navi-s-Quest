/*

    Zelda Navi's Quest

    Copyright (C) 2013-2014  Vincent Jouillat

    Please send bugreports with examples or suggestions to www.zeldaroth.fr

*/

#ifndef __COMMON_H__
#define __COMMON_H__

#define FULLSCREEN          true
#define WINDOW_SIZE_W       640
#define WINDOW_SIZE_H       480

#define GAME_SIZE_W         320
#define GAME_SIZE_H         240

#define CASE                16

#include <sstream>
#include <iostream>
#include <fstream>

// Android port: the original code uses sqrt/cos/sin/abs... unqualified and used to get <math.h> through
// SDL_gfx's headers (SDL_rotozoom.h); include them explicitly.
#include <cmath>
#include <math.h>
#include <cstdlib>
#include <cstring>
#include <cstdio>

#ifdef __vita__
#include <psp2/kernel/clib.h>
#define printf sceClibPrintf
#endif

using namespace std;

#endif  // Common.h

