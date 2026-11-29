#pragma once
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
using namespace std;

double projd=0.0f; double FOV = 60.0f;
double projscale=600.0f;
struct Point2D {
    double x, y;
};
struct Point3D {
    double x, y, z;
};
struct Object {
    struct vector<Point3D> vertices;
    vector<vector<int>> edges;
    double m = 1;
    Point3D pos = {0,0,0};
    Point3D v = {0,0,0};
    Point3D a = {0,0,0};
    vector<Point3D> normalv;
    vector<Point3D> midd;
    bool moveable = true;
    double xangle=0; double yangle=0;
    double xanglev=0; double yanglev=0;
};
Point3D project(Point3D p) {
    double zoffset = p.z+projd;
    return {x:projscale*p.x/FOV/zoffset, y:projscale*p.y/FOV/zoffset, z:zoffset};
}

vector<array<SDL_FPoint,3>> gennewt(vector<SDL_FPoint> poly) {
    vector<array<SDL_FPoint,3>> newpolys;
    SDL_FPoint p0 = poly[0];
    for(int n = 1; n < poly.size()-1; n++) {
        array<SDL_FPoint,3> newpoly;
        newpoly[0] = p0;
        newpoly[1] = poly[n];
        newpoly[2] = poly[n+1];
        newpolys.push_back(newpoly); //sdf sljkbhsgdfg sdisuiohuidsufg
    }
    return newpolys;
}