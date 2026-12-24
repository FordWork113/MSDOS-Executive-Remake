#include <windows.h>
#include <vector>

#include "MainWnd.hpp"
#include "Interface.hpp"
#include "FileMGR.hpp"
#include "DriveMGR.hpp"

int rowHeight = 16;
int scrollPos = 0;

int colWidth = 106;
int visibleRows = 1;
int visibleCols = 1;

int driveSpaceX;

static RECT g_pathRect = {};
static bool g_pathTracking = false; 
static bool g_pathPressed = false;

void SelectPaint(HWND hwnd, HDC hdc, const RECT& rc, int x, int y)
{
    if (!hdc) {
       return;
    }

    RECT selRect = {};
    if (viewMode == 0) {
        selRect = { x - 2, y, x + colWidth - 4, y + rowHeight };
    } else {
        selRect = { x, y, 434, y + rowHeight };
    }

    if (selRect.left < 0)          selRect.left = 0;
    if (selRect.right > rc.right)   selRect.right = rc.right;
    if (selRect.top < 0)          selRect.top = 0;
    if (selRect.bottom > rc.bottom) selRect.bottom = rc.bottom;

    if (selRect.right <= selRect.left || selRect.bottom <= selRect.top) {
        return;
    }

    InvertRect(hdc, &selRect);

    HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(0x81, 0x81, 0x81));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hBorderPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

    Rectangle(hdc, selRect.left, selRect.top, selRect.right, selRect.bottom);

    SelectObject(hdc, hOldPen);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hBorderPen);

    SetPixel(hdc, selRect.left, selRect.top, RGB(0, 0, 0));
    SetPixel(hdc, selRect.right - 1, selRect.bottom - 1, RGB(0, 0, 0));
    UNREFERENCED_PARAMETER(hwnd);
}

void PaintDirectory(HWND hwnd, HDC hdc)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    if (width <= 0 || height <= 0) return;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, width, height);
    HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

    FillRect(memDC, &rc, (HBRUSH)(COLOR_WINDOW + 1));

    HFONT font = CreateFontW(10, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"System");
    HFONT boldFont = CreateFontW(10, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"System");
    HFONT oldFont = (HFONT)SelectObject(memDC, font);

    int availHeight = rc.bottom;
    if (availHeight < rowHeight) availHeight = rowHeight;
    visibleRows = max(1, availHeight / rowHeight);

    SetBkMode(memDC, TRANSPARENT);
    COLORREF clrSelBg = RGB(0, 0, 0);
    COLORREF clrSelText = RGB(255, 255, 255);
    COLORREF clrNormText = GetSysColor(COLOR_WINDOWTEXT);
    HBRUSH hSelBrush = CreateSolidBrush(clrSelBg);
    HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(0x81, 0x81, 0x81));

    int totalFiles = (int)files.size();

    if (viewMode == 0)
    {
        int maxNameWidth = 0;
        for (const auto& file : files) {
            wstring upper = file.name;
            ToUpperStr(upper);
            SIZE sz;
            GetTextExtentPoint32W(memDC, upper.c_str(), (int)upper.length(), &sz);
            if (sz.cx > maxNameWidth) maxNameWidth = sz.cx;
        }

        colWidth = maxNameWidth + 16;
        if (colWidth < 100) colWidth = 100;
        colWidth = ((colWidth + 7) / 8) * 8;
        visibleCols = max(1, (rc.right - 8) / colWidth);

        int index = scrollPos * visibleRows;
        for (int col = 0; col < visibleCols && index < totalFiles; ++col)
        {
            int colX = 8 + col * colWidth;
            if (colX >= rc.right) break;

            for (int row = 0; row < visibleRows && index < totalFiles; ++row)
            {
                int y = row * rowHeight;
                const auto& file = files[index];

                wstring FileName = ToUpperStr(file.name);

                SetTextColor(memDC, GetSysColor(COLOR_WINDOWTEXT));
                SelectObject(memDC, file.directory ? boldFont : font);

                TextOutW(memDC, colX, y, FileName.c_str(), (int)FileName.length());

                //bool bSelected = (index >= 0 && index < (int)selectedFiles.size()) && selectedFiles[index];
                bool bSelected = (index == selectedIndex);

                if (bSelected)
                {
                    SelectPaint(hwnd, memDC, rc, colX, y);
                } else {
                    SetTextColor(memDC, clrNormText);
                }

                ++index;
            }
        }
    } else {
        visibleCols = 1;
        colWidth = rc.right - 16;

        for (int row = 0; row < visibleRows; ++row)
        {
            // maxScroll = max(0, totalFiles - visibleRows)
            int index = scrollPos + row;
            if (index < 0) continue;
            if (index >= totalFiles) break;
            int y = row * rowHeight;
            const auto& file = files[index];

            wstring name = file.name;
            wstring extension = L"";

            if (!file.directory)
            {
                size_t dot = file.name.find_last_of(L'.');
                if (dot != wstring::npos && dot > 0)
                {
                    name = file.name.substr(0, dot);
                    extension = file.name.substr(dot);
                }
            }

            name = ToUpperStr(name);
            extension = ToUpperStr(extension);


            /*const wchar_t end[3] = L"~1";
            
            if (name.length() > 7) {
                name = name.substr(0, 6) + end;
            }

            if (extension.length() > 8) {
                extension = extension.substr(0, 7) + end;
            }*/

            wchar_t nameCol[MAX_PATH];
            swprintf_s(nameCol, L"%-10s", name.c_str());

            wchar_t info[MAX_PATH];
            //wstring info = GetFileInfoString();
            if (file.directory)
            {
                swprintf_s(info, L"<DIR>");
            } else {
                uint64_t size = 0;
                SYSTEMTIME date = {}, time = {};
                GetFileSize(file.name, &size);
                GetFileDate(file.name, &date);
                GetFileTime(file.name, &time);

                int hour12 = 12;
                const wchar_t* ampm = L"am";
                FormatTime(time.wHour, time.wMinute, hour12, ampm);

                swprintf_s(info, L"%-4s %7llu  %02d/%02d/%02d  %02d:%02d%s",
                    extension.c_str(),
                    size,
                    date.wDay, date.wMonth, date.wYear % 100,
                    hour12, time.wMinute, ampm);
            }

            SetTextColor(memDC, GetSysColor(COLOR_WINDOWTEXT));

            SelectObject(memDC, boldFont);
            int nameLen = (int)wcslen(nameCol);
            TextOutW(memDC, 8, y, nameCol, nameLen);

            SIZE szName = {};
            GetTextExtentPoint32W(memDC, nameCol, nameLen, &szName);

            SelectObject(memDC, font);
            TextOutW(memDC, 8 + szName.cx, y, info, (int)wcslen(info));

            /*if (!info.empty()) {
                 TextOutW(memDC, 8 + szName.cx, y, info.c_str(), (int)info.length());
            }*/

            //bool bSelected = (index >= 0 && index < (int)selectedFiles.size()) && selectedFiles[index];
            bool bSelected = (index == selectedIndex);

            if (bSelected)
            {
                SelectPaint(hwnd, memDC, rc, 6, y);
            } else {
                SetTextColor(memDC, clrNormText);
            }
        }
    }

    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

    static int prevColWidth = 0;
    if (colWidth != prevColWidth) {
        prevColWidth = colWidth;
        detectFileOver(hwnd);
    }

    DeleteObject(hBorderPen);
    DeleteObject(hSelBrush);
    SelectObject(memDC, oldFont);
    DeleteObject(font);
    DeleteObject(boldFont);

    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);

}

void PaintDrive(HWND hwnd, HDC hdc) {
    if (dskList.empty()) {
        GetDrive();
    }

    RECT rc = {};
    GetClientRect(hwnd, &rc);
    int maxWidth = (rc.right > 0) ? rc.right : 200;

    wchar_t currentDrive = L'\0';
    if (!dirPath.empty() && dirPath.length() >= 2 && dirPath[1] == L':') {
        currentDrive = towupper(dirPath[0]);
    }

    HFONT hFont = (HFONT)GetStockObject(SYSTEM_FONT);
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    const int startX = 7;
    const int lineHeight = 22;
    driveSpaceX = startX;
    int y = 4;
    int spacing = 12;

    for (wchar_t driveLetter : dskList) {
        wchar_t szDrive[2] = { driveLetter, L'\0' };
        SIZE textSize = {};
        GetTextExtentPoint32W(hdc, szDrive, 1, &textSize);

        int itemWidth = textSize.cx + 40 + (2 * 3);
        if (driveSpaceX > startX && (driveSpaceX + itemWidth) > maxWidth) {
            driveSpaceX = startX;
            y += lineHeight;
        }

        bool bSelected = (driveLetter == currentDrive);
        PaintDriveIcon(hdc, driveSpaceX, y, driveLetter, bSelected);

        driveSpaceX += itemWidth + spacing;
    }

    SelectObject(hdc, hOldFont);
}

void PaintDriveIcon(HDC hdc, int x, int y, wchar_t driveLetter, bool bSelected)
{
    const int iconWidth = 40;
    const int iconHeight = 16;
    const int padding = 2;

    int oldBkMode = SetBkMode(hdc, TRANSPARENT);
    COLORREF oldTextColor = GetTextColor(hdc);

    COLORREF fg = GetSysColor(COLOR_WINDOWTEXT);

    HPEN   hFgPen = CreatePen(PS_SOLID, 1, fg);
    HBRUSH hFgBrush = CreateSolidBrush(fg);

    HPEN   hOldPen = (HPEN)SelectObject(hdc, hFgPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

    wchar_t szDrive[2] = { driveLetter, L'\0' };
    SIZE textSize = {};
    GetTextExtentPoint32W(hdc, szDrive, 1, &textSize);

    int totalWidth = textSize.cx + iconWidth + (padding * 3);
    int totalHeight = iconHeight + (padding * 2);
    RECT rectTotal = { x, y, x + totalWidth, y + totalHeight };

    SetTextColor(hdc, fg);
    TextOutW(hdc, x + padding, y + padding, szDrive, 1);

    int iconX = x + textSize.cx + (padding * 2);
    int iconY = y + padding;

    RECT rectIcon = { iconX, iconY, iconX + iconWidth, iconY + iconHeight };
    FrameRect(hdc, &rectIcon, hFgBrush);

    int midY = iconY + (iconHeight / 2);
    MoveToEx(hdc, iconX + 3, midY, NULL);
    LineTo(hdc, iconX + iconWidth - 3, midY);

    int latchW = 7, latchH = 3;
    int latchX = iconX + (iconWidth - latchW) / 2;
    int latchY = midY - (latchH / 2);
    RECT rectLatch = { latchX, latchY, latchX + latchW, latchY + latchH };
    FillRect(hdc, &rectLatch, hFgBrush);

    if (bSelected) {
        InvertRect(hdc, &rectTotal);
    }

    SetTextColor(hdc, oldTextColor);
    SetBkMode(hdc, oldBkMode);
    SelectObject(hdc, hOldPen);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hFgPen);
    DeleteObject(hFgBrush);
}

int GetFileIndex(int x, int y) {
    if (y < 0) return -1;

    int relY = y + scrollPos;
    if (relY < 0) return -1;

    int row = relY / rowHeight;
    if (row < 0 || row >= visibleRows) return -1;

    int index = -1;
    if (viewMode == 0) {
        int col = (x - 8) / colWidth;
        if (col < 0 || col >= visibleCols) return -1;
        index = (scrollPos + col) * visibleRows + row;
    }
    else {

        if (x < 6 || x > colWidth + 10) return -1;
        index = scrollPos + row; // + (scrollPos / rowHeight)
    }

    if (index < 0 || index >= (int)files.size()) return -1;
    return index;
}

void PaintPath(HWND hwnd, HDC hdc) {
    SetRectEmpty(&g_pathRect);
    if (dirPath.empty()) {
        return;
    }

    wchar_t currentDrive = L'\0';
    if (dirPath.length() >= 2 && dirPath[1] == L':') {
        currentDrive = towupper(dirPath[0]);
    }

    HFONT hFont = (HFONT)SelectObject(hdc, GetStockObject(SYSTEM_FONT));

    WCHAR volumeName[MAX_PATH] = { 0 };
    WCHAR rootPath[4] = { currentDrive, L':', L'\\', L'\0' };

    BOOL success = GetVolumeInformationW(
        rootPath, volumeName, ARRAYSIZE(volumeName),
        NULL, NULL, NULL, NULL, 0);

    wstring prefix = wstring(1, currentDrive) + L":";
    if (success && volumeName[0]) {
        for (wchar_t* p = volumeName; *p; ++p)
            *p = towupper(*p);
        prefix += volumeName;
    }

    prefix += L" ";

    wstring relPath = dirPath;
    if (relPath.length() >= 2 && relPath[1] == L':') {
        relPath = relPath.substr(2);
        for (auto& ch : relPath) {
            ch = towupper(ch);
        }
    }

    if (partialView && !currentFilter.empty() && currentFilter != L"*.*") {
        if (relPath.empty() || relPath.back() != L'\\') {
            relPath += L"\\";
        }
        currentFilter = ToUpperStr(currentFilter);
        relPath += currentFilter;
    }

    const int y = 6;

    SIZE szPrefix = {}, szPath = {};
    GetTextExtentPoint32W(hdc, prefix.c_str(), (int)prefix.length(), &szPrefix);
    GetTextExtentPoint32W(hdc, relPath.c_str(), (int)relPath.length(), &szPath);

    int pathX = szPrefix.cx;
    g_pathRect = { pathX - 1, y, pathX + szPath.cx + 1, y + szPath.cy };

    SetBkMode(hdc, TRANSPARENT);

    SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
    TextOutW(hdc, 0, y, prefix.c_str(), (int)prefix.length());
    TextOutW(hdc, pathX, y, relPath.c_str(), (int)relPath.length());

    if (g_pathPressed) {
        InvertRect(hdc, &g_pathRect);
    }

    SelectObject(hdc, hFont);
}

static void InvalidatePathRect(HWND hwnd) {
    RECT r = g_pathRect;
    InflateRect(&r, 2, 2);
    InvalidateRect(hwnd, &r, TRUE);
}

bool PathMouseDown(HWND hwnd, int x, int y) {
    POINT pt = { x, y };
    if (IsRectEmpty(&g_pathRect) || !PtInRect(&g_pathRect, pt))
        return false;

    g_pathTracking = true;
    g_pathPressed = true;
    SetCapture(hwnd);
    InvalidatePathRect(hwnd);
    return true;
}

bool PathMouseMove(HWND hwnd, int x, int y) {
    if (!g_pathTracking)
        return false;

    POINT pt = { x, y };
    bool inside = PtInRect(&g_pathRect, pt) != FALSE;
    if (inside != g_pathPressed) {
        g_pathPressed = inside;
        InvalidatePathRect(hwnd);
    }
    return true;
}

bool PathMouseUp(HWND hwnd, int x, int y) {
    if (!g_pathTracking) {
        return false;
    }

    bool press = g_pathPressed; 
    g_pathTracking = false;
    g_pathPressed = false;
    ReleaseCapture();

    InvalidatePathRect(hwnd);
    UpdateWindow(hwnd);

    if (press) {
        SendMessageW(
            GetParent(hwnd),
            WM_COMMAND,
            MAKEWPARAM(CHDIR, 0),
            0
        );
    }

    return true;
}

void PathCaptureLost(HWND hwnd) {
    if (g_pathTracking) {
        g_pathTracking = false;
        g_pathPressed = false;
        InvalidatePathRect(hwnd);
    }
}

void GenerateDiskForm(HWND hWnd, LPCWSTR disk, int id, int x, bool start) {
    RECT rcDl = { x, 22, x + 20, 22 + 12 };
    MapDialogRect(hWnd, &rcDl);

    wchar_t label[4] = { L'&', disk[0], L'\0' };

    DWORD style = WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON;
    if (start) {
        style |= WS_GROUP | WS_TABSTOP;
    }

    HWND hRadio = CreateWindowExW(
        0,
        L"Button",
        label,
        style,
        rcDl.left,
        rcDl.top,
        rcDl.right - rcDl.left,
        rcDl.bottom - rcDl.top,
        hWnd,
        (HMENU)(INT_PTR)id,
        GetModuleHandle(NULL),
        NULL
    );

    HFONT hDlgFont = (HFONT)SendMessageW(hWnd, WM_GETFONT, 0, 0);
    if (hRadio && hDlgFont) {
        SendMessageW(hRadio, WM_SETFONT, (WPARAM)hDlgFont, TRUE);
    }
}