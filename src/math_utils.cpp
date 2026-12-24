#include "math_utils.h"
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
#include <array>
#include <math.h>
#include <iostream>
#include "window.h"
using namespace std;

vec3 project(vec3 p) {
    double zoffset = p.z+projd;
    //return {x:projscale*p.x/FOV/zoffset, y:projscale*p.y/FOV/zoffset, z:zoffset};
    return {x:WIDTH/2+scale*f*p.x/zoffset, y:HEIGHT/2-scale*f*p.y/zoffset, z:p.z}; // +380
}
vec4 project4(vec4 p) {
    return {x:f/p.z*p.x, y:f/p.z*p.y, z:p.z, w:p.w};
}

vec3 rotate(vec3 p, double anglex, double angley) {
    vec3 r = {.x=0,.y=0,.z=0};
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
vector<vector<vec3>> gennewt(vector<vec3> poly) {
    vector<vector<vec3>> newpolys;
    vec3 p0 = poly[0];
    for(int n = 1; n < poly.size()-1; n++) {
        vector<vec3> newpoly;
        newpoly[0] = p0;
        newpoly[1] = poly[n];
        newpoly[2] = poly[n+1];
        newpolys.push_back(newpoly); //sdf sljkbhsgdfg sdisuiohuidsufg
    }
    return newpolys;
}

vec3 intersection(vec3 p0, vec3 p1, vec3 planenormal) {
    vec3 delta = {
        .x=p1.x-p0.x,
        .y=p1.y-p0.y,
        .z=p1.z-p0.z
    };
    double t = -(planenormal.x*p0.x+planenormal.y*p0.y+planenormal.z*p0.z)/(planenormal.x*delta.x+planenormal.y*delta.y+planenormal.z*delta.z);
    vec3 Q = {
        .x=p0.x+t*delta.x,
        .y=p0.y+t*delta.y,
        .z=p0.z+t*delta.z
    };
    return Q;
}

double signedd(vec3 p, vec3 planenormal) {
    return p.x*planenormal.x+p.y*planenormal.y+p.z*planenormal.z;
}

vector<vector<vec3>> cliptriangle(vector<vec3> p, vec3 planenormal) {
    double d[3];
    d[0] = signedd(p[0], planenormal);
    d[1] = signedd(p[1], planenormal);
    d[2] = signedd(p[2], planenormal);
    vector<int> dout;
    vector<int> din;
    for(int n = 0; n < 3; n++) {
        d[n] = signedd(p[n], planenormal);
        if(d[n]>=0) {
            din.emplace_back(n);
        } else {
            dout.emplace_back(n);
        }
    }
    if(dout.size()==0) { // all are in
        return {{p[0],p[1],p[2]}};
    } else if(dout.size()==3) { // all are out
        return {};
    } else if(dout.size()==2) { // only one is in
        vec3 A = p[din[0]];
        vec3 B = p[dout[0]];
        vec3 C = p[dout[1]];
        vec3 Bf = intersection(A, B, planenormal);
        vec3 Cf = intersection(A, C, planenormal);
        return {{A, Bf, Cf}};
    } else { // only one is out
        vec3 C = p[dout[0]];
        vec3 A = p[din[0]];
        vec3 B = p[din[1]];
        vec3 Af = intersection(C, A, planenormal);
        vec3 Bf = intersection(C, B, planenormal);
        return {{A, B, Af}, {Af, B, Bf}};
    }
}

vector<vector<vec3>> cliptrianglesagaisntplane(vector<vector<vec3>> triangles, vec3 planenormal) { // TODO: Update to SDL_FPoint and maybe to Point4
    vector<vector<vec3>> clippedtriangles = {};
    for(int n = 0; n < triangles.size(); n++) { // TODO: triangle discard optimization
        vector<vector<vec3>> newclippedtriangles = cliptriangle(triangles[n], planenormal);
        for(int i = 0; i < newclippedtriangles.size(); i++) {
            clippedtriangles.push_back(newclippedtriangles[i]);
        }
    }
    return clippedtriangles;
}

vector<vector<vec3>> clipobjectagainstplane(Object object, vec3 camerapos, double cangx, double cangy, vec3 planenormal) {
    vector<vector<vec3>> triangles;
    for(int n = 0; n < object.edges.size(); n++) { // for polygon
        vector<vec3> triangle;
        for(int i = 0; i < object.edges[n].size();i++) { // for vertex
            int vertind = object.edges[n][i];
            vec3 vertex = {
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


bool checkboundingobjects(vec3 predictpos1, vec3 predictpos2, double br1, double br2) {
    vec3 delta = {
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

bool checkobjagaisntplane(Object object, vec3 camerapos, vec3 planenormal, vec4 cameraorientation) {
    vec3 robjpos = {
        .x=object.pos.x-camerapos.x,
        .y=object.pos.y-camerapos.y,
        .z=object.pos.z-camerapos.z
    };
    robjpos = rotatepquat(robjpos, cameraorientation);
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


vec3 rotatepquat(vec3 p3, vec4 q) {
    vec4 p = {
        .x = p3.x,
        .y = p3.y,
        .z = p3.z,
        .w = 0
    };
    double xf = p.x*(1-2*q.y*q.y-2*q.z*q.z)+p.y*(2*q.x*q.y-2*q.w*q.z)+p.z*(2*q.x*q.z+2*q.w*q.y);
    double yf = p.x*(2*q.x*q.y+2*q.w*q.z)+p.y*(1-2*q.x*q.x-2*q.z*q.z)+p.z*(2*q.y*q.z-2*q.w*q.x);
    double zf = p.x*(2*q.x*q.z-2*q.w*q.y)+p.y*(2*q.y*q.z+2*q.w*q.x)+p.z*(1-2*q.x*q.x-2*q.y*q.y);
    vec3 pf = {
        .x = xf,
        .y = yf,
        .z = zf
    };
    return (pf);
}

vec4 invq(vec4 q) {
    return {.x = -q.x, .y = -q.y, .z = -q.z, .w = q.w};
}

vec3 rotatepinvq(vec3 p, vec4 q) {
    return rotatepquat(p, invq(q));
}

vec4 rotateq(vec4 q, vec3 axis, double deltatime) {
    double ang = sqrt(axis.x*axis.x+axis.y*axis.y+axis.z*axis.z);
    vec3 naxis;
    if(ang!=0) {
        naxis = {
            .x = axis.x/ang,
            .y = axis.y/ang,
            .z = axis.z/ang
        };
    }
    vec4 deltaq = {
        .x = naxis.x*sin(deltatime*ang/2),
        .y = naxis.y*sin(deltatime*ang/2),
        .z = naxis.z*sin(deltatime*ang/2),
        .w = cos(deltatime*ang/2)
    };
    vec4 q1 = q;
    vec4 q2 = deltaq;
    vec4 qf = {
        .x = q1.w*q2.x + q1.x*q2.w + q1.y*q2.z - q1.z*q2.y,
        .y = q1.w*q2.y - q1.x*q2.z + q1.y*q2.w + q1.z*q2.x,
        .z = q1.w*q2.z + q1.x*q2.y - q1.y*q2.x + q1.z*q2.w,
        .w = q1.w*q2.w - q1.x*q2.x - q1.y*q2.y - q1.z*q2.z
    };
    return qf;
}

vec4 multq(vec4 q0, vec4 q1) {
    vec4 qf = {
        .x = q0.w*q1.x+q0.x*q1.w+q0.y*q1.z-q0.z*q1.y,
        .y = q0.w*q1.y-q0.x*q1.z+q0.y*q1.w+q0.z*q1.x,
        .z = q0.w*q1.z+q0.x*q1.y-q0.y*q1.x+q0.z*q1.w,
        .w = q0.w*q1.w-q0.x*q1.x-q0.y*q1.y-q0.z*q1.z
    };
    return qf;
}

vec3 projectfromc(vec3 p, vec3 camerapos, vec4 cameraorientation) {
    vec3 pf = {
        .x = p.x-camerapos.x,
        .y = p.y-camerapos.y,
        .z = p.z-camerapos.z
    };
    pf = rotatepquat(pf, cameraorientation);
    pf = project(pf);
    return pf;
}

vec3 fproject(Object obj, vec3 p, vec3 camerapos, vec4 cameraorientation) {
    vec3 pselfrot = rotatepquat(p, obj.orientation);
    vec3 preltocamera = {
        .x = obj.pos.x+pselfrot.x-camerapos.x,
        .y = obj.pos.y+pselfrot.y-camerapos.y,
        .z = obj.pos.z+pselfrot.z-camerapos.z
    };
    vec3 protfromcamera = rotatepquat(preltocamera, cameraorientation);
    vec3 projp = project(protfromcamera);
    return projp;
}

vec3 fproject(Mesh mesh, vec3 p, vec3 camerapos, vec4 cameraorientation) {
    vec3 pselfrot = rotatepquat(p, mesh.orientation);
    vec3 preltocamera = {
        .x = mesh.pos.x+pselfrot.x-camerapos.x,
        .y = mesh.pos.y+pselfrot.y-camerapos.y,
        .z = mesh.pos.z+pselfrot.z-camerapos.z
    };
    vec3 protfromcamera = rotatepquat(preltocamera, cameraorientation);
    vec3 projp = project(protfromcamera);
    return projp;
}