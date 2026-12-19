#include "math_utils.h"
using namespace std;

inline bool terminal = false;
inline double ltime;

void makenormals();

void updatescreen();

void genplane(Object* destobj, double width, double height, double xang, double yang);

void update(double deltatime);

void render(double deltatime);

void handlekeys(SDL_Event event);

void init();

void start();

void mainloop();