#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
#include <math.h>
#include <random>
#include "math_utils.h"
#include "main.h"
#include "window.h"
#include <array>
#include <ctime>
#include <numbers>
using namespace std;

// engine mode
bool console = false;
// settings
float dvsize = 160.0f;
// visibility settings
bool vischeck = false;
bool drawv = false;
bool drawmidd = false;
bool rendernorm = false;
bool renderedges = true;
bool renderfaces = false;
bool flatshading = false; //TODO: flatshading
bool renderlightv = false;
bool showind = false;
// camera
Point3 camerapos = {.x=0,.y=0,.z=-5};
double cameraspeed = 10;
Point3 camerav = {.x=0,.y=0,.z=0};
double cangx = 0.0f; double cangy = 0.0f;
double xangle=0.0f;double yangle=0.0f;
double xanglev=0.0f;double yanglev=0.5f;
// world
vector<Object> objects;
Point3 lightv = {.x=1,.y=0,.z=0};

void makenormals() {
    for(int j = 0; j< objects.size();j++) {
        for(int i = 0; i < objects[j].edges.size();i++) { // for face
            Point3 p0 = objects[j].vertices[objects[j].edges[i][0]];
            Point3 p1 = objects[j].vertices[objects[j].edges[i][1]];
            Point3 p2 = objects[j].vertices[objects[j].edges[i][2]];
            double rx =(p1.y-p0.y)*(p2.z-p0.z)-(p1.z-p0.z)*(p2.y-p0.y);
            double ry =-(p1.x-p0.x)*(p2.z-p0.z)+(p1.z-p0.z)*(p2.x-p0.x);
            double rz =(p1.x-p0.x)*(p2.y-p0.y)-(p1.y-p0.y)*(p2.x-p0.x);
            double len = sqrt(rx*rx+ry*ry+rz*rz);
            Point3 normalv = {.x=rx/len, .y=ry/len, .z=rz/len};
            objects[j].normalv.push_back(normalv);
            //midd
            Point3 v0 = objects[j].vertices[objects[j].edges[i][0]];
            Point3 v1 = objects[j].vertices[objects[j].edges[i][1]];
            Point3 v2 = objects[j].vertices[objects[j].edges[i][2]];
            Point3 gmidd = {
                .x=(v0.x+v1.x+v2.x)/3,
                .y=(v0.y+v1.y+v2.y)/3,
                .z=(v0.z+v1.z+v2.z)/3
            };
            objects[j].midd.push_back(gmidd);
        }
    }
}

void genplane(Object* destobj, double width, double height, double xang, double yang) {
    Object object;
    object.vertices = {
        {.x=-width/2, .y=height/2, .z=0},
        {.x=width/2, .y=height/2, .z=0},
        {.x=-width/2, .y=-height/2, .z=0},
        {.x=width/2, .y=-height/2, .z=0}
    };
    for(int i = 0; i < object.vertices.size();i++) {
        object.vertices[i] = rotate(object.vertices[i],xang,yang);
    }
    object.edges = {
        {0,1,2},
        {1,3,2}
    };
    destobj->vertices=object.vertices;
    destobj->edges=object.edges;
}

void addt() {
    struct Object triangle = {
        .vertices={
            {.x=-.5,.y=0,.z=0},
            {.x=-0,.y=.5,.z=0},
            {.x=.5,.y=0,.z=0},
        },
        .edges={
            {0,1,2}
        }
    };
    objects.push_back(triangle);
}

void init() {
    objects = {};
    //random
    srand(time(0));

    // obj declaration
    // walls
    double wallw = .5e2; double wallh = .25e2;
    wallw = .25e2; wallh = wallw/2;
    Object wall0;
    genplane(&wall0, wallw, wallh, 0, 0);
    wall0.moveable = false;
    wall0.pos = {0,0,-wallw/2};
    Object wall1 = wall0;
    wall1.pos = {0,0,wallw/2};
    Object wall2;
    genplane(&wall2, wallw, wallh, 0, 3.14159265358979323846/2);
    wall2.moveable = false;
    wall2.pos = {wallw/2, 0, 0};
    Object wall3 = wall2;
    wall2.pos = {-wallw/2, 0, 0};
    // ground
    Object ground;
    genplane(&ground, 1e2, 1e2, 3.14159265358979323846/2,0);
    ground.moveable = false;
    ground.pos = {0,-.5,0};
    Object obj1;
    readfile("assets/objects/tcube.obj",&obj1);
    obj1.m = 1;
    obj1.pos={0,0,4};
    obj1.xanglev=0; obj1.yanglev=0;
    Object obj2;
    readfile("assets/objects/tcube.obj",&obj2);
    obj2.m = 1;
    obj2.pos={.x=0,.y=0,.z=0};
    obj2.xanglev=0;obj2.yanglev=-0;
    // collision test
    double speed = .5;
    double theta1 = fmod(rand(),2*3.14159265358979323846);
    double theta2 = fmod(rand(),2*3.14159265358979323846);
    obj1.v= {
        .x=cos(theta1)*speed,
        .y=0,
        .z=sin(theta1)*speed
    };
    obj2.v= {
        .x=cos(theta2)*speed,
        .y=0,
        .z=sin(theta2)*speed
    };
    obj1.v={0,0,-.25};
    obj2.v={0,0,.25};
    //obj1.v = {0,0,0};
    obj1.yanglev = 1;
    //obj1.pos={.x=0,.y=0,.z=0};
    obj1.v={0,0,0};obj2.v={0,0,0};

    // add objects
    objects.push_back(obj1);
    objects.push_back(obj2);
    //objects.push_back(ground);
    objects.push_back(wall0);
    objects.push_back(wall1);
    objects.push_back(wall2);
    objects.push_back(wall3);
    //addt();
    makenormals();
}

void start() {
    camerapos = {.x=0,.y=.5,.z=-1};
    init();
}

void handlemov(double deltatime) {
    if(keys[SDL_SCANCODE_SLASH]) {
        console=true;
    }
    if(keys[SDL_SCANCODE_W]) {
        camerapos.x+=cameraspeed*deltatime*sin(cangy);
        camerapos.z+=cameraspeed*deltatime*cos(cangy);
    }if(keys[SDL_SCANCODE_A]) {
        camerapos.x+=-cameraspeed*deltatime*cos(cangy);
        camerapos.z+=cameraspeed*deltatime*sin(cangy);
    }if(keys[SDL_SCANCODE_S]) {
        camerapos.x+=-cameraspeed*deltatime*sin(cangy);
        camerapos.z+=-cameraspeed*deltatime*cos(cangy);
    }if(keys[SDL_SCANCODE_D]) {
        camerapos.x+=cameraspeed*deltatime*cos(cangy);
        camerapos.z+=-cameraspeed*deltatime*sin(cangy);
    }if(keys[SDL_SCANCODE_SPACE]) {
        camerapos.y+=cameraspeed*deltatime;
    }else if(keys[SDL_SCANCODE_LCTRL]) {
        camerapos.y+=-cameraspeed*deltatime;
    }
    // reset scene
    if(keys[SDL_SCANCODE_R]) {
        init();
    }

    // object dragging
    if(keys[SDL_SCANCODE_C]) {
        Point3 relp = {.x=0, .y=0, .z=5};
        Point3 pf = relp;
        pf = rotate(pf, -cangx, 0); // reverse rotation transformation
        pf = rotate(pf, 0, -cangy);
        pf.x += camerapos.x;
        pf.y += camerapos.y;
        pf.z += camerapos.z;
        objects[0].pos = pf;
        objects[0].v = {0,0,0};
    }
}

string consoletext = "";

void handlekeys(SDL_Event event) {
    // console
    if(console && event.type==SDL_EVENT_TEXT_INPUT) {
        consoletext += event.text.text;
    }
    if(event.type == SDL_EVENT_KEY_UP && event.key.key==SDLK_TAB) {
        if(console) { // exit console
            SDL_StopTextInput(window);
            SDL_SetWindowRelativeMouseMode(window, true);
            consoletext = "";
            console = false;
        } else if(!console) { // open console
            console = true;
            SDL_StartTextInput(window);
            SDL_SetWindowRelativeMouseMode(window, false);
        }
    }
    // mouse camera control
    if(!console) {
        if(event.type == SDL_EVENT_MOUSE_MOTION) {
            float mf = 0.0008f;
            cangy+=event.motion.xrel*mf;
            cangx+=-event.motion.yrel*mf;
        }
        if(event.type == SDL_EVENT_MOUSE_WHEEL) { // speed control
            double mf = 10;
            if(cameraspeed+event.wheel.y*mf>1) {
                cameraspeed+=event.wheel.y*mf;
            }
        }
    }
}

void update(double deltatime) { //TODO: collision
    xangle+=xanglev*deltatime;
    yangle+=yanglev*deltatime;
    // update pos
    //camerav.y+=-9.8*deltatime; // simple gravity
    if(camerapos.y<0) { // simple ground
        //camerapos.y = 0;
        //camerav.y = 0;
    }

    // update objects
    for(int i = 0; i < objects.size(); i++) {
        // collide objects
        for(int j = 0; j < objects.size();j++) { // FIXME: check if other objs will collide with objects[i]
            Point3 predictposi = {
            objects[i].pos.x+objects[i].v.x*deltatime,
            objects[i].pos.y+objects[i].v.y*deltatime,
            objects[i].pos.z+objects[i].v.z*deltatime
            };
            Point3 predictposj = {
            objects[j].pos.x+objects[j].v.x*deltatime,
            objects[j].pos.y+objects[j].v.y*deltatime,
            objects[j].pos.z+objects[j].v.z*deltatime
            };
            if(j!=i) {
                // for every face
                for(int k = 0; k < objects[j].edges.size();k++) {

                }
                // collision detection
                // define t
                Point3 t = {.x=0,.y=0,.z=1};
                t = {
                    .x=predictposi.x-predictposj.x,
                    .y=predictposi.y-predictposj.y,
                    .z=predictposi.z-predictposj.z
                };
                double tlen = sqrt(t.x*t.x+t.y*t.y+t.z*t.z);
                t = {
                    .x=t.x/tlen,
                    .y=t.y/tlen,
                    .z=t.z/tlen
                };
                bool colliding = false;
                vector<double> projvertsi;
                for(int k = 0; k < objects[i].vertices.size(); k++) {
                    double prodct = (predictposi.x+objects[i].vertices[k].x)*t.x+(predictposi.y+objects[i].vertices[k].y)*t.y+(predictposi.y+objects[i].vertices[k].z)*t.z;
                    projvertsi.push_back(prodct);
                }
                int mini=0, maxi=0;
                for(int k = 0; k < projvertsi.size(); k++) {
                    if(projvertsi[k]<projvertsi[mini]) {
                        mini = k;
                    }
                    if(projvertsi[k]>projvertsi[maxi]) {
                        maxi = k;
                    }
                }
                vector<double> projvertsj;
                for(int k = 0; k < objects[j].vertices.size(); k++) {
                    double prodct = (predictposj.x+objects[j].vertices[k].x)*t.x+(predictposj.y+objects[j].vertices[k].y)*t.y+(predictposj.y+objects[j].vertices[k].z)*t.z;
                    projvertsj.push_back(prodct);
                }
                int minj=0, maxj=0;
                for(int k = 0; k < projvertsj.size(); k++) {
                    if(projvertsj[k]<projvertsj[minj]) {
                        minj = k;
                    }
                    if(projvertsj[k]>projvertsj[maxj]) {
                        maxj = k;
                    }
                }
                if(projvertsj[maxj]>projvertsi[maxi]) {
                    if(projvertsi[maxi]>projvertsj[minj]) {
                        colliding=false;
                    }
                } 
                else if(projvertsi[maxi]>projvertsj[maxj]) {
                    if(projvertsj[maxj]>projvertsi[mini]) {
                        colliding = false;
                    }
                }
                //cout<<"mini: "<<mini<<", maxi: "<<maxi<<"\n";
                // simple test (sphere) collision
                if(colliding) {
                    double v1i = objects[i].v.x*t.x+objects[i].v.y*t.y+objects[i].v.z*t.z;
                    double v2i = objects[j].v.x*t.x+objects[j].v.y*t.y+objects[j].v.z*t.z;
                    double m1 = objects[i].m; double m2 = objects[j].m;
                    double v2f = (m1*(2*v1i-v2i)+m2*v2i)/(m1+m2);
                    double v1f = v2i+v2f-v1i;
                    
                    if(objects[i].moveable && objects[j].moveable) {
                        objects[i].v = {
                            .x=objects[i].v.x-v1i*t.x+v1f*t.x,
                            .y=objects[i].v.y-v1i*t.y+v1f*t.y,
                            .z=objects[i].v.z-v1i*t.z+v1f*t.z
                        };
                        objects[j].v = {
                            .x=objects[j].v.x-v2i*t.x+v2f*t.x,
                            .y=objects[j].v.y-v2i*t.y+v2f*t.y,
                            .z=objects[j].v.z-v2i*t.z+v2f*t.z
                        };
                    } else if(!objects[i].moveable && objects[j].moveable) {
                        //v1f*=-1;
                        cout<<"wall sofuihsf\n";
                        objects[j].v = {
                            .x=objects[j].v.x-v2i*t.x+v1f*t.x,
                            .y=objects[j].v.y-v2i*t.y+v1f*t.y,
                            .z=objects[j].v.z-v2i*t.z+v1f*t.z
                        };
                    } else if(!objects[j].moveable && objects[i].moveable) {
                        //v2f*=-1;
                        cout<<"wall afpdodkfd\n";
                        objects[i].v = {
                            .x=objects[i].v.x-v1i*t.x+v2f*t.x,
                            .y=objects[i].v.y-v1i*t.y+v2f*t.y,
                            .z=objects[i].v.z-v1i*t.z+v2f*t.z
                        };
                    }
                    //cout<<"collision!";
                }
                // test bounding collision
                //if(!objects[j].moveable) {
                //    if(predictposi.z>wallw/2 || predictposi.z<-wallw/2) {
                //        objects[i].v.z*=-1;
                //        objects[i].pos.x+=objects[i].v.x;objects[i].pos.y+=objects[i].v.y;objects[i].pos.z+=objects[i].v.z;
                //        cout<<"z collision ";
                //    }
                //    if(predictposi.x>wallw/2 || predictposi.x<-wallw/2) {
                //        objects[i].v.x*=-1;
                //        objects[i].pos.x+=objects[i].v.x;objects[i].pos.y+=objects[i].v.y;objects[i].pos.z+=objects[i].v.z;
                //        cout<<"x collision ";
                //    }
                //}
            }
        }
        // move objects
        objects[i].pos.x+=objects[i].v.x;objects[i].pos.y+=objects[i].v.y;objects[i].pos.z+=objects[i].v.z;
        // rotate objects
        objects[i].xangle+=objects[i].xanglev*deltatime;
        objects[i].yangle+=objects[i].yanglev*deltatime;
    }

    // user control
    if(!console) {
        // camera movement
        handlemov(deltatime);
    } else {
        
    }
    camerapos.x+=camerav.x*deltatime;camerapos.y+=camerav.y*deltatime;camerapos.z+=camerav.z*deltatime;
}

void render(double deltatime) { // TODO: update to homogeneous coordinates
    SDL_SetRenderDrawColor(renderer, 0,0,0,255);
    SDL_RenderClear(renderer);

    double la = WIDTH/scale; double lb = HEIGHT/scale;
    f = la/(2*tan(FOV/2*(std::numbers::pi/180))); // define f from fov // TODO: do this only when width and height are updated
    double cosa = f/sqrt(f*f+la*la); double sina = la/sqrt(f*f+la*la);
    double cosb = f/sqrt(f*f+lb*lb); double sinb = lb/sqrt(f*f+lb*lb);
    Point3 planen[4];
    planen[0] = {
        .x=cosa,
        .y=0,
        .z=sina
    };
    planen[1] = {
        .x=-cosa,
        .y=0,
        .z=sina
    };
    planen[2] = {
        .x=0,
        .y=cosb,
        .z=sinb
    };
    planen[3] = {
        .x=0,
        .y=-cosb,
        .z=sinb
    };

    // render objects
    for(int n = 0; n < objects.size(); n++) { // for every object
        Object object = objects[n];
        for(int i = 0; i < object.edges.size(); i++) { // for every face
            vector<vector<Point3>> triangles;
            vector<Point3> newface;
            // translate from 2d vertex pointer array(face x vertex pointer) to 2d vector array of triangle vertices(triangle x vertex)
            for(int j = 0; j < object.edges[i].size(); j++) { // for vertex pointer
                Point3 p = object.vertices[object.edges[i][j]];
                // transform from geometry
                p = rotate(p, object.xangle, object.yangle);
                p.x+=object.pos.x-camerapos.x;p.y+=object.pos.y-camerapos.y;p.z+=object.pos.z-camerapos.z;
                p = rotate(p, cangx, cangy);
                newface.emplace_back(p);
            }
            triangles.emplace_back(newface);
            // clip face
            for(int j = 0; j < 4; j++) { // for every plane
                if(!triangles.empty() && !triangles[0].empty()) {
                    triangles = cliptriangle(triangles[0], planen[j]);
                }
            }
            // render face
            if(renderfaces) {
                for(int j = 0; j < triangles.size(); j++) { // for every clipped triangle
                    SDL_Vertex sdlvertices[triangles[j].size()];
                    // convert from Point3 to SDL_FPoint
                    for(int k = 0; k < triangles[j].size(); k++) { // for every clipped point
                        Point3 projp = project(triangles[j][k]);
                        sdlvertices[k].position = {.x = projp.x, .y= projp.y};
                        sdlvertices[k].color = {.r=255, .g=0, .b=0, .a=255};
                    }
                    SDL_RenderGeometry(renderer, nullptr, sdlvertices, triangles[j].size(), nullptr, 0);
                }
            }
            // render edges
            if(renderedges) {
                for(int j = 0; j < triangles.size(); j++) { // for every clipped triangle
                    SDL_FPoint points[triangles[j].size()+1];
                    // convert from Point3 to SDL_FPoint
                    for(int k = 0; k < triangles[j].size(); k++) { // for every clipped point
                        Point3 projp = project(triangles[j][k]);
                        points[k] = {.x = projp.x, .y= projp.y};
                    }
                    points[triangles[j].size()] = points[0];
                    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                    SDL_RenderLines(renderer, points, triangles[j].size()+1);
                }
            }
        }
        // DEBUG: renderplane normal 0
        int selp = 3;
        Point3 planenormaltoc = {
            .x=planen[selp].x-camerapos.x,
            .y=planen[selp].y-camerapos.y,
            .z=planen[selp].z-camerapos.z
        };
        planenormaltoc = rotate(planenormaltoc, cangx, cangy);
        Point3 projplanenormal = project(planenormaltoc);
        Point3 origintoc = {
            .x=-camerapos.x,
            .y=-camerapos.y,
            .z=-camerapos.z
        };
        origintoc = rotate(origintoc, cangx, cangy);
        Point3 projori = project(origintoc);
        //SDL_SetRenderDrawColor(renderer, 255, 0, 100, 255);
        //SDL_RenderLine(renderer, projori.x, projori.y, projplanenormal.x, projplanenormal.y);

        // drawv
        if(drawv) {
            for(int i = 0; i < object.vertices.size(); i++) {
                Point3 rotv = rotate(object.vertices[i], object.xangle, object.yangle);
                Point3 rv = {
                    .x = rotv.x+object.pos.x-camerapos.x,
                    .y = rotv.y+object.pos.y-camerapos.y,
                    .z = rotv.z+object.pos.z-camerapos.z
                };
                Point3 projp = project(rotate(rv, cangx, cangy));
                if(projp.z>0) {
                    SDL_FRect rect = {
                        .x= projp.x-dvsize/2/projp.z,
                        .y= projp.y-dvsize/2/projp.z,
                        .w=dvsize/projp.z,
                        .h=dvsize/projp.z
                    };
                    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
                    SDL_RenderFillRect(renderer, &rect);
                }
            }
        }
    }
    
    // fps
    SDL_SetRenderDrawColor(renderer,200,200,0,255);
    SDL_RenderDebugText(renderer,WIDTH/2,10,("FPS: "+to_string(1/deltatime)).c_str());

    // console
    if(console) {
        SDL_SetRenderDrawColor(renderer,255,0,255,255);
        SDL_RenderDebugText(renderer,WIDTH/2,HEIGHT-10,consoletext.c_str());
    }

    SDL_RenderPresent(renderer);
}

void mainloop(double deltatime) {
    update(deltatime);
    render(deltatime);
}