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
struct vec4 {
    double x,y,z,w;
};
struct Object {
    // physical properties
    double m = 1;
    bool moveable = true;
    bool gravity = false;
    
    double xangle=0; double yangle=0;
    double xanglev=0; double yanglev=0;
    // geometry
    vector<Point3> vertices;
    double boundingradius = 1;
    vector<vector<int>> edges;
    vector<Point3> normalv;
    vector<Point3> midd;
    // linear motion
    Point3 pos = {0,0,0};
    Point3 v = {0,0,0};
    Point3 a = {0,0,0};
    // angular motion
    vec4 omega = {.x=0, .y=0, .z=0, .w=0}; // quaternion orientation
    Point3 L; // angular momentum
    Point3 invI0; // inertia tensor
};
struct SDLTriangle {
    double z;
    vector<SDL_FPoint> points;
    SDL_FColor color;
};
Point3 project(Point3 p);
vec4 project4(vec4 p);
Point3 rotate(Point3 p, double anglex, double angley);
vec4 rotate4(vec4 p, double anglex, double angley);
vector<vector<Point3>> cliptriangle(vector<Point3> p, Point3 planenormal);
vector<vector<Point3>> cliptrianglesagaisntplane(vector<vector<Point3>> triangles, Point3 planenormal);
vector<vector<Point3>> clipobjectagainstplane(Object object, Point3 camerapos, double cangx, double cangy, Point3 planenormal);
bool checkboundingobjects(Point3 predictpos1, Point3 predictpos2, double br1, double br2);
bool checkboundingobjects(Object obj1, Object obj2);
bool checkagaisntplane(Object object, Point3 camerapos, Point3 planenormal, double cangx, double cangy);
vector<SDLTriangle> depthsort(vector<SDLTriangle> triangles);

Point3 rotateobjp(Point3 p, Point3 R[3]);
double getRdet(Point3 R[3]);
Point3 fproject(Object obj, Point3 p, Point3 camerapos, double cangx, double cangy);

Point3 rotateobjpquat(Point3 p, vec4 q);