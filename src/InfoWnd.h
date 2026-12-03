#pragma once
#ifndef INFOWND

#include "MSDOS.h"

using namespace std;

LRESULT CALLBACK GetInfoWnd(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
void RegisterGetInfoClass(HINSTANCE hInstance);
void ShowGetInfoWnd(HWND hParent);

#endif