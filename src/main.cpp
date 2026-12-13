#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <string>
#include <cmath>
#include <cstddef>
#include <vector>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <math.h>
#include <random>
#include "math_utils.h"
#include "main.h"
#include "window.h"
using namespace std;
namespace fs = std::filesystem;

string objpath = "assets/objects/";
string objext = ".obj";

vector<string> findobjs() {
    vector<string> list;
    for(const auto & entry : fs::directory_iterator(objpath)) {
        if(entry.is_regular_file()) {
            string fn = entry.path().string();
            fn.erase(0, objpath.size());
            fn.erase(fn.size()-objext.size(), objext.size());
            list.push_back(fn);\
        }
    }
    return list;
}

int readobj(string objname, Object* destobj, double size) {
    ifstream file(objpath+objname+objext);
    string text;
    //cout<<text.size()<<endl;
    string mode = "";
    Object object;
    int n = 0;
    int i = -1;
    while(getline(file, text)) {
        string value = "";
        Point3 vertex = {};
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
                        vertex.x = (stod(value))*size;
                        value="";
                    } else if(i==1) { 
                        vertex.y = (stod(value))*size;
                        value="";
                    } else if(i==2) { 
                        vertex.z = (stod(value))*size;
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

int main(int agrc, char* argv[]) {
    startwindow();
    cout<<"\nexited";
    return 0;
};