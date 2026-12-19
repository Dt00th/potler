#include "math_utils.h"
#include "cold.h"
#include <vector>
using namespace std;

bool satcheck(Object obj1, Object obj2, Point3 axis) { // by objects
    vector<double> projvertices1;
    vector<double> projvertices2;
    int maxind1=0, minind1=0;
    int maxind2=0, minind2=0;
    for(int n = 0; n < obj1.vertices.size(); n++) { 
        // determine world coordinates for vertex and project onto provided axis
        Point3 rv = rotate(obj1.vertices[n], obj1.xangle, obj1.yangle);
        Point3 realvertex = {
            .x=obj1.pos.x+rv.x,
            .y=obj1.pos.y+rv.y,
            .z=obj1.pos.z+rv.z
        };
        double projvertex = axis.x*realvertex.x+axis.y*realvertex.y+axis.z*realvertex.z;
        double alen = axis.x*axis.x+axis.y*axis.y+axis.z*axis.z;
        projvertex/=alen;
        projvertices1.push_back(projvertex);
        // determine maxind and minind
        if(projvertices1[maxind1]<=projvertices1[n]) {
            maxind1=n;
        }
        if(projvertices1[minind1]>=projvertices1[n]) {
            minind1=n;
        }
    }
    for(int n = 0; n < obj2.vertices.size(); n++) { 
        // determine world coordinates for vertex and project onto provided axis
        Point3 rv = rotate(obj2.vertices[n], obj2.xangle, obj2.yangle);
        Point3 realvertex = {
            .x=obj2.pos.x+rv.x,
            .y=obj2.pos.y+rv.y,
            .z=obj2.pos.z+rv.z
        };
        double projvertex = axis.x*realvertex.x+axis.y*realvertex.y+axis.z*realvertex.z;
        double alen = axis.x*axis.x+axis.y*axis.y+axis.z*axis.z;
        projvertex/=alen;
        projvertices2.push_back(projvertex);
        // determine maxind and minind
        if(projvertices2[maxind2]<=projvertices2[n]) {
            maxind2=n;
        }
        if(projvertices2[minind2]>=projvertices2[n]) {
            minind2=n;
        }
    }
    if(projvertices2[maxind2]>=projvertices1[minind1] && projvertices2[minind2]<=projvertices1[maxind1]) { // projobj1 is ahead
        return false;
    } else if(projvertices1[maxind1]>=projvertices2[minind2] && projvertices1[minind1]<=projvertices2[maxind2]) { // projobj2 is ahead
        return false;
    } else {
        return true;
    }
}

bool satcheck(vector<Point3> vertices1, vector<Point3> vertices2, Point3 axis) { // in world space
    vector<double> projvertices1;
    vector<double> projvertices2;
    int maxind1=0, minind1=0;
    int maxind2=0, minind2=0;
    for(int n = 0; n < vertices1.size(); n++) { // find maxind1 and mindind1
        // project onto provided axis
        double projvertex = axis.x*vertices1[n].x+axis.y*vertices1[n].y+axis.z*vertices1[n].z;
        double alen = sqrt(axis.x*axis.x+axis.y*axis.y+axis.z*axis.z);
        projvertex/=alen;
        projvertices1.push_back(projvertex);
        // determine maxind and minind
        if(projvertices1[maxind1]<=projvertices1[n]) {
            maxind1=n;
        }
        if(projvertices1[minind1]>=projvertices1[n]) {
            minind1=n;
        }
    }
    for(int n = 0; n < vertices2.size(); n++) { // find maxind2 and minind2
        // project onto provided axis
        double projvertex = axis.x*vertices2[n].x+axis.y*vertices2[n].y+axis.z*vertices2[n].z;
        double alen = sqrt(axis.x*axis.x+axis.y*axis.y+axis.z*axis.z);
        projvertex/=alen;
        projvertices2.push_back(projvertex);
        // determine maxind and minind
        if(projvertices2[maxind2]<=projvertices2[n]) {
            maxind2=n;
        }
        if(projvertices2[minind2]>=projvertices2[n]) {
            minind2=n;
        }
    }
    if(projvertices2[maxind2]>=projvertices1[minind1] && projvertices2[minind2]<=projvertices1[maxind1]) { // projobj1 is ahead
        return false;
    } else if(projvertices1[maxind1]>=projvertices2[minind2] && projvertices1[minind1]<=projvertices2[maxind2]) { // projobj2 is ahead
        return false;
    } else if(projvertices1[minind1]>=projvertices2[minind2] && projvertices1[minind1]<=projvertices2[maxind2] && projvertices1[maxind1]<=projvertices2[maxind2]) { // projobj1 is inside projobj2
        return false;
    } else if(projvertices2[minind2]>=projvertices1[minind1] && projvertices2[minind2]<=projvertices1[maxind1] && projvertices2[maxind2]<=projvertices1[maxind1]) { // projobj2 is inside projobj1
        return false;
    } else {
        return true;
    }
}

double getdsatcheck(vector<Point3> vertices1, vector<Point3> vertices2, Point3 axis) { // in world space
    vector<double> projvertices1;
    vector<double> projvertices2;
    int maxind1=0, minind1=0;
    int maxind2=0, minind2=0;
    for(int n = 0; n < vertices1.size(); n++) { // find maxind1 and mindind1
        // project onto provided axis
        double projvertex = axis.x*vertices1[n].x+axis.y*vertices1[n].y+axis.z*vertices1[n].z;
        double alen = sqrt(axis.x*axis.x+axis.y*axis.y+axis.z*axis.z);
        projvertex/=alen;
        projvertices1.push_back(projvertex);
        // determine maxind and minind
        if(projvertices1[maxind1]<=projvertices1[n]) {
            maxind1=n;
        }
        if(projvertices1[minind1]>=projvertices1[n]) {
            minind1=n;
        }
    }
    for(int n = 0; n < vertices2.size(); n++) { // find maxind2 and minind2
        // project onto provided axis
        double projvertex = axis.x*vertices2[n].x+axis.y*vertices2[n].y+axis.z*vertices2[n].z;
        double alen = sqrt(axis.x*axis.x+axis.y*axis.y+axis.z*axis.z);
        projvertex/=alen;
        projvertices2.push_back(projvertex);
        // determine maxind and minind
        if(projvertices2[maxind2]<=projvertices2[n]) {
            maxind2=n;
        }
        if(projvertices2[minind2]>=projvertices2[n]) {
            minind2=n;
        }
    }
    
    if(projvertices2[maxind2]>=projvertices1[minind1] && projvertices2[minind2]<=projvertices1[maxind1]) { // projobj1 is ahead
        return (projvertices1[minind1]-projvertices2[maxind2]);
    } else if(projvertices1[maxind1]>=projvertices2[minind2] && projvertices1[minind1]<=projvertices2[maxind2]) { // projobj2 is ahead
        return (projvertices2[minind2]-projvertices1[maxind1]);
    } else if(projvertices1[minind1]>=projvertices2[minind2] && projvertices1[minind1]<=projvertices2[maxind2] && projvertices1[maxind1]<=projvertices2[maxind2]) { // projobj1 is inside projobj2
        return (projvertices1[minind1]-projvertices2[maxind2]);
    } else if(projvertices2[minind2]>=projvertices1[minind1] && projvertices2[minind2]<=projvertices1[maxind1] && projvertices2[maxind2]<=projvertices1[maxind1]) { // projobj2 is inside projobj1
        return (projvertices2[minind2]-projvertices1[maxind1]);
    } else {
        return NULL;
    }
}