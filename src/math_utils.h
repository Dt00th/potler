#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
#include <array>
#include <math.h>
#pragma once
using namespace std;

inline int scale = 1; // 60
inline double projd = 0.0f;
inline double FOV = 90;
inline double f;
const double tpi = 3.14159265358979323846/2;
const double pi = 3.14159265358979323846;
const double hpi = 3.14159265358979323846/2;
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
    double xangle=0; double yangle=0;
    double xanglev=0; double yanglev=0;
    vector<Point3> vertices;
    double boundingradius = 1;
    vector<vector<int>> edges;
    vector<Point3> normalv;
    vector<Point3> midd;
    Point3 pos = {0,0,0};
    Point3 v = {0,0,0};
    Point3 a = {0,0,0};
    double m = 1;
    bool moveable = true;
    bool gravity = true;
};
struct SDLTriangle {
    double z;
    vector<SDL_FPoint> points;
    SDL_FColor color;
};
Point3 project(Point3 p);
Point4 project4(Point4 p);
Point3 rotate(Point3 p, double anglex, double angley);
Point4 rotate4(Point4 p, double anglex, double angley);
vector<vector<Point3>> cliptriangle(vector<Point3> p, Point3 planenormal);
vector<vector<Point3>> cliptrianglesagaisntplane(vector<vector<Point3>> triangles, Point3 planenormal);
vector<vector<Point3>> clipobjectagainstplane(Object object, Point3 camerapos, double cangx, double cangy, Point3 planenormal);
bool checkboundingobjects(Point3 predictpos1, Point3 predictpos2, double br1, double br2);
bool checkboundingobjects(Object obj1, Object obj2);
bool checkagaisntplane(Object object, Point3 camerapos, Point3 planenormal, double cangx, double cangy);
vector<SDLTriangle> depthsort(vector<SDLTriangle> triangles);