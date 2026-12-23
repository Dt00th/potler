#pragma once
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <string>
#include <vector>
#include "math_utils.h"
using namespace std;

inline string terminaltext;
inline vector<string> tinputhistory;
inline int historyindex = 0;
inline int terminalpos = 0;
inline vector<string> terminaloutput;
inline int visout;
inline double statof = 3;
inline double terminaloutputfade = 0;
inline bool blinkterminal = false;
inline double blinkingtimerterminal = 0;
inline vector<string> terminaltooltip;

vector<string> getterminaltooltip(string input);

void terminalmode(bool mode, SDL_Window *window, SDL_Renderer *renderer);

void submitcommand(string input, bool recordcommand, vec3 camerapos);