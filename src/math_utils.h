#pragma once
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
using namespace std;

int scale = 60; // 60
double projd=0.0f; double FOV = 60.0f;
double projscale=600.0f;
double f = 1;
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
vector<vector<Point3>> gennewt(vector<Point3> poly) {
    vector<vector<Point3>> newpolys;
    Point3 p0 = poly[0];
    for(int n = 1; n < poly.size()-1; n++) {
        vector<Point3> newpoly;
        newpoly[0] = p0;
        newpoly[1] = poly[n];
        newpoly[2] = poly[n+1];
        newpolys.push_back(newpoly); //sdf sljkbhsgdfg sdisuiohuidsufg
    }
    return newpolys;
}

Point3 intersection(Point3 p0, Point3 p1, Point3 planenormal) {
    Point3 delta = {
        .x=p1.x-p0.x,
        .y=p1.y-p0.y,
        .z=p1.z-p0.z
    };
    double t = -(planenormal.x*p0.x+planenormal.y*p0.y+planenormal.z*p0.z)/(planenormal.x*delta.x+planenormal.y*delta.y+planenormal.z*delta.z);
    Point3 Q = {
        .x=p0.x+t*delta.x,
        .y=p0.y+t*delta.y,
        .z=p0.z+t*delta.z
    };
    return Q;
}

double signedd(Point3 p, Point3 planenormal) {
    return p.x*planenormal.x+p.y*planenormal.y+p.z*planenormal.z;
}

vector<vector<Point3>> cliptriangle(vector<Point3> p, Point3 planenormal) {
    double d[3];
    d[0] = signedd(p[0], planenormal);
    d[1] = signedd(p[1], planenormal);
    d[2] = signedd(p[2], planenormal);
    vector<int> dout;
    vector<int> din;
    for(int n = 0; n < 3; n++) {
        d[n] = signedd(p[n], planenormal);
        if(d[n]>=0) {
            din.push_back(n);
        } else {
            dout.push_back(n);
        }
    }
    if(dout.size()==0) { // all are in
        return {{p[0],p[1],p[2]}};
    } else if(dout.size()==3) { // all are out
        return {};
    } else if(dout.size()==2) { // only one is in
        Point3 A = p[din[0]];
        Point3 B = p[dout[0]];
        Point3 C = p[dout[1]];
        Point3 Bf = intersection(A, B, planenormal);
        Point3 Cf = intersection(A, C, planenormal);
        return {{A, Bf, Cf}};
    } else { // only one is out
        Point3 C = p[dout[0]];
        Point3 A = p[din[0]];
        Point3 B = p[din[1]];
        Point3 Af = intersection(C, A, planenormal);
        Point3 Bf = intersection(C, B, planenormal);
        return {{A, B, Af}, {Af, B, Bf}};
    }
}

vector<vector<Point3>> cliptrianglesagaisntplane(vector<vector<Point3>> triangles, Point3 planenormal) { // TODO: Update to SDL_FPoint and maybe to Point4
    vector<vector<Point3>> clippedtriangles = {};
    for(int n = 0; n < triangles.size(); n++) { // TODO: triangle discard optimization
        vector<vector<Point3>> newclippedtriangles = cliptriangle(triangles[n], planenormal);
        for(int i = 0; i < newclippedtriangles.size(); i++) {
            clippedtriangles.push_back(newclippedtriangles[i]);
        }
    }
    return clippedtriangles;
}

vector<vector<Point3>> clipobjectagainstplane(Object object, Point3 camerapos, double cangx, double cangy, Point3 planenormal) {
    vector<vector<Point3>> triangles;
    for(int n = 0; n < object.edges.size(); n++) { // for polygon
        vector<Point3> triangle;
        for(int i = 0; i < object.edges[n].size();i++) { // for vertex
            int vertind = object.edges[n][i];
            Point3 vertex = {
                .x=object.pos.x+object.vertices[vertind].x-camerapos.x,
                .y=object.pos.y+object.vertices[vertind].y-camerapos.y,
                .z=object.pos.z+object.vertices[vertind].z-camerapos.z
            };
            vertex = rotate(vertex, cangx, cangy);
            triangle.emplace_back(vertex);
        }
        auto trianglesnew = cliptrianglesagaisntplane({triangle}, planenormal);
        triangles.insert(triangles.end(), triangles.begin(), triangles.end());
    }
    return triangles;
}