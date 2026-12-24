#pragma once
#include "MSDOS.hpp"

using namespace std;

LRESULT CALLBACK GetInfoWnd(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
void RegisterGetInfoClass(HINSTANCE hInstance);
void ShowGetInfoWnd(HWND hParent);