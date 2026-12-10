#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
#include <array>
#include <math.h>
#pragma once
using namespace std;

inline int scale = 60; // 60
inline double projd = 0.0f;
inline double FOV = 90;
inline double f;
struct Point2D {
    double x, y;
};
struct Point3 {
    double x, y, z;
};
struct Point4 {
    double x,y,z,w;
};
struct Object {
    struct vector<Point3> vertices;
    vector<vector<int>> edges;
    double m = 1;
    Point3 pos = {0,0,0};
    Point3 v = {0,0,0};
    Point3 a = {0,0,0};
    vector<Point3> normalv;
    vector<Point3> midd;
    bool moveable = true;
    double xangle=0; double yangle=0;
    double xanglev=0; double yanglev=0;
};
Point3 project(Point3 p);
Point4 project4(Point4 p);
Point3 rotate(Point3 p, double anglex, double angley);
Point4 rotate4(Point4 p, double anglex, double angley);
vector<vector<Point3>> cliptriangle(vector<Point3> p, Point3 planenormal);
vector<vector<Point3>> cliptrianglesagaisntplane(vector<vector<Point3>> triangles, Point3 planenormal);
vector<vector<Point3>> clipobjectagainstplane(Object object, Point3 camerapos, double cangx, double cangy, Point3 planenormal);