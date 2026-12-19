#pragma once
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
using namespace std;

bool satcheck(Object obj1, Object obj2, Point3 facenormal);

bool satcheck(vector<Point3> vertices1, vector<Point3> vertices2, Point3 axis);

double getdsatcheck(vector<Point3> vertices1, vector<Point3> vertices2, Point3 axis);