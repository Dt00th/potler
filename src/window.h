#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#pragma once
using namespace std;

inline int WIDTH = 1200;
inline int HEIGHT = 800;
inline const double FPS = 1000;
// SDL
inline SDL_Window *window = NULL;
inline SDL_Renderer *renderer = NULL;
// keys
inline const bool *keys = SDL_GetKeyboardState(NULL);
//
inline bool paused = false;
inline bool running = false;

void startwindow();