#pragma once
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
using namespace std;

bool satcheck(Object obj1, Object obj2, vec3 facenormal);

bool satcheck(vector<vec3> vertices1, vector<vec3> vertices2, vec3 axis);

double getdsatcheck(vector<vec3> vertices1, vector<vec3> vertices2, vec3 axis);