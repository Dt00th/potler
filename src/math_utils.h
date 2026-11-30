#pragma once
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
using namespace std;

int scale = 60; // 60
double projd=0.0f; double FOV = 60.0f;
double projscale=600.0f;
double f = 10;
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
Point3 project(Point3 p) {
    double zoffset = p.z+projd;
    return {x:projscale*p.x/FOV/zoffset, y:projscale*p.y/FOV/zoffset, z:zoffset};
}
Point4 project4(Point4 p) {
    return {x:f/p.z*p.x, y:f/p.z*p.y, z:p.z, w:p.w};
}

Point3 rotate(Point3 p, double anglex, double angley) {
    Point3 r = {.x=0,.y=0,.z=0};
    double cosx = cos(anglex);double sinx = sin(anglex);
    double cosy = cos(angley);double siny = sin(angley);
    double x1 = p.x*cosy-p.z*siny;
    double z1 = p.x*siny+p.z*cosy;
    r.x = x1; r.z = z1;

    double y2 = p.y*cosx-z1*sinx;
    double z2 = p.y*sinx+z1*cosx;
    r.y = y2; r.z = z2;

    // as matrix
    r.x=p.x*cosy-p.z*siny;
    r.y=p.y*cosx-p.x*siny*sinx-p.z*cosy*sinx;
    r.z=p.y*sinx+p.x*siny*cosx+p.z*cosy*cosx;
    return r;
}

Point4 rotate4(Point4 p, double anglex, double angley) {
    Point4 r = {.x=0,.y=0,.z=0,.w=1};
    double cosx = cos(anglex);double sinx = sin(anglex);
    double cosy = cos(angley);double siny = sin(angley);
    r.x=p.x*cosy-p.z*siny;
    r.y=p.y*cosx-p.x*siny*sinx-p.z*cosy*sinx;
    r.z=p.y*sinx+p.x*siny*cosx+p.z*cosy*cosx;
    r.w =p.w;
    return r;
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

Point3** cliptriangleagaisntplane(Point3** triangle, Point3* n) {

}

vector<vector<Point3>> cliptriangle(vector<Point3> triangle, Point3 n) { // optimize
    Point3 A = triangle[0]; Point3 B = triangle[1]; Point3 C = triangle[2];
    double dA = n.x*A.x+n.y*A.y+n.z*A.z;double dB = n.x*B.x+n.y*B.y+n.z*B.z;double dC = n.x*C.x+n.y*C.y+n.z*C.z;
    if(dA>0&&dB>0&&dC>0) {
        return {triangle};
    } else if(dA<=0&&dB<=0&&dC<=0) {
        return {};
    } else if(dA>0&&dB<=0&&dC<=0) { // A is inside
        Point3 AB = {
            .x=B.x-A.x,
            .y=B.y-A.y,
            .z=B.z-A.z
        };
        double t0 = -dA/(n.x*AB.x+n.y*AB.y+n.z*AB.z);
        Point3 Q0 = {
            .x=A.x+t0*AB.x,
            .y=A.y+t0*AB.y,
            .z=A.z+t0*AB.z
        };
        Point3 AC = {
            .x=B.x-A.x,
            .y=B.y-A.y,
            .z=B.z-A.z
        };
        double t1 = -dA/(n.x*AC.x+n.y*AC.y+n.z*AC.z);
        Point3 Q1 = {
            .x=A.x+t1*AC.x,
            .y=A.y+t1*AC.y,
            .z=A.z+t1*AC.z
        };
        vector<Point3> newtriangle = {
            A,
            Q0,
            Q1
        };
        return {newtriangle};
    } else if(dA<=0&&dB>0&&dC<=0) { // B is inside
        Point3 BC = {
            .x=B.x-C.x,
            .y=B.y-C.y,
            .z=B.z-C.z
        };
        double t0 = -dB/(n.x*BC.x+n.y*BC.y+n.z*BC.z);
        Point3 Q0 = {
            .x=B.x+t0*BC.x,
            .y=B.y+t0*BC.y,
            .z=B.z+t0*BC.z
        };
        Point3 BA = {
            .x=A.x-B.x,
            .y=A.y-B.y,
            .z=A.z-B.z
        };
        double t1 = -dB/(n.x*BA.x+n.y*BA.y+n.z*BA.z);
        Point3 Q1 = {
            .x=B.x+t1*BA.x,
            .y=B.y+t1*BA.y,
            .z=B.z+t1*BA.z
        };
        vector<Point3> newtriangle = {
            B,
            Q0,
            Q1
        };
        return {newtriangle};
    } else if(dA<=0&&dB>0&&dC<=0) { // C is inside
        Point3 CA = {
            .x=A.x-C.x,
            .y=A.y-C.y,
            .z=A.z-C.z
        };
        double t0 = -dB/(n.x*CA.x+n.y*CA.y+n.z*CA.z);
        Point3 Q0 = {
            .x=C.x+t0*CA.x,
            .y=C.y+t0*CA.y,
            .z=C.z+t0*CA.z
        };
        Point3 CB = {
            .x=B.x-C.x,
            .y=B.y-C.y,
            .z=B.z-C.z
        };
        double t1 = -dB/(n.x*CB.x+n.y*CB.y+n.z*CB.z);
        Point3 Q1 = {
            .x=C.x+t1*CB.x,
            .y=C.y+t1*CB.y,
            .z=C.z+t1*CB.z
        };
        vector<Point3> newtriangle = {
            C,
            Q0,
            Q1
        };
        return {newtriangle};
    } else {
        return {triangle};
    }
}