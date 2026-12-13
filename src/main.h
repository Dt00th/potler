#pragma once
#include "math_utils.h"
#include <string>
#include <iostream>
#include <fstream>
using namespace std;

vector<string> findobjs();

int readobj(string path, Object* destobj, double size);