#include "math_utils.h"
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
#include <array>
#include <math.h>
#include <iostream>
#include "window.h"
using namespace std;

Point3 project(Point3 p) {
    double zoffset = p.z+projd;
    //return {x:projscale*p.x/FOV/zoffset, y:projscale*p.y/FOV/zoffset, z:zoffset};
    return {x:WIDTH/2+scale*f*p.x/zoffset, y:HEIGHT/2-scale*f*p.y/zoffset, z:p.z}; // +380
}
vec4 project4(vec4 p) {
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

vec4 rotate4(vec4 p, double anglex, double angley) {
    vec4 r = {.x=0,.y=0,.z=0,.w=1};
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


bool checkboundingobjects(Point3 predictpos1, Point3 predictpos2, double br1, double br2) {
    Point3 delta = {
        .x=predictpos2.x-predictpos1.x,
        .y=predictpos2.y-predictpos1.y,
        .z=predictpos2.z-predictpos1.z
    };
    double distance = sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z);
    if(distance>br1+br2) {
        return false;
    } else {
        return true;
    }
}

bool checkboundingobjects(Object obj1, Object obj2) {
    return checkboundingobjects(obj1.pos, obj2.pos, obj1.boundingradius, obj2.boundingradius);
}

bool checkagaisntplane(Object object, Point3 camerapos, Point3 planenormal, double cangx, double cangy) {
    Point3 robjpos = {
        .x=object.pos.x-camerapos.x,
        .y=object.pos.y-camerapos.y,
        .z=object.pos.z-camerapos.z
    };
    robjpos = rotate(robjpos, cangx, cangy);
    double distance=signedd(robjpos, planenormal);
    if(distance<0&&abs(distance)>=object.boundingradius) {
        return false;
    } else {
        return true;
    }
}

vector<SDLTriangle> depthsort(vector<SDLTriangle> triangles) {
    vector<SDLTriangle> newtriangles;
    bool sort = true;
    int i = 0; // for triangles
    if(triangles.size()==0) {
        return {};
    }
    while(sort) {
        int j = 0; // index to insert triangle to newtriangles
        if(i>=triangles.size()-1) {
            sort = false;
            break;
        }
        // check if fully ordered
        if(i == triangles.size()-1) {
            for(int n = 0; n < newtriangles.size(); n++) {
                if(newtriangles[n+1].z<=newtriangles[n].z) {

                } else {
                    sort = false;
                    break;
                }
            }
        }
        if(newtriangles.size()>0) {
            for(int n = 0; n < newtriangles.size()-1; n++) { // for newtriangles
                cout<<"ind: "<<n<<"\n";
                cout<<newtriangles[n].z<<"\n";
                cout<<"newind: "<<i<<"\n";
                cout<<triangles[i].z<<"\n";
                if(triangles[i].z<=newtriangles[n].z) {
                    j = n;
                }
            }
        }
        newtriangles.insert(newtriangles.begin()+j, triangles[i]);
        i++;
    }
    return newtriangles;
}


Point3 rotateobjp(Point3 p, Point3 R[3]) {
    Point3 rf = {
        .x=R[0].x*p.x+R[0].y*p.y+R[0].z*p.z,
        .y=R[1].x*p.x+R[1].y*p.y+R[1].z*p.z,
        .z=R[2].x*p.x+R[2].y*p.y+R[2].z*p.z
    };
    return rf;
}

double getRdet(Point3 R[3]) {
    double det = R[0].x*(R[1].y*R[2].z-R[2].y*R[2].z)-
                 R[0].y*(R[0].y*R[2].z-R[2].y*R[0].z)+
                 R[0].z*(R[0].y*R[1].z-R[1].y*R[0].z);
    return det;
}

Point3 rotateobjpquat(Point3 p3, vec4 q) {
    vec4 p = {
        .x = p3.x,
        .y = p3.y,
        .z = p3.z,
        .w = 0
    };
    double xf = p.x*(1-2*q.y*q.y-2*q.z*q.z)+p.y*(2*q.x*q.y-2*q.w*q.z)+p.z*(2*q.x*q.z+2*q.w*q.y);
    double yf = p.x*(2*q.x*q.y+2*q.w*q.z)+p.y*(1-2*q.x*q.x-2*q.z*q.z)+p.z*(2*q.y*q.z-2*q.w*q.x);
    double zf = p.x*(2*q.x*q.z-2*q.w*q.y)+p.y*(2*q.y*q.z+2*q.w*q.x)+p.z*(1-2*q.x*q.x-2*q.y*q.y);
    Point3 pf = {
        .x = xf,
        .y = yf,
        .z = zf
    };
    return (pf);
}

Point3 fproject(Object obj, Point3 p, Point3 camerapos, double cangx, double cangy) {
    Point3 pselfrot = rotateobjpquat(p, obj.omega);
    Point3 preltocamera = {
        .x = obj.pos.x+pselfrot.x-camerapos.x,
        .y = obj.pos.y+pselfrot.y-camerapos.y,
        .z = obj.pos.z+pselfrot.z-camerapos.z
    };
    Point3 protfromcamera = rotate(preltocamera, cangx, cangy);
    Point3 projp = project(protfromcamera);
    return projp;
}