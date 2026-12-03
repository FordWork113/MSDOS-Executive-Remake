#pragma once
#include <iostream>

#include "shstring.h"
#include "shmenu.h"

#include "DIALOG.H"

#include "FileMGR.h"
#include "MemMGR.h"
#include "DriveMGR.h"
#include "Print.h"
#include "Interface.h"

using namespace std;

extern LPCWSTR verBuild;
extern LPCWSTR devStage;
extern LPCWSTR LICENSE;

extern bool debugMode;
bool EndSession();

void setVersion();
void SetLICENSE();
bool RunAdmin();