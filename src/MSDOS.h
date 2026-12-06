#pragma once
#include <stdio.h>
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

bool EndSession();

void setVersion();
void SetLICENSE();
bool RunAdmin();

#ifdef _DEBUG
#define DBG_PRINT(fmt, ...)  printf(fmt, ##__VA_ARGS__)
#define DBG_WPRINT(fmt, ...) wprintf(fmt, ##__VA_ARGS__)
#else
#define DBG_PRINT(fmt, ...)  ((void)0)
#define DBG_WPRINT(fmt, ...) ((void)0)
#endif