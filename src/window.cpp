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
    //SDL_CreateWindowAndRenderer("potler",WIDTH,HEIGHT,0,&window,&renderer);
    window = SDL_CreateWindow("potler", WIDTH, HEIGHT, 0);
    renderer = SDL_CreateGPURenderer(nullptr, window);
    SDL_GetWindowSurface(window);
    SDL_UpdateWindowSurface(window);
    SDL_SetWindowRelativeMouseMode(window, true);
    SDL_SetWindowResizable(window, true);
    //SDL_ShowCursor();
    
    // engine.start()
    start();
    // sdl loop
    running = true;
    bool fullscreen = false;
    SDL_Event event;
    ltime = chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now().time_since_epoch()).count();
    while (running) {
        while (SDL_PollEvent(&event)) {
            mouse = SDL_GetMouseState(&mousex, &mousey);
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            //if(event.type == SDL_EVENT_KEY_UP) {
            //    cout<<SDL_GetKeyName(event.key.key)<<", ";
            //}
            if(event.type == SDL_EVENT_KEY_UP && paused && event.key.key == SDLK_Q) {
                running = false;
            }
            if(event.type == SDL_EVENT_WINDOW_RESIZED) {
                cout<<"resize ";
                updatescreen();
            }
            if(event.type == SDL_EVENT_KEY_UP && event.key.key == SDLK_F11) { // toggle fullscreen
                if(fullscreen) { // turn off fullscreen
                    fullscreen = false;
                    SDL_SetWindowFullscreen(window, false);
                } else if(!fullscreen) { // turn on fullscreen
                    fullscreen = true;
                    SDL_SetWindowFullscreen(window, true);
                }
            }
            if(event.type == SDL_EVENT_KEY_UP && event.key.key==SDLK_ESCAPE) { // toggle pause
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

        //mainloop
        mainloop();
    }
    SDL_DestroyWindow(window);  
    SDL_Quit();
}