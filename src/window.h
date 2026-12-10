#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#pragma once
using namespace std;

inline const int WIDTH = 1200;
inline const int HEIGHT = 800;
inline const double FPS = 60;
// SDL
inline SDL_Window *window = NULL;
inline SDL_Renderer *renderer = NULL;
// keys
inline const bool *keys = SDL_GetKeyboardState(NULL);

void startwindow();