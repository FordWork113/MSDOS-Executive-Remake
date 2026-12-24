#pragma once

#include "framework.h"
#include "MSDOS.hpp"

extern wstring dskList;
extern wchar_t selectedDrive;

wstring GetDrive();
void HandleDriveClick(HWND hWnd, int x, int y);
static bool ChangeDrive(HWND hWnd, wchar_t drive);
bool SetVolumeName(const wchar_t* drive, const wchar_t* name);
bool GetVolumeName(HWND hDlg, int idControl);
bool FormatDrive(HWND HWnd, int drive);

int CalcDiskBarHeight(HWND hWnd, int h);
int CalcDiskBarWidth(HWND hWnd);
bool CheckDrives(HWND hParent);