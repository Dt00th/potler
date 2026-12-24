#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <vector>
#include <math.h>
#include <random>
#include <array>
#include <ctime>
#include <numbers>
#include <chrono>
#include <algorithm>
#include "engine.h"
#include "math_utils.h"
#include "main.h"
#include "window.h"
#include "cold.h"
#include "terminal.h"
using namespace std;

// camera
vec3 viewn[4];
vec3 camerapos = {.x=0,.y=0,.z=-5};
double cameraspeed = 10;
vec3 camerav = {.x=0,.y=0,.z=0};
vec4 cameraorientation = {.x=0,.y=0,.z=0,.w=1};

void makenormals() {
    // objects
    for(int j = 0; j< objects.size();j++) {
        objects[j].normalv = {};
        for(int i = 0; i < objects[j].edges.size();i++) { // for face
            //normal
            vec3 p0 = objects[j].vertices[objects[j].edges[i][0]];
            vec3 p1 = objects[j].vertices[objects[j].edges[i][1]];
            vec3 p2 = objects[j].vertices[objects[j].edges[i][2]];
            double rx =(p1.y-p0.y)*(p2.z-p0.z)-(p1.z-p0.z)*(p2.y-p0.y);
            double ry =-(p1.x-p0.x)*(p2.z-p0.z)+(p1.z-p0.z)*(p2.x-p0.x);
            double rz =(p1.x-p0.x)*(p2.y-p0.y)-(p1.y-p0.y)*(p2.x-p0.x);
            double len = sqrt(rx*rx+ry*ry+rz*rz);
            vec3 normalv = {.x=rx/len, .y=ry/len, .z=rz/len};
            objects[j].normalv.push_back(normalv);
            //midd
            vec3 v0 = objects[j].vertices[objects[j].edges[i][0]];
            vec3 v1 = objects[j].vertices[objects[j].edges[i][1]];
            vec3 v2 = objects[j].vertices[objects[j].edges[i][2]];
            vec3 gmidd = {
                .x=(v0.x+v1.x+v2.x)/3,
                .y=(v0.y+v1.y+v2.y)/3,
                .z=(v0.z+v1.z+v2.z)/3
            };
            objects[j].midd.push_back(gmidd);
        }
        double boundingradius=0;
        for(int i = 0; i < objects[j].vertices.size(); i++) { // for vertices
            vec3 v = objects[j].vertices[i];
            double dtoc=sqrt(v.x*v.x+v.y*v.y+v.z*v.z);
            if(dtoc>boundingradius) {
                boundingradius=dtoc;
            }
        }
        objects[j].boundingradius = boundingradius;

        // inertia tensor
        double ms = objects[j].m*1*1/6;
        objects[j].invI0[0] = {.x = ms, .y = 0, .z = 0};
        objects[j].invI0[1] = {.x = 0, .y = ms, .z = 0};
        objects[j].invI0[2] = {.x = 0, .y = 0, .z = ms};
    }

    // terrain
    for(int n = 0; n < terrain.edges.size(); n++) {
        //normal
        vec3 p0 = terrain.vertices[terrain.edges[n][0]];
        vec3 p1 = terrain.vertices[terrain.edges[n][1]];
        vec3 p2 = terrain.vertices[terrain.edges[n][2]];
        double rx =(p1.y-p0.y)*(p2.z-p0.z)-(p1.z-p0.z)*(p2.y-p0.y);
        double ry =-(p1.x-p0.x)*(p2.z-p0.z)+(p1.z-p0.z)*(p2.x-p0.x);
        double rz =(p1.x-p0.x)*(p2.y-p0.y)-(p1.y-p0.y)*(p2.x-p0.x);
        double len = sqrt(rx*rx+ry*ry+rz*rz);
        vec3 normalv = {.x=rx/len, .y=ry/len, .z=rz/len};
        terrain.normalv.push_back(normalv);
        //midd
        vec3 v0 = terrain.vertices[terrain.edges[n][0]];
        vec3 v1 = terrain.vertices[terrain.edges[n][1]];
        vec3 v2 = terrain.vertices[terrain.edges[n][2]];
        vec3 gmidd = {
            .x=(v0.x+v1.x+v2.x)/3,
            .y=(v0.y+v1.y+v2.y)/3,
            .z=(v0.z+v1.z+v2.z)/3
        };
        terrain.midd.push_back(gmidd);
        //tboundingr
        double r = 0;
        for(int i = 0; i < terrain.edges[n].size(); i++) {
            vec3 delta = {
                .x = terrain.vertices[terrain.edges[n][i]].x-terrain.midd[n].x,
                .y = terrain.vertices[terrain.edges[n][i]].y-terrain.midd[n].y,
                .z = terrain.vertices[terrain.edges[n][i]].z-terrain.midd[n].z
            };
            double distance = sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z);
            if(distance>r) {
                r = distance;
            }
        }
        terrain.tboundingr.push_back(r);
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
    destobj->moveable=false;
}

void addt() {
    double tsize = 10;
    double ang = hpi;
    Object triangle = {
        .vertices={
            {.x=tsize*cos(ang),.y=tsize*sin(ang),.z=0},
            {.x=tsize*cos(ang+2*pi/3),.y=tsize*sin(ang+2*pi/3),.z=0},
            {.x=tsize*cos(ang+4*pi/3),.y=tsize*sin(ang+4*pi/3),.z=0},
        },
        .edges={
            {0,1,2}
        }
    };
    objects.push_back(triangle);
}

void addobj(string objname) {
    Object obj;
    readobj(objname, &obj, 1);
    objects.push_back(obj);
    makenormals();
}

void loaddefaultscene() {
    Object obj0;
    readobj("cube",&obj0, 1);
    obj0.pos = {0,0,-2};
    obj0.gravity = false;
    vec3 axis = {.x=0,.y=hpi,.z=0};
    //obj0.omega = rotate(axis, 0, 0);
    Object obj1;
    readobj("cube",&obj1, 1);
    obj1.pos = {0,0,2};
    obj1.gravity = false;
    
    obj0.pos = {0,0,0};
    //obj0.gravity = true;

    objects.push_back(obj0);
    //objects.push_back(obj1);
}

void loadrendertestscene() {
    Object obj;
    obj.pos = {0,0,0};
    obj.v = {0,0,0};
    readobj("cube", &obj, 1);
    objects.push_back(obj);
}

void loadcoltestscene() {
    // walls
    double wallw = .5e2; double wallh = .25e2;
    wallw = .25e2; wallh = wallw/2;
    Object wall0;
    genplane(&wall0, wallw, wallh, 0, 0);
    wall0.pos = {0,0,-wallw/2};
    Object wall1;
    genplane(&wall1, wallw, wallh, 0, pi);
    wall1.pos = {0,0,wallw/2};
    Object wall2;
    genplane(&wall2, wallw, wallh, 0, hpi);
    wall2.pos = {wallw/2, 0, 0};
    Object wall3;
    genplane(&wall3, wallw, wallh, 0, hpi+pi);
    wall3.pos = {-wallw/2, 0, 0};

    wall0.moveable = false; wall1.moveable = false; wall2.moveable = false; wall3.moveable = false;
    // ground
    Object ground;
    genplane(&ground, wallw, wallw, hpi,0);
    ground.moveable = false;
    ground.pos = {0,-wallh/2,0};

    // objects
    Object obj1;
    readobj("cube",&obj1, 1);
    obj1.m = 1;
    obj1.pos={.x=0,.y=0,.z=2};
    Object obj2;
    readobj("cube",&obj2, 1);
    obj2.m = 1;
    obj2.pos={.x=0,.y=0,.z=-2};

    double speed = 30;
    double shootangleamp = pi;
    double theta1 = -shootangleamp/2+fmod(rand(),shootangleamp)-hpi;
    double theta2 = -shootangleamp/2+fmod(rand(),shootangleamp)+hpi;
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
    speed = 5;
    //obj1.v={.x=0,.y=0,.z=-speed};
    //obj2.v={.x=0,.y=0,.z=speed};
    //obj1.v = {0,0,0};
    //obj1.yanglev = 1;
    //obj1.pos={.x=0,.y=0,.z=0};
    //obj1.v={0,0,0};obj2.v={0,0,0};
    //obj1.xangle=std::numbers::pi/3;

    // add objects
    objects.push_back(obj1);
    objects.push_back(obj2);
    objects.push_back(ground);
    objects.push_back(wall0);
    objects.push_back(wall1);
    objects.push_back(wall2);
    objects.push_back(wall3);
}

void updatescreen() {
    SDL_GetWindowSizeInPixels(window, &WIDTH, &HEIGHT);
    double la = WIDTH/2*scale; double lb = HEIGHT/2*scale;
    double tana = tan(FOV/2*((pi)/180));
    f = la/tana;
    double cosa = cos(FOV/2*((pi)/180)); double sina = sin(FOV/2*((pi)/180));
    double cosb = f/sqrt(f*f+lb*lb); double sinb = lb/sqrt(f*f+lb*lb);
    
    viewn[0] = {
        .x=cosa,
        .y=0,
        .z=sina
    };
    viewn[1] = {
        .x=-cosa,
        .y=0,
        .z=sina
    };
    viewn[2] = {
        .x=0,
        .y=cosb,
        .z=sinb
    };
    viewn[3] = {
        .x=0,
        .y=-cosb,
        .z=sinb
    };
}

void genpit(double width, double height, double hv, double wres, double hres) {
    Mesh mesh;
    mesh.pos = {.x=0, .y=-5, .z=0};
    vec3 axis = {.x = 0, .y = 0, .z=0};
    mesh.orientation = rotateq(mesh.orientation, axis, 1);
    // vertices
    for(int n = 0; n < hres; n++) {
        double z = (n+.5)*height/hres-height/2;
        for(int i = 0; i < wres; i++) {
            double x = (i+.5)*width/wres-width/2;
            int scf = 1e4;
            double r = (z)*(z)+(x)*(x);
            double ampl = r*hv/2e3;
            double y = ampl+fmod(rand(), hv*scf)/scf-hv/2;
            vec3 p = {.x = x, .y = y, .z = z};
            mesh.vertices.push_back(p);
        }
    }
    // edges
    for(int n = 0; n < wres-1; n++) {
        for(int i = 0; i < hres-1; i++) {
            vector<int> edge;
            edge = {(n+1)+hres*i, n+hres*i, ((n+1)+hres*(i+1))};
            mesh.edges.push_back(edge);
            vector<int> edge2;
            edge2 = {(n+1)+hres*(i+1), n+hres*i, n+hres*(i+1)};
            mesh.edges.push_back(edge2);
        }
    }
    terrain = mesh;
}

void genvalley(double width, double height, double hv, double wres, double hres) {
    Mesh mesh;
    mesh.pos = {.x=0, .y=-5, .z=0};
    vec3 axis = {.x = 0, .y = 0, .z=0};
    mesh.orientation = rotateq(mesh.orientation, axis, 1);
    // vertices
    for(int n = 0; n < hres; n++) {
        double z = n*height/hres-height/2;
        for(int i = 0; i < wres; i++) {
            double x = i*width/wres-width/2;
            int scf = 1e4;
            double ampl = abs((n-hres/2)*(i-wres/2))/5*hv;
            double y = ampl+fmod(rand(), hv*scf)/scf-hv/2;
            vec3 p = {.x = x, .y = y, .z = z};
            mesh.vertices.push_back(p);
        }
    }
    // edges
    for(int n = 0; n < wres-1; n++) {
        for(int i = 0; i < hres-1; i++) {
            vector<int> edge;
            edge = {(n+1)+hres*i, n+hres*i, ((n+1)+hres*(i+1))};
            mesh.edges.push_back(edge);
            vector<int> edge2;
            edge2 = {(n+1)+hres*(i+1), n+hres*i, n+hres*(i+1)};
            mesh.edges.push_back(edge2);
        }
    }
    terrain = mesh;
}

void genterrain(double width, double height, double hv, double wres, double hres) { // 60, 60, 2, 10, 10
    Mesh mesh;
    mesh.pos = {.x=0, .y=-5, .z=0};
    vec3 axis = {.x = 0, .y = 0, .z=0};
    mesh.orientation = rotateq(mesh.orientation, axis, 1);
    // vertices
    for(int n = 0; n < hres; n++) {
        double z = n*height/hres-height/2;
        for(int i = 0; i < wres; i++) {
            double x = i*width/wres-width/2;
            int scf = 1e4;
            double y = fmod(rand(), hv*scf)/scf-hv/2;
            vec3 p = {.x = x, .y = y, .z = z};
            mesh.vertices.push_back(p);
        }
    }
    // edges
    for(int n = 0; n < wres-1; n++) {
        for(int i = 0; i < hres-1; i++) {
            vector<int> edge;
            edge = {(n+1)+hres*i, n+hres*i, ((n+1)+hres*(i+1))};
            mesh.edges.push_back(edge);
            vector<int> edge2;
            edge2 = {(n+1)+hres*(i+1), n+hres*i, n+hres*(i+1)};
            mesh.edges.push_back(edge2);
        }
    }
    terrain = mesh;
}

// prepare terrain
void loadterrain() {
    terrain = {};
    genpit(120, 120, 35, 10, 10);
    makenormals();
}
// prepare scene
void loadscene() {
    objects = {};
    loaddefaultscene();
    //loadcoltestscene();
    //loadrendertestscene();

    makenormals();
}
// prepare world
void loadworld() {
    loadterrain();
    loadscene();
}

void start() {
    updatescreen();
    camerapos = {.x=0,.y=0,.z=-3};
    cameraorientation = {.x = 0, .y = 0, .z = 0, .w = 1};
    loadworld();
}

vec3 lastgrabpos;
vec4 lastgraborient;
int grabobjind = -1;
void handlemov(double deltatime) {
    if(terminal) { // terminal is open
        
    } else if(!terminal) { // terminal is closed
        // terminal
        if(keys[SDL_SCANCODE_SLASH]) { // open terminal
            terminalmode(true, window, renderer);
        }
        // movement
        if(keys[SDL_SCANCODE_W]) {
            vec3 dir = {.x = 0, .y = 0, .z = 1};
            dir = rotatepinvq(dir, cameraorientation);
            double dirlen = sqrt(dir.x*dir.x+dir.z*dir.z);
            dir.y=0; dir.x*=cameraspeed/dirlen; dir.z*=cameraspeed/dirlen;
            camerapos.x+=dir.x*deltatime; camerapos.y+=dir.y*deltatime; camerapos.z+=dir.z*deltatime;
        }if(keys[SDL_SCANCODE_A]) {
            vec3 dir = {.x = -1, .y = 0, .z = 0};
            dir = rotatepinvq(dir, cameraorientation);
            double dirlen = sqrt(dir.x*dir.x+dir.z*dir.z);
            dir.y=0; dir.x*=cameraspeed/dirlen; dir.z*=cameraspeed/dirlen;
            camerapos.x+=dir.x*deltatime; camerapos.y+=dir.y*deltatime; camerapos.z+=dir.z*deltatime;
        }if(keys[SDL_SCANCODE_S]) {
            vec3 dir = {.x = 0, .y = 0, .z = -1};
            dir = rotatepinvq(dir, cameraorientation);
            double dirlen = sqrt(dir.x*dir.x+dir.z*dir.z);
            dir.y=0; dir.x*=cameraspeed/dirlen; dir.z*=cameraspeed/dirlen;
            camerapos.x+=dir.x*deltatime; camerapos.y+=dir.y*deltatime; camerapos.z+=dir.z*deltatime;
        }if(keys[SDL_SCANCODE_D]) {
            vec3 dir = {.x = 1, .y = 0, .z = 0};
            dir = rotatepinvq(dir, cameraorientation);
            double dirlen = sqrt(dir.x*dir.x+dir.z*dir.z);
            dir.y=0; dir.x*=cameraspeed/dirlen; dir.z*=cameraspeed/dirlen;
            camerapos.x+=dir.x*deltatime; camerapos.y+=dir.y*deltatime; camerapos.z+=dir.z*deltatime;
        }if(keys[SDL_SCANCODE_SPACE]) {
            vec3 dir = {.x = 0, .y = cameraspeed, .z = 0};
            camerapos.x+=dir.x*deltatime; camerapos.y+=dir.y*deltatime; camerapos.z+=dir.z*deltatime;
        }else if(keys[SDL_SCANCODE_LCTRL]) {
            vec3 dir = {.x = 0, .y = -cameraspeed, .z = 0};
            camerapos.x+=dir.x*deltatime; camerapos.y+=dir.y*deltatime; camerapos.z+=dir.z*deltatime;
        }
        // add object to scene
        if(keys[SDL_SCANCODE_0]) {
            //submitcommand("spawn cube 1 ~", camerapos);
        }
        // reset scene
        if(keys[SDL_SCANCODE_R]) {
            loadworld();
        }
        // object dragging
        if((mouse&SDL_BUTTON_LMASK)&&grabobjind>=0) {
            if(keys[SDL_SCANCODE_E]) {
                objects[grabobjind].orientation = invq(cameraorientation); // unit
                vec4 invlgo = invq(lastgraborient); // unit
                vec4 deltaq = multq(objects[grabobjind].orientation, invlgo);
                double deltaqlen = sqrt(deltaq.w*deltaq.w+deltaq.x*deltaq.x+deltaq.y*deltaq.y+deltaq.z*deltaq.z);
                deltaq.w/=deltaqlen; deltaq.x/=deltaqlen; deltaq.y/=deltaqlen; deltaq.z/=deltaqlen;
                double roundw = clamp<double>(deltaq.w, -1, 1);
                double angle = (acos(roundw))*2;
                double omegalen = angle/deltatime;
                
                if(sin(angle)==0) {
                    objects[grabobjind].omega = {
                        .x = 0,
                        .y = 0,
                        .z = 0
                    };
                } else {
                    objects[grabobjind].omega = {
                        .x = omegalen*deltaq.x/sin(angle/2),
                        .y = omegalen*deltaq.y/sin(angle/2),
                        .z = omegalen*deltaq.z/sin(angle/2)
                    };
                }
                cout<<"omega.x: "<<objects[grabobjind].omega.x<<", omega.y: "<<objects[grabobjind].omega.y<<", omega.z: "<<objects[grabobjind].omega.z<<";\n";
                lastgraborient = objects[grabobjind].orientation;
            }
            vec3 relp = {.x=0, .y=0, .z=5};
            vec3 pf = relp;
            pf = rotatepinvq(pf, cameraorientation);
            pf.x += camerapos.x;
            pf.y += camerapos.y;
            pf.z += camerapos.z;
            double grabf = (1e0);
            objects[grabobjind].v = {
                .x=(pf.x-lastgrabpos.x)/deltatime*grabf,
                .y=(pf.y-lastgrabpos.y)/deltatime*grabf,
                .z=(pf.z-lastgrabpos.z)/deltatime*grabf
            };
            objects[grabobjind].pos = pf;
            lastgrabpos = pf;
        }
    }
}

float mf = 0.0012f;
double wmf = .1;
void handlekeys(SDL_Event event) {
    // quit
    if(SDL_GetKeyboardState(NULL)[SDL_SCANCODE_Q]==true&&paused) {
        running = false;
    }
    // terminal
    if(terminal) { // terminal opened
        if(event.type==SDL_EVENT_TEXT_INPUT) { // handle text input
            // write to terminal
            if(terminaltext.size()>0) {
                terminaltext.insert(terminaltext.size()-terminalpos, event.text.text);
            } else {
                terminaltext+=event.text.text;
            }
            blinkterminal = true;
            blinkingtimerterminal = 0;
        }
        if(event.type==SDL_EVENT_KEY_UP && event.key.key==SDLK_RETURN) { // submit terminaltext
            if(terminaltext.size()>0) {
                //cout<<terminaltext;
                submitcommand(terminaltext, true, camerapos);
                makenormals();
                terminaltext = "";
            }
        }
        // handle terminal erasing
        if(event.type==SDL_EVENT_KEY_UP && event.key.key==SDLK_BACKSPACE && !keys[SDL_SCANCODE_LCTRL]) { // erase terminaltext
            if(terminaltext.size()-terminalpos>=1) {
                terminaltext.erase(terminaltext.size()-1-terminalpos, 1);
            }
        }
        if(event.type==SDL_EVENT_KEY_UP && event.key.key==SDLK_BACKSPACE && keys[SDL_SCANCODE_LCTRL]) { // erase by word terminaltext
            while(terminaltext.size()-terminalpos>=1) {
                if(terminaltext[terminaltext.size()-1-terminalpos]==' ') {
                    terminaltext.erase(terminaltext.size()-1-terminalpos, 1);
                    break;
                }
                terminaltext.erase(terminaltext.size()-1-terminalpos, 1);
            }
        }
        // handle terminal navigation
        if(event.type==SDL_EVENT_KEY_UP && event.key.key==SDLK_UP) { // history scroll up
            if(tinputhistory.size()>0&&historyindex<tinputhistory.size()) {
                if(historyindex==0) {
                    terminaltext = tinputhistory[tinputhistory.size()-1];
                    historyindex++;
                } else {
                    historyindex++;
                    terminaltext = tinputhistory[tinputhistory.size()-historyindex];
                }
            } else if(tinputhistory.size()>0) {
                // do nothing
            }
        }
        if(event.type==SDL_EVENT_KEY_UP && event.key.key==SDLK_DOWN) { // history scroll down
            if(tinputhistory.size()>0&&historyindex>1) {
                historyindex--;
                terminaltext = tinputhistory[tinputhistory.size()-historyindex];
            } else if(historyindex==1) {
                historyindex=0;
                terminaltext="";
            }
        }
        if(event.type==SDL_EVENT_KEY_UP && event.key.key==SDLK_RIGHT) { // strafe right
            if(keys[SDL_SCANCODE_LCTRL]) {
                while(terminalpos>0) {
                    terminalpos--;
                    if(terminaltext[terminaltext.size()-1-terminalpos]==' ') {
                        break;
                    }
                }
                blinkterminal = true;
                blinkingtimerterminal = 0;
            } else {
                if(terminalpos>0) {
                    terminalpos--;
                }
                blinkterminal = true;
                blinkingtimerterminal = 0;
            }
        }
        if(event.type==SDL_EVENT_KEY_UP && event.key.key==SDLK_LEFT) { // strafe left
            if(keys[SDL_SCANCODE_LCTRL]) {
                while(terminaltext.size()-terminalpos>0) {
                    terminalpos++;
                    if(terminaltext.size()-terminalpos<1) {
                        break;
                    }
                    if(terminaltext[terminaltext.size()-1-terminalpos]==' ') {
                        break;
                    }
                }
                blinkterminal = true;
                blinkingtimerterminal = 0;
            } else {
                if(terminaltext.size()-terminalpos>0) {
                    terminalpos++;
                }
                blinkterminal = true;
                blinkingtimerterminal = 0;
            }
        }

        // fill
        if(event.type==SDL_EVENT_KEY_UP && event.key.key==SDLK_TAB) {
            if(getterminaltooltip(terminaltext).size()==1) {
                terminaltext = getterminaltooltip(terminaltext)[0];
            }
        }

        if(event.type==SDL_EVENT_KEY_UP&&event.key.key==SDLK_ESCAPE) { // close terminal
            terminalmode(false, window, renderer);
        }
    } else if(!terminal) { // terminal closed
        // object grabbing
        if(!paused && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
            if(grabobjind==-1) {
                double stepd = .3;
                double grabrange = 60;
                double grabres = grabrange/stepd;
                for(int n = 0; n < grabres; n++) {
                    double cz = n/grabres*grabrange;

                    vec3 cp = {.x = 0, .y = 0, .z = cz};
                    vec3 wp = rotatepinvq(cp, cameraorientation);
                    wp.x+=camerapos.x; wp.y+=camerapos.y; wp.z=camerapos.z;
                    vector<vec3> points;
                    points.push_back(wp);
                    vec3 axis = rotatepquat(cp, cameraorientation);

                    bool caught = true;
                    for(int i = 0; i < objects.size(); i++) {
                        vector<vec3> predictpoints;
                        for(int j = 0; j < objects[i].vertices.size(); j++) {
                            vec3 p = {
                                .x = objects[i].pos.x+objects[i].vertices[j].x,
                                .y = objects[i].pos.y+objects[i].vertices[j].y,
                                .z = objects[i].pos.z+objects[i].vertices[j].z
                            };
                            predictpoints.push_back(p);
                        }
                        bool sataxis = satcheck(points, predictpoints, axis);
                        double distance = 1e6;
                        double axisd = abs(getdsatcheck(points, predictpoints, axis));
                        //if(sataxis) {
                        //    caught = false;
                        //} else {
                        //    cout<<axisd<<", ";
                        //    if(distance>=axisd) {
                        //        distance = axisd;
                        //        grabobjind = i;
                        //    }
                        //}
                        for(int j = 0; j < objects[i].edges.size(); j++) {
                            vec3 rnorm = rotatepquat(objects[i].normalv[j], objects[i].orientation);
                            bool sat = satcheck(points, predictpoints, rnorm);
                            if(sat) {
                                caught = false;
                            } else {
                                double d = abs(getdsatcheck(points, predictpoints, rnorm));
                                if(distance>=d) {
                                    distance = d;
                                    grabobjind = i;
                                }
                            }
                        }
                    }
                    if(caught) {
                        lastgrabpos = objects[grabobjind].pos;
                        lastgraborient = objects[grabobjind].orientation;
                        break;
                    }
                }
            } else {
            }
        } else if(event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_LEFT) {
            grabobjind = -1;
        }
        // mouse camera control
        if(event.type == SDL_EVENT_MOUSE_MOTION) { // camera orientation control
            vec3 upaxis = {.x = 0, .y = 1, .z = 0};
            vec3 faxis = {.x = 0, .y = 0, .z = 1};
            vec3 pitchaxis = {.x = 1, .y = 0, .z = 0};

            vec3 wyawaxis = {.x=0, .y=-event.motion.xrel*mf, .z=0};
            cameraorientation = rotateq(cameraorientation, wyawaxis, 1);
            pitchaxis = rotatepinvq(pitchaxis, cameraorientation);
            double projftou = pitchaxis.x*upaxis.x+pitchaxis.y*upaxis.y+pitchaxis.z*upaxis.z;
            vec3 rfwaxis = {
                .x = pitchaxis.x - upaxis.x*projftou,
                .y = pitchaxis.y - upaxis.y*projftou,
                .z = pitchaxis.z - upaxis.z*projftou
            };
            double rfwaxislen = sqrt(rfwaxis.x*rfwaxis.x+rfwaxis.y*rfwaxis.y+rfwaxis.z*rfwaxis.z);
            rfwaxis.x/=rfwaxislen; rfwaxis.y/=rfwaxislen; rfwaxis.z/=rfwaxislen;
            vec3 wpitchaxis = {
                .x = -event.motion.yrel*mf*rfwaxis.x,
                .y = -event.motion.yrel*mf*rfwaxis.y,
                .z = -event.motion.yrel*mf*rfwaxis.z
            };
            
            cameraorientation = rotateq(cameraorientation, wpitchaxis, 1);
        }
        if(event.type == SDL_EVENT_MOUSE_WHEEL) { // camera speed control
            if(cameraspeed*(1+event.wheel.y*wmf)>1) {
                cameraspeed*=(1+event.wheel.y*wmf);
            }
        }
    }
}

double heatloss = .6; //.6
double airfricction = 1;
void update(double deltatime) {
    // gravity
    //objects[0].v.y+=-9.8*deltatime;

    // update objects
    for(int n = 0; n < objects.size(); n++) {
        if(objects[n].moveable) {
            if(objects[n].gravity) {
                objects[n].v.y+=-9.8*deltatime;
            }
            objects[n].omega.x*=airfricction; objects[n].omega.y*=airfricction; objects[n].omega.z*=airfricction;
        }
    }
    // collide objects
    for(int n = 0; n < objects.size(); n++) { // for every obj
        // TODO: collision resolution with angular momentum; energy loss
        // predict verticesn
        vector<vec3> predictverticesn; // in world coordinates
        vec3 predictposn = {
            .x=objects[n].pos.x+objects[n].v.x*deltatime,
            .y=objects[n].pos.y+objects[n].v.y*deltatime,
            .z=objects[n].pos.z+objects[n].v.z*deltatime
        };
        for(int i = 0; i < objects[n].vertices.size(); i++) {
            vec4 predictorientation = rotateq(objects[n].orientation, objects[n].omega, 1);
            vec3 rv = rotatepquat(objects[n].vertices[i], predictorientation);
            vec3 wv = {
                .x=predictposn.x+rv.x,
                .y=predictposn.y+rv.y,
                .z=predictposn.z+rv.z
            };
            predictverticesn.push_back(wv);
        }
        for(int i = 0; i < objects.size(); i++) { // obj to collide with
            if(i!=n) {
                // predict verticesi
                vector<vec3> predictverticesi; // in world coordinates
                vec3 predictposi = {
                    .x=objects[i].pos.x+objects[i].v.x*deltatime,
                    .y=objects[i].pos.y+objects[i].v.y*deltatime,
                    .z=objects[i].pos.z+objects[i].v.z*deltatime
                };
                bool bcheck = checkboundingobjects(predictposn, predictposi, objects[n].boundingradius, objects[i].boundingradius);
                if(bcheck) {
                    // predictposi
                    for(int j = 0; j < objects[i].vertices.size(); j++) {
                        vec4 predictorientation = rotateq(objects[i].orientation, objects[i].omega, 1);
                        vec3 rv = rotatepquat(objects[i].vertices[j], predictorientation);
                        vec3 wv = {
                            .x=predictposi.x+rv.x,
                            .y=predictposi.y+rv.y,
                            .z=predictposi.z+rv.z
                        };
                        predictverticesi.push_back(wv);
                    }
                    bool collision = true;
                    bool sat;
                    // collision detection
                    double distance=1e6; // object distance in axis
                    vec3 rrn; // axis of collision (impacted face normal)
                    int ln=0;
                    int li=0;
                    for(int j = 0; j < objects[n].edges.size(); j++) { // for each face normal of n
                        vec4 predictorientation = rotateq(objects[n].orientation, objects[n].omega, deltatime);
                        vec3 rn = rotatepquat(objects[n].normalv[j], predictorientation);
                        sat = satcheck(predictverticesn, predictverticesi, rn);
                        if(sat) {
                            collision = false;
                        } else {
                            double d = abs(getdsatcheck(predictverticesn, predictverticesi, rn));
                            if(distance>d) {
                                rrn = rn;
                                distance = d;
                                ln = j;
                            }
                        }
                        // for each face edge of obj[n] // FIXME: edge-cross-product collison detection
                        //Point3 v0n = rotate(objects[n].vertices[objects[n].edges[j][0]], objects[n].xangle, objects[n].yangle);
                        //Point3 v1n = rotate(objects[n].vertices[objects[n].edges[j][1]], objects[n].xangle, objects[n].yangle);
                        //Point3 edgen = {
                        //    .x=v1n.x-v0n.x,
                        //    .y=v1n.y-v0n.y,
                        //    .z=v1n.z-v0n.z
                        //};
                        //for(int k = 0; k < objects[i].edges.size(); k++) {
                        //    Point3 v0i = rotate(objects[i].vertices[objects[i].edges[k][0]], objects[i].xangle, objects[i].yangle);
                        //    Point3 v1i = rotate(objects[i].vertices[objects[i].edges[k][1]], objects[i].xangle, objects[i].yangle);
                        //    Point3 edgei = {
                        //        .x=v1i.x-v0i.x,
                        //        .y=v1i.y-v0i.y,
                        //        .z=v1i.z-v0i.z
                        //    };
                        //    Point3 crossprod = {
                        //        .x = (edgen.y*edgei.z-edgen.z*edgei.y),
                        //        .y = -(edgen.x*edgei.z-edgen.z*edgei.x),
                        //        .z = (edgen.x*edgei.y-edgen.y*edgei.x)
                        //    };
                        //    //cout<<"\n";
                        //    double crossprodlen = sqrt(crossprod.x*crossprod.x+crossprod.y*crossprod.y+crossprod.z*crossprod.z);
                        //    if(crossprodlen>(1e-06)) {
                        //        crossprod.x/=crossprodlen;crossprod.y/=crossprodlen;crossprod.z/=crossprodlen;
                        //        sat = satcheck(objects[n], objects[i], crossprod);
                        //    } else {
                        //        sat = true;
                        //    }
                        //    if(sat) { // sat is finding sats where there arent
                        //        //collision = false;
                        //        satn++;
                        //    }
                        //}
                    }
                    for(int j = 0; j < objects[i].edges.size();j++) { // for each face normal of i
                        vec4 predictorientation = rotateq(objects[i].orientation, objects[i].omega, deltatime);
                        vec3 rn = rotatepquat(objects[i].normalv[j], predictorientation);
                        sat = satcheck(predictverticesi, predictverticesn, rn);
                        if(sat) {
                            collision = false;
                        } else {
                            double d = abs(getdsatcheck(predictverticesn, predictverticesi, rn));
                            if(distance>d) {
                                rrn = rn;
                                distance = d;
                                li = j;
                            }
                        }
                    }
                    //rrn = {
                    //    .x=objects[n].pos.x-objects[i].pos.x,
                    //    .y=objects[n].pos.y-objects[i].pos.y,
                    //    .z=objects[n].pos.z-objects[i].pos.z
                    //};
                    double rrnlen = sqrt(rrn.x*rrn.x+rrn.y*rrn.y+rrn.z*rrn.z);
                    rrn.x/=rrnlen;rrn.y/=rrnlen;rrn.z/=rrnlen;
                    // collision resolution
                    if(collisionenabled) {
                        //cout<<"collision ";
                        if(collision) {
                            if(objects[n].moveable && objects[i].moveable) {
                                //cout<<"object collison ";
                                double vii = objects[i].v.x*rrn.x+objects[i].v.y*rrn.y+objects[i].v.z*rrn.z;
                                double vni = objects[n].v.x*rrn.x+objects[n].v.y*rrn.y+objects[n].v.z*rrn.z;
                                double vif = (objects[n].m*(2*vni-vii)+objects[i].m*vii)/(objects[n].m+objects[i].m);
                                double vnf = vii+vif-vni;
                                objects[i].v = {
                                    .x=objects[i].v.x-rrn.x*vii+rrn.x*vif,
                                    .y=objects[i].v.y-rrn.y*vii+rrn.y*vif,
                                    .z=objects[i].v.z-rrn.z*vii+rrn.z*vif
                                };
                                objects[n].v = {
                                    .x=objects[n].v.x-rrn.x*vni+rrn.x*vnf,
                                    .y=objects[n].v.y-rrn.y*vni+rrn.y*vnf,
                                    .z=objects[n].v.z-rrn.z*vni+rrn.z*vnf
                                };
                                //objects[n].omega.x*=1.5; objects[n].omega.y*=1.5; objects[n].omega.z*=1.5;
                                //objects[i].omega.x*=1.5; objects[i].omega.y*=1.5; objects[i].omega.z*=1.5;
                            } else if(!objects[n].moveable && objects[i].moveable) {
                                //cout<<"wall collision ";
                                double vii = objects[i].v.x*rrn.x+objects[i].v.y*rrn.y+objects[i].v.z*rrn.z;
                                double vni = objects[n].v.x*rrn.x+objects[n].v.y*rrn.y+objects[n].v.z*rrn.z;
                                double vif = heatloss*(vni-vii);
                                double vnf = vni;
                                objects[i].v = {
                                    .x=objects[i].v.x-rrn.x*vii+rrn.x*vif,
                                    .y=objects[i].v.y-rrn.y*vii+rrn.y*vif,
                                    .z=objects[i].v.z-rrn.z*vii+rrn.z*vif
                                };
                                //objects[n].v = {
                                //    .x=objects[n].v.x-rrn.x*vni+rrn.x*vnf,
                                //    .y=objects[n].v.y-rrn.y*vni+rrn.y*vnf,
                                //    .z=objects[n].v.z-rrn.z*vni+rrn.z*vnf
                                //};
                            } else if(objects[n].moveable && !objects[i].moveable) {
                                //cout<<"wall collision ";
                                double vii = objects[i].v.x*rrn.x+objects[i].v.y*rrn.y+objects[i].v.z*rrn.z;
                                double vni = objects[n].v.x*rrn.x+objects[n].v.y*rrn.y+objects[n].v.z*rrn.z;
                                double vnf = heatloss*(vii-vni);
                                double vif = vii;
                                //objects[i].v = {
                                //    .x=objects[i].v.x-rrn.x*vii+rrn.x*vif,
                                //    .y=objects[i].v.y-rrn.y*vii+rrn.y*vif,
                                //    .z=objects[i].v.z-rrn.z*vii+rrn.z*vif
                                //};
                                objects[n].v = {
                                    .x=objects[n].v.x-rrn.x*vni+rrn.x*vnf,
                                    .y=objects[n].v.y-rrn.y*vni+rrn.y*vnf,
                                    .z=objects[n].v.z-rrn.z*vni+rrn.z*vnf
                                };
                            } else if(!objects[n].moveable && !objects[i].moveable) {
                                // do nothing
                            }
                        }
                    } else if(!collisionenabled && collision && (objects[n].moveable&&objects[i].moveable)) {
                        cout<<"collision ";
                    }
                }
            }
        }
        // collide with terrain
        for(int i = 0; i < terrain.edges.size(); i++) { // for each terrain face
            vec3 wmidd = {
                .x = terrain.midd[i].x+terrain.pos.x,
                .y = terrain.midd[i].y+terrain.pos.y,
                .z = terrain.midd[i].z+terrain.pos.z
            };
            vector<vec3> terrainface;
            for(int j = 0; j < terrain.edges[i].size(); j++) {
                vec3 wp = {
                    .x = terrain.vertices[terrain.edges[i][j]].x+terrain.pos.x,
                    .y = terrain.vertices[terrain.edges[i][j]].y+terrain.pos.y,
                    .z = terrain.vertices[terrain.edges[i][j]].z+terrain.pos.z
                };
                terrainface.emplace_back(wp);
            }
            bool bcheck = checkboundingobjects(predictposn, wmidd, objects[n].boundingradius, terrain.tboundingr[i]);
            if(bcheck) {
                bool collision = true;
                bool sat;
                // collision detection
                double distance=1e6; // object distance in axis
                vec3 rrn; // axis of collision (impacted face normal)
                for(int j = 0; j < objects[n].edges.size(); j++) { // for each face normal of the object
                    vec4 predictorientation = rotateq(objects[n].orientation, objects[n].omega, deltatime);
                    vec3 rn = rotatepquat(objects[n].normalv[j], predictorientation);
                    sat = satcheck(predictverticesn, terrainface, rn);
                    if(sat) {
                        collision = false;
                    } else {
                        double d = abs(getdsatcheck(predictverticesn, terrainface, rn));
                        if(distance>d) {
                            rrn = rn;
                            distance = d;
                        }
                    }
                }
                vec3 rn = rotatepquat(terrain.normalv[i], terrain.orientation);
                sat = satcheck(terrainface, predictverticesn, rn);
                if(sat) {
                    collision = false;
                } else {
                    double d = abs(getdsatcheck(predictverticesn, terrainface, rn));
                    if(distance>d) {
                        rrn = rn;
                        distance = d;
                    }
                }
                //rrn = {
                //    .x=wmidd.x-objects[n].pos.x,
                //    .y=wmidd.y-objects[n].pos.y,
                //    .z=wmidd.z-objects[n].pos.z
                //};
                double rrnlen = sqrt(rrn.x*rrn.x+rrn.y*rrn.y+rrn.z*rrn.z);
                rrn.x/=rrnlen;rrn.y/=rrnlen;rrn.z/=rrnlen;
                // collision resolution
                if(collisionenabled&&collision) {
                    if(objects[n].moveable) {
                        //cout<<"wall collision ";
                        double vii = 0*rrn.x+0*rrn.y+0*rrn.z;
                        double vni = objects[n].v.x*rrn.x+objects[n].v.y*rrn.y+objects[n].v.z*rrn.z;
                        double vnf = heatloss*(vii-vni);
                        double vif = vii;
                        //objects[i].v = {
                        //    .x=objects[i].v.x-rrn.x*vii+rrn.x*vif,
                        //    .y=objects[i].v.y-rrn.y*vii+rrn.y*vif,
                        //    .z=objects[i].v.z-rrn.z*vii+rrn.z*vif
                        //};
                        objects[n].v = {
                            .x=objects[n].v.x-rrn.x*vni+rrn.x*vnf,
                            .y=objects[n].v.y-rrn.y*vni+rrn.y*vnf,
                            .z=objects[n].v.z-rrn.z*vni+rrn.z*vnf
                        };
                    }
                } else if(!collisionenabled && collision) {
                    cout<<"terrain collision ";
                }
            }
        }

        // move objects
        objects[n].pos.x+=objects[n].v.x*deltatime;objects[n].pos.y+=objects[n].v.y*deltatime;objects[n].pos.z+=objects[n].v.z*deltatime;
        // rotate objects quaternions
        objects[n].orientation = rotateq(objects[n].orientation, objects[n].omega, deltatime);
    }

    camerapos.x+=camerav.x*deltatime;camerapos.y+=camerav.y*deltatime;camerapos.z+=camerav.z*deltatime;
}

// TODO: implement depth shader; update to homogeneous coordinates(late)
void render(double deltatime) {
    SDL_SetRenderDrawColor(renderer, 0,0,0,255);
    SDL_RenderClear(renderer);
    
    vector<SDLTriangle> finalsdltriangles;
    for(int n = 0; n < terrain.edges.size(); n++) { // for terrain mesh
        // boundingr clipping
        bool clipped = false;
        vec3 rmidd = rotatepquat(terrain.midd[n], terrain.orientation);
        rmidd = {
            .x=terrain.pos.x+rmidd.x-camerapos.x,
            .y=terrain.pos.y+rmidd.y-camerapos.y,
            .z=terrain.pos.z+rmidd.z-camerapos.z
        };
        rmidd = rotatepquat(rmidd, cameraorientation);
        for(int i = 0; i < 4; i++) {
            double d = signedd(rmidd, viewn[i]);
            if(d+terrain.tboundingr[n]<0) {
                clipped = true;
                break;
            }
        }
        if(!clipped) {
            // back-face-culling
            vec3 rnorm = rotatepquat(terrain.normalv[n], terrain.orientation);
            vec3 relnorm = rotatepquat(rnorm, cameraorientation);
            double relnormprod = relnorm.x*(rmidd.x)+relnorm.y*(rmidd.y)+relnorm.z*(rmidd.z);
            bool discard = false;
            if(relnormprod>=0&&renderfaces) {
                discard = true;
            }
            if(!discard) {
                vector<vector<vec3>> triangles;
                vector<vec3> newface;
                // translate from 2d vertex pointer array(face x vertex pointer) to 2d vector array of triangle vertices(triangle x vertex)
                for(int i = 0; i < terrain.edges[n].size(); i++) { // for vertex pointer
                    vec3 p = terrain.vertices[terrain.edges[n][i]];
                    // transform from geometry
                    p = rotatepquat(p, terrain.orientation);
                    p.x+=terrain.pos.x-camerapos.x;p.y+=terrain.pos.y-camerapos.y;p.z+=terrain.pos.z-camerapos.z;
                    p = rotatepquat(p, cameraorientation);
                    newface.emplace_back(p);
                }
                triangles.emplace_back(newface);
                // clip face
                for(int i = 0; i < 4; i++) { // for every plane
                    if(!triangles.empty() && !triangles[0].empty()) {
                        triangles = cliptrianglesagaisntplane(triangles, viewn[i]);
                    }
                }
                // pass face by color and projected points
                for(int i = 0; i < triangles.size(); i++) { // for every clipped triangle
                    SDL_FPoint points[triangles[i].size()];
                    // project from Point3 to SDL_FPoint
                    vector<SDL_FPoint> sdlpoints;
                    for(int j = 0; j < triangles[i].size(); j++) { // for every clipped point
                        vec3 projp = project(triangles[i][j]);
                        points[j] = {.x = projp.x, .y= projp.y};
                        sdlpoints.push_back(points[j]);
                    }
                    float cf = 1.0f;
                    if(flatshading) { // flatshading
                        float af = 0;
                        cf =acos(rnorm.x*lightv.x+rnorm.y*lightv.y+rnorm.z*lightv.z)/pi;
                        //cf-=fmod(cf, 1);
                    }
                    SDLTriangle t = {
                        .z = rmidd.z,
                        .points = sdlpoints,
                        .color = {cf*0,cf*1,cf*0,255}
                    };
                    finalsdltriangles.push_back(t);
                }
            }
            // render normals
            vec3 wmidd = rotatepquat(terrain.midd[n], terrain.orientation);
            wmidd.x+=terrain.pos.x; wmidd.y+=terrain.pos.y; wmidd.z+=terrain.pos.z;
            vec3 projmidd = fproject(terrain, terrain.midd[n], camerapos, cameraorientation);
            vec3 normalend = {
                .x = wmidd.x+rnorm.x,
                .y = wmidd.y+rnorm.y,
                .z = wmidd.z+rnorm.z
            };
            vec3 projnorm = fproject(terrain, normalend, camerapos, cameraorientation);
            if(rendernorm) {
                SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255);
                SDL_RenderLine(renderer, projmidd.x, projmidd.y, projnorm.x, projnorm.y);
            }
            if(drawmidd) {
                SDL_FRect middrect = {
                    .x = projmidd.x,
                    .y = projmidd.y,
                    .w = dvsize/projmidd.z,
                    .h = dvsize/projmidd.z
                };
                SDL_RenderFillRect(renderer, &middrect);
            }
        }
    }
    vector<vec3> rnorms;
    // discard objects; clip and back-face-cull triangles
    for(int n = 0; n < objects.size(); n++) { // for every object
        Object object = objects[n];
        bool objclipped = false;
        for(int i = 0; i < 4; i++) {
            if(!checkobjagaisntplane(object, camerapos, viewn[i], cameraorientation)) {
                objclipped = true;
            }
        }
        if(!objclipped && (renderfaces || renderedges)) {
            for(int i = 0; i < object.edges.size(); i++) { // for every face
                // back-face culling
                vec3 rmidd = rotatepquat(object.midd[i], object.orientation);
                rmidd = {
                    .x=object.pos.x+rmidd.x-camerapos.x,
                    .y=object.pos.y+rmidd.y-camerapos.y,
                    .z=object.pos.z+rmidd.z-camerapos.z
                };
                rmidd = rotatepquat(rmidd, cameraorientation);
                vec3 projmidd = project(rmidd);
                vec3 rnorm = rotatepquat(object.normalv[i], object.orientation);
                rnorms.push_back(rnorm);
                vec3 relnorm = rotatepquat(rnorm, cameraorientation);
                double relnormprod = relnorm.x*(rmidd.x)+relnorm.y*(rmidd.y)+relnorm.z*(rmidd.z);
                bool discard = false;
                if(relnormprod>=0&&renderfaces) {
                    discard = true;
                }
                if(!discard) {
                    vector<vector<vec3>> triangles;
                    vector<vec3> newface;
                    // translate from 2d vertex pointer array(face x vertex pointer) to 2d vector array of triangle vertices(triangle x vertex)
                    for(int j = 0; j < object.edges[i].size(); j++) { // for vertex pointer
                        vec3 p = object.vertices[object.edges[i][j]];
                        // transform from geometry
                        p = rotatepquat(p, object.orientation);
                        p.x+=object.pos.x-camerapos.x;p.y+=object.pos.y-camerapos.y;p.z+=object.pos.z-camerapos.z;
                        p = rotatepquat(p, cameraorientation);
                        newface.emplace_back(p);
                    }
                    triangles.emplace_back(newface);
                    // clip face
                    for(int j = 0; j < 4; j++) { // for every plane
                        if(!triangles.empty() && !triangles[0].empty()) {
                            triangles = cliptrianglesagaisntplane(triangles, viewn[j]);
                        }
                    }
                    // pass face by color and projected points
                    for(int j = 0; j < triangles.size(); j++) { // for every clipped triangle
                        SDL_FPoint points[triangles[j].size()];
                        // project from Point3 to SDL_FPoint
                        vector<SDL_FPoint> sdlpoints;
                        for(int k = 0; k < triangles[j].size(); k++) { // for every clipped point
                            vec3 projp = project(triangles[j][k]);
                            points[k] = {.x = projp.x, .y= projp.y};
                            sdlpoints.push_back(points[k]);
                        }
                        float cf = 1.0f;
                        if(flatshading) { // flatshading
                            float af = 0;
                            cf =acos(rnorm.x*lightv.x+rnorm.y*lightv.y+rnorm.z*lightv.z)/pi;
                            //cf-=fmod(cf, 1);
                        }
                        SDLTriangle t = {
                            .z = rmidd.z,
                            .points = sdlpoints,
                            .color = {cf*1,cf*0,cf*0,255}
                        };
                        finalsdltriangles.push_back(t);
                    }
                }
            }
        }
    }
    // sort triangles
    //finalsdltriangles = depthsort(finalsdltriangles);
    // render clipped sdl triangles
    for(int n = 0; n < finalsdltriangles.size(); n++) { // render finalsdltriangles
        if(renderfaces) {
            SDL_Vertex sdlvertices[finalsdltriangles[n].points.size()];
            for(int i = 0; i < finalsdltriangles[n].points.size(); i++) { // for every clipped point
                sdlvertices[i].position = {.x = finalsdltriangles[n].points[i].x, .y=finalsdltriangles[n].points[i].y};
                sdlvertices[i].color = finalsdltriangles[n].color;
            }
            SDL_RenderGeometry(renderer, nullptr, sdlvertices, finalsdltriangles[n].points.size(), nullptr, 0);
        }
        if(renderedges) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            for(int i = 0; i < finalsdltriangles[n].points.size(); i++) {
                SDL_FPoint point0 = finalsdltriangles[n].points[i];
                SDL_FPoint point1 = finalsdltriangles[n].points[(i+1)%finalsdltriangles[n].points.size()];
                SDL_RenderLine(renderer, point0.x, point0.y, point1.x, point1.y);
            }
        }
    }
    
    // debug obj render
    for(int n = 0; n < objects.size(); n++) {
        // drawv
        if(drawv) {
            for(int i = 0; i < objects[n].vertices.size(); i++) {
                vec3 rotv = rotatepquat(objects[n].vertices[i], objects[n].orientation);
                vec3 rv = {
                    .x = rotv.x+objects[n].pos.x-camerapos.x,
                    .y = rotv.y+objects[n].pos.y-camerapos.y,
                    .z = rotv.z+objects[n].pos.z-camerapos.z
                };
                vec3 projp = project(rotatepquat(rv, cameraorientation));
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
        // render omega
        vec3 omegaend = {
            .x = objects[n].pos.x+objects[n].omega.x,
            .y = objects[n].pos.y+objects[n].omega.y,
            .z = objects[n].pos.z+objects[n].omega.z
        };
        vec3 projc = projectfromc(objects[n].pos, camerapos, cameraorientation);
        vec3 projomegaend = projectfromc(omegaend, camerapos, cameraorientation);
        SDL_SetRenderDrawColor(renderer, 255, 0, 100, 255);
        if(projc.z>=0&&projomegaend.z>=0) {
            SDL_RenderLine(renderer, projc.x, projc.y, projomegaend.x, projomegaend.y);
        }
        // render orientation
        vec3 nor = {.x = 0, .y = 0, .z = 1};
        nor = rotatepquat(nor, objects[n].orientation);
        vec3 objnor = {
            .x = objects[n].pos.x+nor.x,
            .y = objects[n].pos.y+nor.y,
            .z = objects[n].pos.z+nor.z
        };
        vec3 projor = projectfromc(objnor, camerapos, cameraorientation);
        SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
        if(projc.z>=0&&projor.z>=0) {
            SDL_RenderLine(renderer, projc.x, projc.y, projor.x, projor.y);
        }
    }

    // objects.size()
    SDL_SetRenderDrawColor(renderer,0,0,255,255);
    SDL_RenderDebugText(renderer,WIDTH-10*(to_string(objects.size()).size()),10,(to_string(objects.size())).c_str());

    // speed
    SDL_SetRenderDrawColor(renderer,0,0,255,255);
    SDL_RenderDebugText(renderer,0,10,("speed: "+to_string(cameraspeed)).c_str());

    // fps
    SDL_SetRenderDrawColor(renderer,200,200,0,255);
    SDL_RenderDebugText(renderer,WIDTH/2,10,("FPS: "+to_string(1/deltatime)).c_str());

    // debug
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    for(int n = 0; n < objects.size(); n++) {
        double v = sqrt(objects[n].v.x*objects[n].v.x+objects[n].v.y*objects[n].v.y+objects[n].v.z*objects[n].v.z);
        double omegalen = sqrt(objects[n].omega.x*objects[n].omega.x+objects[n].omega.y*objects[n].omega.y+objects[n].omega.z*objects[n].omega.z);
        SDL_RenderDebugText(renderer,0,10*(n+2),("obj"+to_string(n)+"- v: "+to_string(v)+", angular-velocity: "+to_string(omegalen)).c_str());
    }
    SDL_RenderDebugText(renderer, 160, 10, to_string(grabobjind).c_str());

    // hud
    double chw = 5;
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_FRect ch = {
        .x = WIDTH/2-chw/2, .y = HEIGHT/2-chw/2, .w = chw, .h = chw
    };
    SDL_RenderFillRect(renderer, &ch);

    // terminal
    if(terminal) {
        SDL_SetRenderDrawColor(renderer, 255,0,255,255);
        // terminal output
        terminaloutputfade = statof;
        for(int n = 0; n < terminaloutput.size(); n++) {
            int i = terminaloutput.size()-n;
            SDL_SetRenderDrawColor(renderer, 255,0,255,255);
            SDL_RenderDebugText(renderer, 0, HEIGHT-10*(i+2), (">"+terminaloutput[n]).c_str());
        }
        // terminal tooltip
        terminaltooltip = getterminaltooltip(terminaltext);
        // render tooltip
        for(int n = 0; n < terminaltooltip.size(); n++) {
            SDL_RenderDebugText(renderer,WIDTH/2,HEIGHT-(10*(n+2)),terminaltooltip[n].c_str());
        }

        blinkingtimerterminal+=deltatime;
        string terminaldisplay = terminaltext+" ";
        if(blinkingtimerterminal>=1) {
            blinkingtimerterminal=0;
            if(blinkterminal) {
                blinkterminal = false;
            } else if(!blinkterminal) {
                blinkterminal = true;
            }
        }
        if(blinkterminal) {
            terminaldisplay.replace(((int)terminaldisplay.size())-1-terminalpos, 1, "_");
        }
        SDL_SetRenderDrawColor(renderer, 255,0,255,255);
        SDL_RenderDebugText(renderer,WIDTH/2,20,"terminal");
        SDL_RenderDebugText(renderer,WIDTH/2,HEIGHT-10,terminaldisplay.c_str());
    } else if(!terminal) { 
        SDL_SetRenderDrawColor(renderer, 255,0,255,255);
        // terminal output
        float fadef = .7*deltatime;
        for(int n = terminaloutput.size()-visout; n < terminaloutput.size(); n++) {
            int i = terminaloutput.size()-n;
            if(i==visout && terminaloutputfade<=1) {
                SDL_SetRenderDrawColor(renderer, 255,0,255,255*terminaloutputfade);
            } else {
                SDL_SetRenderDrawColor(renderer, 255,0,255,255);
            }
            SDL_RenderDebugText(renderer, 0, HEIGHT-10*(i+2), (">"+terminaloutput[n]).c_str());
        }
        if(terminaloutputfade-fadef>0) {
            terminaloutputfade-=fadef;
        } else {
            terminaloutputfade = statof;
            if(visout>=1) {
                visout--;
            }
        }
    }
    

    SDL_RenderPresent(renderer);
}

void loop1() {
    submitcommand("clearscene", false, camerapos);
    submitcommand("spawn cube 1 0 50 0", false, camerapos);
    submitcommand("spawn cube 100 rand 1 1", false, camerapos);
}

double ltime2 = 0; double interval2 = 1;
void mainloop() { // add function scheduling
    auto now = chrono::steady_clock::now();
    double ctime = chrono::duration_cast<chrono::nanoseconds>(now.time_since_epoch()).count();
    double deltatime = abs(ltime-ctime)/(1e09);
    if(deltatime>1e2) {
        deltatime = 0;
    }
    if(deltatime>=1/FPS && !paused) { // fps loop
        try {
            update(deltatime);
            handlemov(deltatime);
            render(deltatime);
        } catch(int errorcode) {
            cout<<"mainloop error: "<<errorcode;
        }
        
        ltime = ctime;
    } else if(paused) {
        ltime = ctime;
    }
    double deltatime0 = abs(ltime2-ctime)/(1e09);
    if(deltatime0>=interval2) {
        //loop1();
        ltime2 = ctime;
    }
}