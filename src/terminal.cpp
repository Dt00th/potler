#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <iostream>
#include <sstream>
#include <string>
#include <random>
#include <ctime>
#include <vector>
#include "terminal.h"
#include "math_utils.h"
#include "main.h"
#include "engine.h"
using namespace std;

void splitintocommandandargs(string input, string *command, vector<string> *args) {
    istringstream iss(input);
    string s;
    int n = 0;
    vector<string> arguments;
    while(getline(iss, s, ' ')) {
        if(n==0) {
            *command = s;
        } else {
            args->push_back(s);
        }
        n++;
    }
}

vector<string> getterminaltooltip(string input) {
    vector<string> commands = {"spawn", "genplane", "clear", "clearscene", "clearterrain", "renderedges", "renderfaces", "drawv", "collision", "flatshading"};
    string command;
    vector<string> args;
    splitintocommandandargs(input, &command, &args);
    if(command=="spawn") {
        vector<string> list;
        string maintooltip = "spawn [objname] [amount] [position] [size] [yanglev]";
        string alteredtooltip = "";
        string ccommand; vector<string> cargs;
        splitintocommandandargs(maintooltip, &ccommand, &cargs);
        int startint = 0;
        if(args.size()>=1) {
            startint = args.size()-1;
        }
        for(int n = startint; n < cargs.size(); n++) {
            alteredtooltip += cargs[n]+" ";
        }
        list.push_back(alteredtooltip);
        vector<string> flist = findobjs();
        if((args.size()==0||args.size()==1)&&input.size()>5) {
            string finds = "";
            if(args.size()!=0) {
                finds = args[0];
            }
            for(int n = 0; n < flist.size(); n++) {
                if(flist[n].find(finds)!=string::npos) {
                    list.push_back(flist[n]);
                }
            }
        }
        return list;
    } else if(command=="genplane") {
        return {"genplane [pos] [width] [height] [xang] [yang]"};
    } else {
        vector<string> probablecommands;
        for(int n = 0; n < commands.size(); n++) {
            if(commands[n].find(command)!=string::npos) {
                probablecommands.push_back(commands[n]);
            }
        }
        return probablecommands;
    }
}

void terminalmode(bool mode, SDL_Window *window, SDL_Renderer *renderer) {
    if(mode) {
        terminal = true;
        SDL_StartTextInput(window);
        SDL_SetWindowRelativeMouseMode(window, false);
        SDL_RenderPresent(renderer);
    } else if(!mode) {
        SDL_StopTextInput(window);
        SDL_SetWindowRelativeMouseMode(window, true);
        historyindex = 0;
        terminaltext = "";
        terminal = false;
    }
}

void submitcommand(string input, bool recordcommand, vec3 camerapos) {
    terminalpos = 0;
    // format
    string command; vector<string> args;
    splitintocommandandargs(input, &command, &args);
    // commands
    bool addtoh = true;
    if(command=="spawn") { // spawn [objname] [amount] [position] [size] [yanglev] // FIXME: update to quaternions
        string objname = args[0];
        double yanglev = 0;
        if(args.size()>4) {
            yanglev=atof(args[4].c_str());
        }
        double size = 1;
        if(args.size()>3) {
            size=atof(args[3].c_str());
        }
        int amount;
        if(args.size()>1) {
            amount = atoi(args[1].c_str());
            if(amount<=0) {
                amount = 1;
            }
        } else {
            amount = 1;
        }
        Object obj0;
        readobj(objname, &obj0, size);
        string place = "0";
        if(args.size()>2) {
            place = args[2];
        }
        if(place=="~") {
            for(int i = 0; i < amount; i++) {
                obj0.pos = camerapos;
                objects.push_back(obj0);
            }
        } else if(place=="rand") {
            srand(time(0));
            double bx = 100;double by = 100;double bz = 100;
            for(int i = 0; i < amount; i++) {
                double x = fmod(rand(), bx)-bx/2;
                double y = fmod(rand(), bz)-by/2;
                double z = fmod(rand(), bz)-bz/2;
                obj0.omega = {.x = 0, .y = yanglev, .z = 0};
                obj0.pos = {.x=x, .y=y, .z=z};
                objects.push_back(obj0);
            }
        } else {
            for(int i = 0; i < amount; i++) {
                obj0.omega = {.x = 0, .y = yanglev, .z = 0};
                obj0.pos = {.x=0, .y=0, .z=0};
                objects.push_back(obj0);
            }
        }
        makenormals();
        string apos = (amount==1)?"":"'s";
        terminaloutput.push_back("spawned "+to_string(amount)+" "+objname+apos);
    } else if(command=="clearscene") {
        objects.clear();
        terminaloutput.push_back("cleared scene");
    } else if(command=="clear") {
        tinputhistory.clear();
        historyindex = 0;
        terminaloutput.clear();
        addtoh = false;
    } else if(command=="genplane") { // genplane [pos] [width] [height] [xang] [yang]
        Object obj;
        vec3 pos = {0,0,0};
        double width = 1; double height = 1; double xang = 0; double yang = 0;
        if(args.size()>0) {
            
        } 
        if(args.size()>1) {
            width=atof(args[1].c_str());
        } 
        if(args.size()>2) {
            height=atof(args[2].c_str());
        }
        if(args.size()>3) {
            xang=atof(args[3].c_str());
        } 
        if(args.size()>4) {
            yang=atof(args[4].c_str());
        }
        genplane(&obj, width, height, xang, yang);
        obj.pos = pos;
        objects.push_back(obj);
        makenormals();
        terminaloutput.push_back("plane generated");
    } else if(command == "renderedges") {
        renderedges = !renderedges;
        string st = (renderedges?"true":"false");
        string out = "renderedges: "+st;
        terminaloutput.push_back(out);
    } else if(command == "flatshading") {
        flatshading = !flatshading;
        string st = (flatshading?"true":"false");
        string out = "flatshading: "+st;
        terminaloutput.push_back(out);
    } else if(command == "drawv") {
        drawv = !drawv;
        string st = (drawv?"true":"false");
        string out = "drawv: "+st;
        terminaloutput.push_back(out);
    } else if(command == "renderfaces") {
        renderfaces = !renderfaces;
        string st = (renderfaces?"true":"false");
        string out = "renderfaces: "+st;
        terminaloutput.push_back(out);
    } else if(command == "collision") {
        collisionenabled = !collisionenabled;
        string st = (collisionenabled?"true":"false");
        string out = "collision: "+st;
        terminaloutput.push_back(out);
    } else if(command == "clearterrain") {
        terrain = {};
    } else { // discard
        addtoh = false;
    }
    if(addtoh) {
        visout++;
    }
    // add to history
    if(addtoh&&recordcommand) {
        if(tinputhistory.size()>0) {
            if(tinputhistory[tinputhistory.size()-1]!=input) {
                //cout<<"add to history (not empty)\n";
                tinputhistory.push_back(input);
            } else {
                //cout<<"not added because input is equal to last command\n";
            }
        } else if(tinputhistory.size()==0) {
            //cout<<"added to empty history\n";
            tinputhistory.push_back(input);
        }
    }
    // set historyind to 0
    historyindex = 0;
}