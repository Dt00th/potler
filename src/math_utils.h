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
struct vec3 {
    double x, y, z;
};
struct vec4 {
    double x,y,z,w;
};
struct Object {
    // physical properties
    double m = 1;
    bool moveable = true;
    bool gravity = true;
    // geometry
    vector<vec3> vertices;
    double boundingradius = 1;
    vector<vector<int>> edges;
    vector<vec3> normalv;
    vector<vec3> midd;
    // linear motion
    vec3 pos = {0,0,0};
    vec3 v = {0,0,0};
    vec3 a = {0,0,0};
    // angular motion
    vec3 omega = {.x=0,.y=0,.z=0};
    vec4 orientation = {.x=0, .y=0, .z=0, .w=1}; // quaternion orientation
    vec3 L; // angular momentum
    vec3 invI0[3]; // inertia tensor
};
struct Mesh {
    // geometry
    vector<double> tboundingr;
    vector<vec3> vertices;
    vector<vec3> normalv;
    vector<vec3> midd;
    vector<vector<int>> edges;
    // world transform
    vec3 pos = {.x = 0, .y = 0, .z = 0};
    vec4 orientation = {.x = 0, .y = 0, .z = 0, .w = 1};
};
struct SDLTriangle {
    double z;
    vector<SDL_FPoint> points;
    SDL_FColor color;
};
vec3 project(vec3 p);
vec4 project4(vec4 p);
vec3 rotate(vec3 p, double anglex, double angley);
double signedd(vec3 p, vec3 planenormal);
vector<vector<vec3>> cliptriangle(vector<vec3> p, vec3 planenormal);
vector<vector<vec3>> cliptrianglesagaisntplane(vector<vector<vec3>> triangles, vec3 planenormal);
vector<vector<vec3>> clipobjectagainstplane(Object object, vec3 camerapos, double cangx, double cangy, vec3 planenormal);
bool checkboundingobjects(vec3 predictpos1, vec3 predictpos2, double br1, double br2);
bool checkboundingobjects(Object obj1, Object obj2);
bool checkobjagaisntplane(Object object, vec3 camerapos, vec3 planenormal, vec4 cameraorientation);
vector<SDLTriangle> depthsort(vector<SDLTriangle> triangles);

vec3 fproject(Object obj, vec3 p, vec3 camerapos, vec4 cameraorientation);
vec3 fproject(Mesh mesh, vec3 p, vec3 camerapos, vec4 cameraorientation);
vec3 projectfromc(vec3 p, vec3 camerapos, vec4 cameraorientation);

// quaternions
vec4 multq(vec4 q0, vec4 q1);
vec3 rotatepquat(vec3 p, vec4 q);
vec4 rotateq(vec4 q, vec3 axis, double deltatime);
vec3 rotatepinvq(vec3 p, vec4 q);
vec4 invq(vec4 q);