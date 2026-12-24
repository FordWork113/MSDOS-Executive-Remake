#include <Shlobj.h>
#include <windows.h>
#include <stdio.h>

#include "MSDOS.hpp"
#include "MainWnd.hpp"
#include "MsgHandler.hpp"
#include "DriveMGR.hpp"

const int startX = 7;
const int spacing = 12;

wstring dskList;
wchar_t selectedDrive = L'\0';
static DWORD lastDrive = 0;

wstring GetDrive() {
    dskList.clear();
    DWORD DSK = GetLogicalDrives();

    for (char i = 0; i < 26; i++) {
        if (DSK & (1 << i)) {
            dskList += (wchar_t)(L'A' + i);
        }
    }

    return dskList;
}

static bool ChangeDrive(HWND hWnd, wchar_t drive)
{
    if (drive < L'A' || drive > L'Z') {
        return false;
    }

    wchar_t path[4] = { drive, L':', L'\\', L'\0' };
    wchar_t driveStr[3] = { drive, L':', L'\0' };

    while (!SetCurrentDirectoryW(path))
    {
        int result = MessageDefaultRes(
            EREADDRIVE,
            MB_RETRYCANCEL,
            MB_ICONERROR,
            nullptr,
            driveStr,
            hWnd
        );

        if (result != IDRETRY) {
            return false;
        }
    }
    return true;
}

void HandleDriveClick(HWND hWnd, int x, int y)
{
    const int PANEL_TOP = 4;
    const int PANEL_HEIGHT = 22;

    if (y < PANEL_TOP || y > PANEL_TOP + PANEL_HEIGHT) {
        return;
    }

    if (dskList.empty()) {
        GetDrive();
    }

    const int startX = 7;
    const int spacing = 12;
    const int iconWidth = 40;
    const int padding = 2;

    HDC hdc = GetDC(hWnd);
    HFONT hFont = (HFONT)GetStockObject(SYSTEM_FONT);
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    int curX = startX;
    wchar_t clickedDrive = L'\0';

    for (wchar_t driveLetter : dskList)
    {
        wchar_t szDrive[2] = { driveLetter, L'\0' };
        SIZE textSize = {};
        GetTextExtentPoint32W(hdc, szDrive, 1, &textSize);

        // totalWidth = textSize.cx + iconWidth + (padding * 3)
        int itemWidth = textSize.cx + iconWidth + (padding * 3);

        if (x >= curX && x < curX + itemWidth)
        {
            clickedDrive = driveLetter;
            break;
        }

        curX += itemWidth + spacing;
    }

    SelectObject(hdc, hOldFont);
    ReleaseDC(hWnd, hdc);

    if (clickedDrive == L'\0') {
        return;
    }

    wchar_t newPath[4] = { clickedDrive, L':', L'\\', L'\0' };

    if (ChangeDrive(hWnd, clickedDrive))
    {
        GetDrive();
        update(GetParent(hWnd));
    }

    update(hWnd);
}

bool SetVolumeName(const wchar_t* drive, const wchar_t* name) {
    if (!drive || !drive[0]) {
        return false;
    }

    if (!SetVolumeLabelW(drive, name))
    {
        return false;
    }

    return true;
}

bool GetVolumeName(HWND hDlg, int idControl)
{
    if (dirPath.length() < 2 || dirPath[1] != L':')
        return false;

    wchar_t currentDrive = towupper(dirPath[0]);

    WCHAR rootPath[4] = {
        currentDrive, L':', L'\\', L'\0'
    };

    WCHAR volumeName[MAX_PATH] = {};

    BOOL success = GetVolumeInformationW(
        rootPath,
        volumeName,
        ARRAYSIZE(volumeName),
        NULL,
        NULL,
        NULL,
        NULL,
        0
    );

    for (auto& ch : volumeName)
        ch = towupper(ch);

    if (success)
    {
        SetDlgItemTextW(hDlg, idControl, volumeName);
        return true;
    }

    return false;
}

bool FormatDrive(HWND HWnd, int drive) {
    SHFormatDrive(HWnd, drive, SHFMT_ID_DEFAULT, SHFMT_OPT_FULL);
    return true;
}

int CalcDiskBarHeight(HWND hWnd, int h)
{
    if (dskList.empty()) {
        GetDrive();
    }

    if (h <= 0) {
        h = 100;
    }

    HDC hdc = GetDC(hWnd);
    HFONT hFont = (HFONT)GetStockObject(SYSTEM_FONT);
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    const int startY = 4;
    const int lineHeight = 22;

    int curX = startX;
    int curY = startY;

    for (wchar_t driveLetter : dskList) {
        wchar_t szDrive[2] = { driveLetter, L'\0' };
        SIZE textSize = {};
        GetTextExtentPoint32W(hdc, szDrive, 1, &textSize);

        int itemWidth = textSize.cx + 40 + (2 * 3);
        if (curX > startX && (curX + itemWidth) > h) {
            curX = startX;
            curY += lineHeight;
        }

        curX += itemWidth + spacing;
    }

    SelectObject(hdc, hOldFont);
    ReleaseDC(hWnd, hdc);

    return curY + lineHeight + 2;
}

int CalcDiskBarWidth(HWND hWnd) {
    if (dskList.empty()) {
        GetDrive();
    }

    const int iconWidth = 40;
    const int padding = 2;

    HDC hdc = GetDC(hWnd);
    HFONT hFont = (HFONT)GetStockObject(SYSTEM_FONT);
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    int curX = startX;
    for (wchar_t driveLetter : dskList) {
        wchar_t szDrive[2] = { driveLetter, L'\0' };
        SIZE textSize = {};
        GetTextExtentPoint32W(hdc, szDrive, 1, &textSize);

        int itemWidth = textSize.cx + iconWidth + (padding * 3);
        curX += itemWidth + spacing;
    }

    SelectObject(hdc, hOldFont);
    ReleaseDC(hWnd, hdc);

    int totalWidth = (dskList.empty()) ? 60 : (curX - spacing + startX);
    return totalWidth;
}

bool CheckDrives(HWND hParent) {
    DWORD current = GetLogicalDrives();
    if (current == lastDrive) {
        return false;
    }

    lastDrive = current;

    DWORD addedDrives = current & ~lastDrive;
    GetDrive();

    /*if (hDiskWnd && IsWindow(hDiskWnd)) {
       UpdateDriveBar(hDiskWnd);
    }*/

    /*if (hParent && IsWindow(hParent)) {
        ResizeWnd(hParent);
    }*/

    if (addedDrives != 0) {
        for (int i = 0; i < 26; i++) {
            if (addedDrives & (1 << i)) {
                wchar_t newDrive = (wchar_t)(L'A' + i);
                DBG_PRINT("Drives detected: %c:\\\n", (char)newDrive);
            }
        }
    }

    return true;
}