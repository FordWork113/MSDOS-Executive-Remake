#pragma once

#include <iostream>
#include "MSDOS.hpp"

extern int viewMode;
extern bool minShell;
extern bool partialView;
extern bool programView;

using namespace std;

static HWND hFileMGRWnd;
static HWND hDiskWnd;
static HWND hPathWnd;

extern bool detectFileOver(HWND hWnd);

LRESULT CALLBACK GetManagerWnd(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
void RegisterManagerClass(HINSTANCE hInstance);
void ShowFileMGRWnd(HWND hParent);
void ResizeWnd(HWND hParent);

LRESULT CALLBACK GetDiskWnd(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
void RegisterDiskClass(HINSTANCE hInstance);
void ShowDiskWnd(HWND hParent);

LRESULT CALLBACK GetPathWnd(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
void RegisterPathClass(HINSTANCE hInstance);
void ShowPathWnd(HWND hParent);

void showShBar(HWND hWnd, int viewMode);
void SetViewMode(int mode);

void InitConsole(HWND hWnd);
void update(HWND hParent);

void menu(HWND hwnd);
void menuItem(HWND hwnd, UINT item, bool stat);
void checkMenuItem(HWND hwnd, UINT item, bool stat);

void endSessionDlg(HWND hWnd);

wstring ToUpperStr(wstring s);
void adminSystemError(HWND hWnd);

//void UpdateDriveBar(HWND hParent);

void MoveSelection(int dx, int dy);
static void LayoutBar(HWND hParent, bool repaint);

void ActivateSelectedFile();