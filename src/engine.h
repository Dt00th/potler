#include "math_utils.h"
using namespace std;

inline bool terminal = false;
inline double ltime;
// visibility settings
inline float dvsize = 160.0f;
inline bool vischeck = false;
inline bool drawv = false;
inline bool drawmidd = false;
inline bool rendernorm = false;
inline bool renderedges = false;
inline bool renderfaces = true;
inline bool flatshading = true;
inline bool renderlightv = false;
inline bool showind = true;
// world settings
inline bool collisionenabled = true;
// world vars
inline Mesh terrain;
inline vector<Object> objects;
inline vec3 lightv = {.x=1,.y=0,.z=0};

void makenormals();

void updatescreen();

void genplane(Object* destobj, double width, double height, double xang, double yang);

void update(double deltatime);

void render(double deltatime);

void handlekeys(SDL_Event event);

void loadscene();

void start();

void mainloop();