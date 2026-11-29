#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <string>
#include <cmath>
#include <cstddef>
#include <vector>
#include <iostream>
#include <fstream>
#include <chrono>
#include <math.h>
#include <random>
#include <array>
#include <ctime>
#include "math_utils.h"
using namespace std;

const int WIDTH = 1200;
const int HEIGHT = 800;
const double FPS = 60;
// SDL
static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
// keys
const bool *keys = SDL_GetKeyboardState(NULL);

int readfile(string path, Object* destobj) {
    ifstream file(path);
    string text;
    //cout<<text.size()<<endl;
    string mode = "";
    Object object;
    int n = 0;
    int i = -1;
    while(getline(file, text)) {
        string value = "";
        Point3D vertex = {};
        i = -1;
        for(int j = 0; j < text.size(); j++) {
            if(text[j]=='v') {
                mode ="v";
            } else if(text[j]=='l') {
                if(mode=="v") {
                    n=0;
                }
                mode ="l";
            }
            if(mode=="v" && text[j]!='v') {
                if(text[j]==' ') {
                    if(i==0) { 
                        vertex.x = (stod(value));
                        value="";
                    } else if(i==1) { 
                        vertex.y = (stod(value));
                        value="";
                    } else if(i==2) { 
                        vertex.z = (stod(value));
                        object.vertices.push_back(vertex);
                        value="";
                    }
                    i++;
                } else {
                    value+=text[j];
                }
            } else if(mode=="l"&&text[j]!='l') {
                if(text[j]==' ') {
                    //cout<<"value: "<<value<<", i:"<<i<<"\n";
                    if(i==-1) {
                        object.edges.push_back({0,0,0});
                    } else if(i>=0) {
                        object.edges[n][i] = (stoi(value));
                        value = "";
                        //cout<<"value is now null\n";
                    }
                    i++;
                } else {
                    value+=text[j];
                }
            }
        }
        n++;
    }
    destobj->edges=object.edges;
    destobj->vertices=object.vertices;
    file.close();
    return 0;
}

void printobject(Object object) {
    for(int i = 0; i < object.vertices.size();i++) {
        cout<<"v "<<object.vertices[i].x<<" "<<object.vertices[i].y<<" "<<object.vertices[i].z<<" \n";
    }
    for(int i = 0; i < object.edges.size();i++) {
        cout<<"l ";
        for(int j = 0; j < object.edges[i].size();j++) {
            cout<<object.edges[i][j]<<" ";
        }
        cout<<"\n";
    }
    cout<<"\n"<<object.vertices.size()<<"\n";
}

// camera
bool console = false;
bool focus = true;
Point3D camerapos = {.x=0,.y=0,.z=-5};
double cameraspeed = 100;
Point3D camerav = {.x=0,.y=0,.z=0};
double cangx = 0.0f; double cangy = 0.0f;
double xangle=0.0f;double yangle=0.0f;
double xanglev=0.0f;double yanglev=0.5f;
double wallw = .5e2; double wallh = .25e2;
// world
vector<Object> objects;
Point3D lightv = {.x=1,.y=0,.z=0};


void makenormals() {
    for(int j = 0; j< objects.size();j++) {
        for(int i = 0; i < objects[j].edges.size();i++) { // for face
            Point3D p0 = objects[j].vertices[objects[j].edges[i][0]];
            Point3D p1 = objects[j].vertices[objects[j].edges[i][1]];
            Point3D p2 = objects[j].vertices[objects[j].edges[i][2]];
            double rx =(p1.y-p0.y)*(p2.z-p0.z)-(p1.z-p0.z)*(p2.y-p0.y);
            double ry =-(p1.x-p0.x)*(p2.z-p0.z)+(p1.z-p0.z)*(p2.x-p0.x);
            double rz =(p1.x-p0.x)*(p2.y-p0.y)-(p1.y-p0.y)*(p2.x-p0.x);
            double len = sqrt(rx*rx+ry*ry+rz*rz);
            Point3D normalv = {.x=rx/len, .y=ry/len, .z=rz/len};
            objects[j].normalv.push_back(normalv);
            //midd
            Point3D v0 = objects[j].vertices[objects[j].edges[i][0]];
            Point3D v1 = objects[j].vertices[objects[j].edges[i][1]];
            Point3D v2 = objects[j].vertices[objects[j].edges[i][2]];
            Point3D gmidd = {
                .x=(v0.x+v1.x+v2.x)/3,
                .y=(v0.y+v1.y+v2.y)/3,
                .z=(v0.z+v1.z+v2.z)/3
            };
            objects[j].midd.push_back(gmidd);
        }
    }
}

Point3D rotate(Point3D p, double anglex, double angley) {
    Point3D r = {.x=0,.y=0,.z=0};
    double cosx = cos(anglex);double sinx = sin(anglex);
    double cosy = cos(angley);double siny = sin(angley);
    double x1 = p.x*cosy-p.z*siny;
    double z1 = p.x*siny+p.z*cosy;
    r.x = x1; r.z = z1;

    double y2 = p.y*cosx-z1*sinx;
    double z2 = p.y*sinx+z1*cosx;
    r.y = y2; r.z = z2;
    return r;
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
    //obj1.v={0,0,-.25};
    //obj2.v={0,0,.25};

    //readfile("assets/objects/tcube.obj",&wall0);
    //readfile("assets/objects/tcube.obj",&wall1);

    //add object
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

double fpscount = 60;
void update(double deltatime) { //TODO: collision
    //fps
    fpscount = 1/deltatime;
    //cout<<fpscount<<"\n";
    //update angle
    xangle+=xanglev*deltatime;
    yangle+=yanglev*deltatime;
    // update pos
    //camerav.y+=-9.8*deltatime;
    if(camerapos.y<0) {
        camerapos.y = 0;
        camerav.y = 0;
    }
    camerapos.x+=camerav.x*deltatime;camerapos.y+=camerav.y*deltatime;camerapos.z+=camerav.z*deltatime;
    // update objects
    for(int i = 0; i < objects.size(); i++) {
        // collide objects
        for(int j = 0; j < objects.size();j++) { // FIXME: check if other objs will collide with objects[i]
            Point3D predictposi = {
            objects[i].pos.x+objects[i].v.x*deltatime,
            objects[i].pos.y+objects[i].v.y*deltatime,
            objects[i].pos.z+objects[i].v.z*deltatime
            };
            Point3D predictposj = {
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
                Point3D t = {.x=0,.y=0,.z=1};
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
                if(!objects[j].moveable) {
                    if(predictposi.z>wallw/2 || predictposi.z<-wallw/2) {
                        //objects[i].v.z*=-1;
                        //objects[i].pos.x+=objects[i].v.x;objects[i].pos.y+=objects[i].v.y;objects[i].pos.z+=objects[i].v.z;
                        //cout<<"z collision ";
                    }
                    if(predictposi.x>wallw/2 || predictposi.x<-wallw/2) {
                        //objects[i].v.x*=-1;
                        //objects[i].pos.x+=objects[i].v.x;objects[i].pos.y+=objects[i].v.y;objects[i].pos.z+=objects[i].v.z;
                        //cout<<"x collision ";
                    }
                }
            }
        }
        // move objects
        objects[i].pos.x+=objects[i].v.x;objects[i].pos.y+=objects[i].v.y;objects[i].pos.z+=objects[i].v.z;
        // rotate objects
        objects[i].xangle+=objects[i].xanglev*deltatime;
        objects[i].yangle+=objects[i].yanglev*deltatime;
    }

    // move camera
    if(!console) {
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
        if(keys[SDL_SCANCODE_R]) {
            init();
        }
    } else {
        
    }
    
}

int scale = 60;
float dvsize = 20.0f;
bool vischeck = false;
bool drawv = false;
bool drawmidd = false;
bool rendernorm = false;
bool renderedges = true;
bool renderfaces = false;
bool flatshading = false;
bool renderlightv = false;
bool showind = false;
void render(double deltatime) {
    SDL_SetRenderDrawColor(renderer, 0,0,0,255);
    SDL_RenderClear(renderer);

    for(int i = 0; i< objects.size(); i++) { // for every object
        for(int j = 0; j <objects[i].edges.size();j++) { // for every poly 
            bool isnull = false;
            int polylen = objects[i].edges[j].size();
            SDL_Vertex poly[polylen];
            Point3D projverts[polylen];
            SDL_FPoint points[polylen+1];
            // proj midd
            Point3D gmidd = objects[i].midd[j];
            gmidd = rotate(gmidd, objects[i].xangle, objects[i].yangle);
            Point3D relmidd = {
            .x=gmidd.x+objects[i].pos.x-camerapos.x,
            .y=gmidd.y+objects[i].pos.y-camerapos.y,
            .z=gmidd.z+objects[i].pos.z-camerapos.z
            };
            Point3D projmidd = project(rotate(relmidd,cangx,cangy));
            // proj normal
            Point3D rotnormal = rotate(objects[i].normalv[j], objects[i].xangle,objects[i].yangle);
            Point3D normalend = {
                .x=rotnormal.x+relmidd.x,
                .y=rotnormal.y+relmidd.y,
                .z=rotnormal.z+relmidd.z
            };
            Point3D rellightn = { // cause?
                .x=objects[i].pos.x+lightv.x-camerapos.x,
                .y=objects[i].pos.y+lightv.y-camerapos.y,
                .z=objects[i].pos.z+lightv.z-camerapos.z
            };
            Point3D rotlightn = rotate(rellightn, cangx, cangy);
            Point3D rrotnormal = rotate(rotnormal, cangx, cangy);
            vector<int> clipped;
            for(int k = 0; k < polylen;k++) { // for every vertex index
                Point3D vertex = objects[i].vertices[objects[i].edges[j][k]];
                
                vertex = rotate(vertex, objects[i].xangle, objects[i].yangle);
                double rx = (vertex.x+objects[i].pos.x)-camerapos.x;double ry = (vertex.y+objects[i].pos.y)-camerapos.y;double rz = (vertex.z+objects[i].pos.z)-camerapos.z;
                projverts[k]=project(rotate({.x=rx,.y=ry,.z=rz},cangx,cangy));
                float x = static_cast<float>(WIDTH/2+projverts[k].x*scale);
                float y = static_cast<float>(HEIGHT/2-projverts[k].y*scale);
                
                // flat shading
                float op = 1.0f;
                if(flatshading&&renderfaces) {
                    double prodct = lightv.x*rotnormal.x+lightv.y*rotnormal.y+lightv.z*rotnormal.z;
                    op = 1.0f*acos(prodct)/3.14159265358979323846;
                }
                poly[k].position = {x, y};
                poly[k].color={1.0f*op, 0.3f*op, 0.3f*op, 1.0f};
                poly[k].tex_coord={0.0f,0.0f};
                points[k].x = x;points[k].y = y;
                
                // clipping
                if(x<0||x>WIDTH||y<0||y>HEIGHT) {
                    clipped.push_back(k);
                }
                // behind camera check
                if(projverts[k].z<=0) {
                    isnull=true;
                } else {
                    // draw vertices
                    if(drawv) {
                        SDL_SetRenderDrawColor(renderer,255,0,0,255);
                        SDL_FRect vert = {.x=x-dvsize/2,.y=y-dvsize/2,.w=dvsize,.h=dvsize};
                        SDL_RenderFillRect(renderer,&vert);
                    }
                    // TODO: show indeces(font)
                    if(showind) {
                        SDL_RenderDebugText(renderer,x,y-dvsize,to_string(objects[i].edges[j][k]).c_str());
                    }
                }
            }
            // TODO: backface culling check
            double projmiddlen = projmidd.x*projmidd.x + projmidd.y*projmidd.y + projmidd.z*projmidd.z;
            double prodct = (projmidd.x*rrotnormal.x + projmidd.y*rrotnormal.y + projmidd.z*rrotnormal.z)/projmiddlen/FOV/projscale;
            if(vischeck&&acos(prodct)<1.57079632679489661923) {
                isnull = true;
            }
            // TODO: triangle clipping
            vector<SDL_FPoint> newverts;
            if(clipped.size()==3) {
                isnull = true;
            } else if(clipped.size()==1) {
                SDL_FPoint p0 = points[clipped[0]];
                SDL_FPoint p1 = points[(clipped[0]+1)%3];
                SDL_FPoint p2 = points[(clipped[0]+2)%3];
                // for 1
                double intery1l = ((p1.y-p0.y)*(0))/(p1.x-p0.x)+p0.y-((p1.y-p0.y)/(p1.x-p0.x))*p0.x; // inter left
                double intery1r = ((p1.y-p0.y)*(WIDTH))/(p1.x-p0.x)+p0.y-((p1.y-p0.y)/(p1.x-p0.x))*p0.x;; // inter right
                double interx1b = ((p1.x-p0.x)*((0)-p0.y))/((p1.y-p0.y))+p0.x; // inter bottom
                double interx1t = ((p1.x-p0.x)*((HEIGHT)-p0.y))/((p1.y-p0.y))+p0.x; // inter top
                // for 2
                double intery2l = ((p2.y-p0.y)*(0))/(p2.x-p0.x)+p0.y-((p2.y-p0.y)/(p2.x-p0.x))*p0.x; // inter left
                double intery2r = ((p2.y-p0.y)*(WIDTH))/(p2.x-p0.x)+p0.y-((p2.y-p0.y)/(p2.x-p0.x))*p0.x;; // inter right
                double interx2b = ((p2.x-p0.x)*((0)-p0.y))/((p2.y-p0.y))+p0.x; // inter bottom
                double interx2t = ((p2.x-p0.x)*((HEIGHT)-p0.y))/((p2.y-p0.y))+p0.x; // inter top
                SDL_FPoint newpoint;
                double xmax1; double xmin1;
                double ymax1; double ymin1;
                if(p0.x>p1.x) {
                    xmax1=p0.x;
                    xmin1=p1.x;
                } else {
                    xmax1=p1.x;
                    xmin1=p0.x;
                }
                if(p0.y>p1.y) {
                    ymax1=p0.y;
                    ymin1=p1.y;
                } else {
                    ymax1=p1.y;
                    ymin1=p0.y;
                }
                double xmax2; double xmin2;
                double ymax2; double ymin2;
                if(p0.x>p2.x) {
                    xmax2=p0.x;
                    xmin2=p2.x;
                } else {
                    xmax2=p2.x;
                    xmin2=p0.x;
                }
                if(p0.y>p2.y) {
                    ymax2=p0.y;
                    ymin2=p2.y;
                } else {
                    ymax2=p2.y;
                    ymin2=p0.y;
                }
                if(intery1l<=ymax1&&intery1l>=ymin1) {
                    newpoint.x = 0;
                    newpoint.y = intery1l;
                } else if(intery1r<=ymax1&&intery1r>=ymin1) {
                    newpoint.x = WIDTH;
                    newpoint.y = intery1r;
                }
                newverts.push_back(newpoint);
            }
            vector<array<SDL_FPoint, 3>> newpolys;
            if(newverts.size()>3) {
                newpolys = gennewt(newverts);
            }
            // render object attributes
            if(!isnull) {
                // render faces
                if(renderfaces) {
                    SDL_RenderGeometry(renderer,nullptr,poly,polylen,nullptr,0);
                }
                // render edges
                float x = static_cast<float>(WIDTH/2+projverts[0].x*scale);
                float y = static_cast<float>(HEIGHT/2-projverts[0].y*scale);
                points[polylen].x = x;points[polylen].y = y;
                if(renderedges) {
                    SDL_SetRenderDrawColor(renderer,255,255,255,255);
                    SDL_RenderLines(renderer, points, polylen+1);
                    // render clipped edges
                    for(int k = 0; k < newpolys.size(); k++) {
                        SDL_FPoint *clippedpoints = newpolys[k].data();
                        SDL_SetRenderDrawColor(renderer,255,255,255,255);
                        SDL_RenderLines(renderer, clippedpoints, 3);
                    }
                }
                // render normals
                if(rendernorm) {
                    Point3D projnorm = project(rotate(normalend,cangx,cangy));
                    SDL_SetRenderDrawColor(renderer,0,0,255,255);
                    SDL_RenderLine(renderer, WIDTH/2+scale*projmidd.x, HEIGHT/2-scale*projmidd.y,WIDTH/2+scale*projnorm.x,HEIGHT/2-scale*projnorm.y);
                }
                // draw midd
                if(drawmidd) {
                    SDL_FRect vert = {.x=static_cast<float>(WIDTH/2+scale*projmidd.x-dvsize/2),.y=static_cast<float>(HEIGHT/2-scale*projmidd.y-dvsize/2),.w=dvsize,.h=dvsize};
                    SDL_SetRenderDrawColor(renderer,255,255,100,255);
                    SDL_RenderFillRect(renderer,&vert);
                }
            }
            // render light vector
            if(renderlightv) {
                Point3D projlightn = project(rotlightn);
                Point3D center = {
                    .x=objects[i].pos.x-camerapos.x,
                    .y=objects[i].pos.y-camerapos.y,
                    .z=objects[i].pos.z-camerapos.z
                };
                center = rotate(center, cangx, cangy);
                Point3D projcenter = project(center);
                SDL_SetRenderDrawColor(renderer, 255, 200, 0, 255);
                SDL_RenderLine(renderer, WIDTH/2+scale*projlightn.x, HEIGHT/2-scale*projlightn.y,WIDTH/2+scale*projcenter.x,HEIGHT/2-scale*projcenter.y);
            }
        }
    }
    // test for sat coll
    Point3D predict0 = {
        .x=objects[0].pos.x+objects[0].v.x*1/FPS,
        .y=objects[0].pos.y+objects[0].v.y*1/FPS,
        .z=objects[0].pos.z+objects[0].v.z*1/FPS
    };
    Point3D predict1 = {
        .x=objects[1].pos.x+objects[1].v.x*1/FPS,
        .y=objects[1].pos.y+objects[1].v.y*1/FPS,
        .z=objects[1].pos.z+objects[1].v.z*1/FPS
    };
    Point3D t = {
        .x=predict1.x-predict0.x,
        .y=predict1.y-predict0.y,
        .z=predict1.z-predict0.z
    };
    double tlen = sqrt(t.x*t.x+t.y*t.y+t.z*t.z);
    t = {
        .x=t.x/tlen,
        .y=t.y/tlen,
        .z=t.z/tlen
    };
    vector<double> projverts0;
    for(int k = 0; k < objects[0].vertices.size(); k++) {
        double prodct = (predict0.x+objects[0].vertices[k].x)*t.x+(predict0.y+objects[0].vertices[k].y)*t.y+(predict0.y+objects[0].vertices[k].z)*t.z;
        projverts0.push_back(prodct);
    }
    int mini=0, maxi=0;
    for(int k = 0; k < projverts0.size(); k++) {
        if(projverts0[k]<projverts0[mini]) { // change
            mini = k;
        }
        if(projverts0[k]>projverts0[maxi]) {
            maxi = k;
        }
    }
    vector<double> projverts1;
    for(int k = 0; k < objects[1].vertices.size(); k++) {
        double prodct = (predict1.x+objects[1].vertices[k].x)*t.x+(predict1.y+objects[1].vertices[k].y)*t.y+(predict1.y+objects[1].vertices[k].z)*t.z;
        projverts1.push_back(prodct);
    }
    int minj=0, maxj=0;
    for(int k = 0; k < projverts1.size(); k++) {
        if(projverts1[k]<projverts1[minj]) { // change
            minj = k;
        }
        if(projverts1[k]>projverts1[maxj]) {
            maxj = k;
        }
    }
    for(int n = 0; n < objects[0].vertices.size(); n++) {
        double bbldrizzy = dvsize/2;
        double bblscale = 20;
        for(int i = 0; i < objects[0].vertices.size(); i++) {
            double prodct0 = (objects[0].pos.x+objects[0].vertices[i].x)*t.x+(objects[0].pos.y+objects[0].vertices[i].y)*t.y+(objects[0].pos.z+objects[0].vertices[i].z)*t.z;
            SDL_FRect rect = {
                .x=static_cast<float>(bblscale*prodct0+WIDTH/2-bbldrizzy/2),
                .y=static_cast<float>(HEIGHT/2-bbldrizzy/2),
                .w=bbldrizzy,
                .h=bbldrizzy
            };
            if(i==maxi) {
                rect.y=static_cast<float>(HEIGHT/2-bbldrizzy*3/2),
                SDL_SetRenderDrawColor(renderer, 255, 0, 0 ,255);
            } else if(i==mini) {
                rect.y=static_cast<float>(HEIGHT/2-bbldrizzy*3/2),
                SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 100, 100, 200, 255);
            }
            SDL_RenderFillRect(renderer,&rect);
        }
        Point3D center0 = {
            .x=objects[0].pos.x-camerapos.x,
            .y=objects[0].pos.y-camerapos.y,
            .z=objects[0].pos.z-camerapos.z
        };
        double tscale = 5;
        Point3D endt = {
            .x=center0.x+t.x*tscale,
            .y=center0.y+t.y*tscale,
            .z=center0.z+t.z*tscale
        };
        Point3D projcenter = project(rotate(center0,cangx,cangy));
        Point3D projendt = project(rotate(endt,cangx,cangy));
        SDL_SetRenderDrawColor(renderer, 100, 200, 100, 255);
        SDL_RenderLine(renderer, WIDTH/2+scale*projcenter.x, HEIGHT/2-scale*projcenter.y, WIDTH/2+scale*projendt.x, HEIGHT/2-scale*projendt.y);
    }
    for(int n = 0; n < objects[1].vertices.size(); n++) {
        double bbldrizzy = dvsize/2;
        double bblscale = 20;
        for(int i = 0; i < objects[1].vertices.size(); i++) {
            double prodct0 = (objects[1].pos.x+objects[1].vertices[i].x)*t.x+(objects[1].pos.y+objects[1].vertices[i].y)*t.y+(objects[1].pos.z+objects[1].vertices[i].z)*t.z;
            SDL_FRect rect = {
                .x=static_cast<float>(bblscale*prodct0+WIDTH/2-bbldrizzy/2),
                .y=static_cast<float>(HEIGHT/2-bbldrizzy/2),
                .w=bbldrizzy,
                .h=bbldrizzy
            };
            if(i==maxj) {
                rect.y=static_cast<float>(HEIGHT/2-bbldrizzy*3/2),
                SDL_SetRenderDrawColor(renderer, 255, 0, 0 ,255);
            } else if(i==minj) {
                rect.y=static_cast<float>(HEIGHT/2-bbldrizzy*3/2),
                SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 100, 100, 200, 255);
            }
            SDL_RenderFillRect(renderer,&rect);
        }
        Point3D center0 = {
            .x=objects[1].pos.x-camerapos.x,
            .y=objects[1].pos.y-camerapos.y,
            .z=objects[1].pos.z-camerapos.z
        };
        double tscale = 5;
        Point3D endt = {
            .x=center0.x+t.x*tscale,
            .y=center0.y+t.y*tscale,
            .z=center0.z+t.z*tscale
        };
        Point3D projcenter = project(rotate(center0,cangx,cangy));
        Point3D projendt = project(rotate(endt,cangx,cangy));
        SDL_SetRenderDrawColor(renderer, 100, 200, 100, 255);
        SDL_RenderLine(renderer, WIDTH/2+scale*projcenter.x, HEIGHT/2-scale*projcenter.y, WIDTH/2+scale*projendt.x, HEIGHT/2-scale*projendt.y);
    }
    // fps
    SDL_SetRenderDrawColor(renderer,200,200,0,255);
    SDL_RenderDebugText(renderer,WIDTH/2,10,("FPS: "+to_string(fpscount)).c_str());

    SDL_RenderPresent(renderer);
}

double ltime;
void mainloop(double deltatime) {
    update(deltatime);
    render(deltatime);
}

int main(int agrc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_CreateWindowAndRenderer("Title",WIDTH,HEIGHT,0,&window,&renderer);
    SDL_GetWindowSurface(window);
    SDL_UpdateWindowSurface(window);
    SDL_SetWindowRelativeMouseMode(window, true);
    SDL_SetWindowResizable(window, true);
    //SDL_ShowCursor();

    camerapos = {.x=0,.y=.5,.z=-1};
    init();
    // sdl loop
    bool running=true;
    SDL_Event event;
    ltime = chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now().time_since_epoch()).count();
    //std::cout<<ltime<<"\n";
    while (running) {
        while (SDL_PollEvent(&event)) {
            if(SDL_GetKeyboardState(NULL)[SDL_SCANCODE_Q]==true) {
                running = false;
            }
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            // mouse camera control
            if(event.type == SDL_EVENT_MOUSE_MOTION) {
                float mf = 0.0008f;
                cangy+=event.motion.xrel*mf;
                cangx+=-event.motion.yrel*mf;
            }
        }
        auto now = chrono::steady_clock::now();
        double ctime = chrono::duration_cast<chrono::nanoseconds>(now.time_since_epoch()).count();
        //cout<<abs(ctime-ltime)<<"\n";
        if((abs(ctime-ltime)/1000000000)>=1/FPS) {
            mainloop((abs(ctime-ltime))/1000000000);
            ltime = ctime;
        }
        //cout<<abs(ltime-ctime)/1000000000<<"\n";
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
    cout<<"exited";
    return 0;
};