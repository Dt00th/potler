#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <string>
#include <cmath>
#include <cstddef>
#include <vector>
#include <iostream>
#include <fstream>
#include <chrono>
#include <math.h>
#include <random>
#include "main.h"
#include "engine.h"
#include "window.h"

void startwindow() {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_CreateWindowAndRenderer("potler",WIDTH,HEIGHT,0,&window,&renderer);
    SDL_GetWindowSurface(window);
    SDL_UpdateWindowSurface(window);
    SDL_SetWindowRelativeMouseMode(window, true);
    SDL_SetWindowResizable(window, true);
    //SDL_ShowCursor();
    
    start();
    // sdl loop
    bool running = true;
    bool paused = false;
    SDL_Event event;
    double ltime = chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now().time_since_epoch()).count();
    while (running) {
        while (SDL_PollEvent(&event)) {
            if(SDL_GetKeyboardState(NULL)[SDL_SCANCODE_Q]==true&&paused) {
                running = false;
            }
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if(event.type == SDL_EVENT_KEY_UP && event.key.key==SDLK_ESCAPE) {
                if(paused) { // unpause
                    SDL_RenderClear(renderer);
                    SDL_SetWindowRelativeMouseMode(window, true);
                    paused = false;
                } else if(!paused&&!terminal) { // pause
                    paused = true;
                    SDL_SetWindowRelativeMouseMode(window, false);
                    // render "paused"
                    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
                    SDL_RenderDebugText(renderer,WIDTH/2,HEIGHT/2,"paused");
                    SDL_RenderPresent(renderer);
                }
            }
            handlekeys(event);
        }
        SDL_GetWindowSizeInPixels(window, &WIDTH, &HEIGHT);

        auto now = chrono::steady_clock::now();
        double ctime = chrono::duration_cast<chrono::nanoseconds>(now.time_since_epoch()).count();
        if((abs(ctime-ltime)/1000000000)>=1/FPS && !paused) {
            mainloop((abs(ctime-ltime))/1000000000);
            ltime = ctime;
        }
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
}