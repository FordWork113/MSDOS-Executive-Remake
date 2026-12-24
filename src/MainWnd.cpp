#include <windowsx.h>

#include "MSDOS.hpp"
#include "SHSTRING.h"
#include "MsgHandler.hpp"
#include "FileMGR.hpp"
#include "Interface.hpp"

int viewMode;

static HWND hFileMGRWnd = NULL;
static HWND hDiskWnd = NULL;
static HWND hPathWnd = NULL;
static LPCWSTR windowClass = L"FileManagerWindow";
static LPCWSTR diskClass = L"DiskBar";
static LPCWSTR pathClass = L"PathBar";

constexpr int HEIGHTW = 29;

void update(HWND hParent);
void showShBar(HWND hWnd, int viewMode);
void menuItem(HWND hwnd, UINT item, bool stat);
bool detectFileOver(HWND hWnd);
void HandleScroll(HWND hWnd, int barType, WPARAM wParam);
static void LayoutBar(HWND hParent, bool repaint);

LRESULT CALLBACK GetManagerWnd(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        ShowScrollBar(hWnd, SB_BOTH, FALSE);
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        PaintDirectory(hWnd, hdc);

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN:
    {
        int x = GET_X_LPARAM(lParam);
        int y = GET_Y_LPARAM(lParam);
        HandleFileListClick(hWnd, x, y);
        return 0;
    }

    case WM_LBUTTONDBLCLK:
    {
        int x = GET_X_LPARAM(lParam);
        int y = GET_Y_LPARAM(lParam);
        HandleFileClick(hWnd, x, y);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_HSCROLL:
        if (viewMode == 0) {
            HandleScroll(hWnd, SB_HORZ, wParam);
        }
        return 0;

    case WM_VSCROLL:
        if (viewMode != 0) {
            HandleScroll(hWnd, SB_VERT, wParam);
        }
        return 0;

    case WM_MOUSEWHEEL:
    {
        int zDelta = GET_WHEEL_DELTA_WPARAM(wParam);
        int barType = (viewMode == 0) ? SB_HORZ : SB_VERT;
        UINT scrollMsg = (viewMode == 0) ? WM_HSCROLL : WM_VSCROLL;

        int steps = (viewMode == 0) ? 1 : 3;
        WPARAM dir = (zDelta > 0) ? SB_LINELEFT : SB_LINERIGHT;

        for (int i = 0; i < steps; ++i) {
            SendMessageW(hWnd, scrollMsg, dir, 0);
        }
        return 0;
    }

    case WM_SIZE:
        detectFileOver(hWnd);
        InvalidateRect(hWnd, NULL, TRUE);
        return 0;

    case WM_CLOSE:
        DestroyWindow(hWnd);
        return 0;

    case WM_DESTROY:
        hFileMGRWnd = NULL;
        return 0;
    }

    return DefWindowProcW(hWnd, message, wParam, lParam);
}

void RegisterManagerClass(HINSTANCE hInstance)
{
    WNDCLASSW wc = {};

    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = GetManagerWnd;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = windowClass;

    RegisterClassW(&wc);
}

void ShowFileMGRWnd(HWND hParent)
{

    if (hFileMGRWnd && IsWindow(hFileMGRWnd))
    {
        SetForegroundWindow(hFileMGRWnd);
        return;
    }

    RECT rc;
    GetClientRect(hParent, &rc);

    HWND hFileManager = CreateWindowExW(
        0,
        windowClass,
        L"File Manager",
        WS_CHILD | WS_VISIBLE | WS_HSCROLL | WS_VSCROLL,
        0, HEIGHTW,
        rc.right, rc.bottom - HEIGHTW,
        hParent,
        NULL,
        GetModuleHandle(NULL),
        NULL
    );

    if (!hFileManager)
    {
        DWORD err = GetLastError();
        wchar_t buf[64];
        wsprintfW(buf, L"CreateWindow failed: %lu", err);
        MessageBoxW(hParent, buf, L"Error", MB_OK | MB_ICONERROR);
    }

    hFileMGRWnd = hFileManager;
    detectFileOver(hFileMGRWnd);
}

void ResizeWnd(HWND hParent)
{
    LayoutBar(hParent, true);
}

void showShBar(HWND hWnd, int mode) {
    if (mode == 0) {
        ShowScrollBar(hWnd, SB_HORZ, TRUE);
        ShowScrollBar(hWnd, SB_VERT, FALSE);
    } else {
        ShowScrollBar(hWnd, SB_VERT, TRUE);
        ShowScrollBar(hWnd, SB_HORZ, FALSE);
    }
}

void SetViewMode(int mode)
{
    viewMode = mode;
    scrollPos = 0;

    if (hFileMGRWnd && IsWindow(hFileMGRWnd)) {
        detectFileOver(hFileMGRWnd);
        InvalidateRect(hFileMGRWnd, NULL, FALSE);
    }
}

LRESULT CALLBACK GetDiskWnd(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        PaintDrive(hWnd, hdc);

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN:
    {
        int x = GET_X_LPARAM(lParam);
        int y = GET_Y_LPARAM(lParam);
        HandleDriveClick(hWnd, x, y);
        return 0;
    }

    case WM_SIZE:
        InvalidateRect(hWnd, NULL, TRUE);
        return 0;

    case WM_CLOSE:
        DestroyWindow(hWnd);
        return 0;

    case WM_DESTROY:
        hDiskWnd = NULL;
        return 0;
    }

    return DefWindowProcW(hWnd, message, wParam, lParam);
}

void RegisterDiskClass(HINSTANCE hInstance)
{
    WNDCLASSW wc = {};

    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = GetDiskWnd;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = diskClass;

    RegisterClassW(&wc);
}

void ShowDiskWnd(HWND hParent)
{

    if (hDiskWnd && IsWindow(hDiskWnd))
    {
        SetForegroundWindow(hDiskWnd);
        return;
    }

    RECT rc;
    GetClientRect(hParent, &rc);

    int x = 0;
    int y = 0;

    int width = CalcDiskBarWidth(hParent);

    HWND hDisk = CreateWindowExW(
        0,
        diskClass,
        L"Disk Bar",
        WS_CHILD | WS_VISIBLE,
        x, y,
        width,
        HEIGHTW,
        hParent,
        NULL,
        GetModuleHandle(NULL),
        NULL
    );

    if (!hDisk)
    {
        DWORD err = GetLastError();
        wchar_t buf[64];
        wsprintfW(buf, L"CreateWindow failed: %lu", err);
        MessageBoxW(hParent, buf, L"Error", MB_OK | MB_ICONERROR);
    }

    hDiskWnd = hDisk;
}

LRESULT CALLBACK GetPathWnd(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        PaintPath(hWnd, hdc);

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_LBUTTONDOWN:
    {
        int x = GET_X_LPARAM(lParam);
        int y = GET_Y_LPARAM(lParam);

        if (PathMouseDown(hWnd, x, y))
            return 0;

        return 0;
    }

    case WM_LBUTTONDBLCLK:
    {
        int x = GET_X_LPARAM(lParam);
        int y = GET_Y_LPARAM(lParam);

        if (PathMouseDown(hWnd, x, y))
            return 0;

        return 0;
    }

    case WM_MOUSEMOVE:
        if (PathMouseMove(hWnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)))
            return 0;
        return DefWindowProc(hWnd, message, wParam, lParam);

    case WM_LBUTTONUP:
        if (PathMouseUp(hWnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)))
            return 0;
        return DefWindowProc(hWnd, message, wParam, lParam);

    case WM_CAPTURECHANGED:
        PathCaptureLost(hWnd);
        return 0;


    case WM_SIZE:
        InvalidateRect(hWnd, NULL, TRUE);
        return 0;

    case WM_CLOSE:
        DestroyWindow(hWnd);
        return 0;

    case WM_DESTROY:
        hPathWnd = NULL;
        return 0;
    }

    return DefWindowProcW(hWnd, message, wParam, lParam);
}

void RegisterPathClass(HINSTANCE hInstance)
{
    WNDCLASSW wc = {};

    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = GetPathWnd;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = pathClass;

    RegisterClassW(&wc);
}

void ShowPathWnd(HWND hParent)
{

    if (hPathWnd && IsWindow(hPathWnd))
    {
        SetForegroundWindow(hPathWnd);
        return;
    }

    RECT rc;
    GetClientRect(hParent, &rc);

    int x = 0;
    int y = 0;

    int width = CalcDiskBarWidth(hDiskWnd ? hDiskWnd : hParent);

    HWND hPath = CreateWindowExW(
        0,
        pathClass,
        L"Path Bar",
        WS_CHILD | WS_VISIBLE,
        width, 0,
        max(0, (int)rc.right - width), HEIGHTW,
        hParent,
        NULL,
        GetModuleHandle(NULL),
        NULL
    );

    if (!hPath)
    {
        DWORD err = GetLastError();
        wchar_t buf[64];
        wsprintfW(buf, L"CreateWindow failed: %lu", err);
        MessageBoxW(hParent, buf, L"Error", MB_OK | MB_ICONERROR);
    }

    hPathWnd = hPath;
}

void update(HWND hParent)
{
    ReadDirectory();

    if (hParent != NULL) {
        InvalidateRect(hParent, NULL, TRUE);
    }

    if (hDiskWnd && IsWindow(hDiskWnd)) {
        InvalidateRect(hDiskWnd, NULL, TRUE);
    }

    if (hPathWnd && IsWindow(hPathWnd)) {
        InvalidateRect(hPathWnd, NULL, TRUE);
    }

    if (hFileMGRWnd && IsWindow(hFileMGRWnd)) {
        detectFileOver(hFileMGRWnd);
        InvalidateRect(hFileMGRWnd, NULL, TRUE);
    }
}

/*void UpdateDriveBar(HWND hParent)
{
    int diskW = CalcDiskBarWidth(hDiskWnd ? hDiskWnd : hParent);

    RECT rc;
    GetClientRect(hParent, &rc);

    if (hDiskWnd && IsWindow(hDiskWnd)) {
        MoveWindow(hDiskWnd, 0, 0, diskW, HEIGHTW, FALSE);
        InvalidateRect(hDiskWnd, NULL, TRUE);
        UpdateWindow(hDiskWnd);
    }

    if (hPathWnd && IsWindow(hPathWnd)) {
        MoveWindow(hPathWnd, diskW, 0, max(0, (int)rc.right - diskW), HEIGHTW, FALSE);
        InvalidateRect(hPathWnd, NULL, TRUE);
        UpdateWindow(hPathWnd);
    }
}*/

void menuItem(HWND hwnd, UINT item, bool stat) {
    HMENU hMenu = GetMenu(hwnd);
    UINT state;

    if (stat) {
        state = MF_ENABLED;
    } else {
        state = MF_GRAYED;
    }

    EnableMenuItem(
        hMenu,
        item,
        state
    );
}

void checkMenuItem(HWND hwnd, UINT item, bool stat)
{
    HMENU hMenu = GetMenu(hwnd);
    UINT state;

    if (stat) {
        state = MF_CHECKED;
    } else {
        state = MF_UNCHECKED;
    }

    CheckMenuItem(
        hMenu,
        item,
        state
    );
}

void menu(HWND hwnd) {
    menuItem(hwnd, FCOPY, FALSE);
    checkMenuItem(hwnd, SSHORT, TRUE);
    checkMenuItem(hwnd, SALL, TRUE);
    checkMenuItem(hwnd, SNAME, TRUE);
}

void endSessionDlg(HWND hWnd) {
    WCHAR title[256];
    WCHAR text[256];

    LoadStringW(
        nullptr,
        MENDMSG,
        title,
        ARRAYSIZE(title)
    );

    LoadStringW(
        nullptr,
        MENDSESSION,
        text,
        ARRAYSIZE(text)
    );

    int result = MessageBoxW(hWnd,
        title,
        text,
        MB_OKCANCEL |
        MB_ICONWARNING |
        MB_DEFBUTTON1 |
        MB_APPLMODAL);

    switch (result) {

    case IDOK:
        if (!EndSession()) {
            MessageDefault(L"End session failed: " + GetLastError(), MB_OK, MB_ICONERROR, L"Error", hWnd);
        }

        break;
    case IDCANCEL:
        break;
    }
}

wstring ToUpperStr(wstring s)
{
    for (auto& ch : s) ch = towupper(ch);
    return s;
}

void adminSystemError(HWND hWnd) {
    MessageDefaultRes(EADMSYS, MB_OK, MB_ICONWARNING, nullptr, nullptr, hWnd);
}

bool detectFileOver(HWND hWnd) {
    if (!hWnd || !IsWindow(hWnd)) {
        return false;
    }

    RECT rc;
    GetClientRect(hWnd, &rc);

    int rows = max(1, rc.bottom / rowHeight);
    int totalFiles = (int)files.size();
    bool isOverflow = false;

    if (viewMode == 0) {
        int safeColWidth = (colWidth > 0) ? colWidth : 106;
        int visibleColsCount = max(1, (rc.right - 8) / safeColWidth);
        int totalCols = (totalFiles + rows - 1) / rows;

        int maxScrollPos = max(0, totalCols - visibleColsCount);
        if (scrollPos > maxScrollPos) scrollPos = maxScrollPos;

        isOverflow = (totalCols > visibleColsCount);

        if (isOverflow) {
            ShowScrollBar(hWnd, SB_VERT, FALSE);
            ShowScrollBar(hWnd, SB_HORZ, TRUE);

            SCROLLINFO si = {};
            si.cbSize = sizeof(si);
            si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
            si.nMin = 0;
            si.nMax = max(0, totalCols - 1);
            si.nPage = visibleColsCount;
            si.nPos = scrollPos;
            SetScrollInfo(hWnd, SB_HORZ, &si, TRUE);
            DBG_PRINT("FILES OVER SCREEN\n");
        } else {
            scrollPos = 0;
            ShowScrollBar(hWnd, SB_BOTH, FALSE);
        }
    } else {
        isOverflow = (totalFiles > rows);

        int safeColWidth = (colWidth > 0) ? colWidth : 106;
        int visibleColsCount = max(1, (rc.right - 8) / safeColWidth);
        int totalCols = (totalFiles + rows - 1) / rows;
        int maxScrollPos = max(0, totalCols - visibleColsCount);
        if (scrollPos > maxScrollPos) scrollPos = maxScrollPos;

        if (isOverflow) {
            ShowScrollBar(hWnd, SB_HORZ, FALSE);
            ShowScrollBar(hWnd, SB_VERT, TRUE);

            SCROLLINFO si = {};
            si.cbSize = sizeof(si);
            si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
            si.nMin = 0;
            si.nMax = max(0, totalFiles - 1);
            si.nPage = rows;
            si.nPos = scrollPos;
            SetScrollInfo(hWnd, SB_VERT, &si, TRUE);
            DBG_PRINT("FILES OVER SCREEN\n");
        } else {
            scrollPos = 0;
            ShowScrollBar(hWnd, SB_BOTH, FALSE);
        }
    }

    RedrawWindow(hWnd, NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW);

    return isOverflow;
}

void HandleScroll(HWND hWnd, int barType, WPARAM wParam) {
    SCROLLINFO si = {};
    si.cbSize = sizeof(si);
    si.fMask = SIF_ALL;
    if (!GetScrollInfo(hWnd, barType, &si)) {
        return;
    }

    int pos = si.nPos;

    switch (LOWORD(wParam)) {
    case SB_LINELEFT:
        pos -= 1;
        break;
    case SB_LINERIGHT:
        pos += 1;
        break;
    case SB_PAGELEFT:
        pos -= (int)si.nPage;
        break;
    case SB_PAGERIGHT:
        pos += (int)si.nPage;
        break;
    case SB_THUMBTRACK:
        pos = si.nTrackPos;
        break;
    case SB_TOP:
        pos = si.nMin;
        break;
    case SB_BOTTOM:
        pos = si.nMax;
        break;
    default:
        return;
    }

    int maxScrollPos = max(0, si.nMax - (int)si.nPage + 1);
    if (pos < si.nMin) pos = si.nMin;
    if (pos > maxScrollPos) pos = maxScrollPos;

    if (pos != si.nPos) {
        si.fMask = SIF_POS;
        si.nPos = pos;
        SetScrollInfo(hWnd, barType, &si, TRUE);

        scrollPos = pos;
        InvalidateRect(hWnd, NULL, FALSE);
    }
}

void MoveSelection(int dx, int dy)
{
    int totalFiles = (int)files.size();
    if (totalFiles <= 0) {
        return;
    }

    int rows = max(1, visibleRows);
    int current = (selectedIndex < 0) ? 0 : selectedIndex;
    int target = current;

    if (dx != 0) {
        if (viewMode == 0) {
            int curCol = current / rows;
            int curRow = current % rows;
            int totalCols = (totalFiles + rows - 1) / rows;
            int nextCol = curCol + dx;

            if (nextCol < 0) {
                nextCol = 0;
            }
            else if (nextCol >= totalCols) {
                nextCol = totalCols - 1;
            }

            target = nextCol * rows + curRow;
            if (target >= totalFiles) {
                target = totalFiles - 1;
            }
        }
    }
    else if (dy != 0) {
        target = current + dy;
    }

    if (target < 0) {
        target = 0;
    }
    else if (target >= totalFiles) {
        target = totalFiles - 1;
    }

    int step = (target >= current) ? 1 : -1;
    for (int i = current; i != target; i += step) {
        selectedIndex = i + step;
    }

    if (hFileMGRWnd && IsWindow(hFileMGRWnd)) {
        //SelectTest(selectedIndex, TRUE);
        InvalidateRect(hFileMGRWnd, NULL, FALSE);
    }
}

static void LayoutBar(HWND hParent, bool repaint)
{
    RECT rc;
    GetClientRect(hParent, &rc);

    int width = max(0, (int)rc.right);
    int height = max(0, (int)rc.bottom);

    int singleLineW = CalcDiskBarWidth(hDiskWnd ? hDiskWnd : hParent);
    bool wrapDrives = (width > 0 && singleLineW > width);

    int diskW = wrapDrives ? width : min(width, singleLineW);
    int diskH = wrapDrives ? CalcDiskBarHeight(hDiskWnd ? hDiskWnd : hParent, width) : HEIGHTW;
    int pathH = 20;

    int pathX = wrapDrives ? 0 : diskW;
    int pathY = wrapDrives ? diskH : 0;
    int pathW = wrapDrives ? width : max(0, width - diskW);
    int topOffset = wrapDrives ? (diskH + pathH) : max(diskH, HEIGHTW);

    UINT flags = SWP_NOZORDER | SWP_NOACTIVATE;
    if (!repaint) {
        flags |= SWP_NOREDRAW;
    }

    if (hDiskWnd && IsWindow(hDiskWnd)) {
        SetWindowPos(hDiskWnd, NULL, 0, 0, diskW, diskH, flags);
        if (repaint) {
            InvalidateRect(hDiskWnd, NULL, TRUE);
            UpdateWindow(hDiskWnd);
        }
    }

    if (hPathWnd && IsWindow(hPathWnd)) {
        SetWindowPos(hPathWnd, NULL, pathX, pathY, pathW, pathH, flags);
        if (repaint) {
            InvalidateRect(hPathWnd, NULL, TRUE);
            UpdateWindow(hPathWnd);
        }
    }

    if (hFileMGRWnd && IsWindow(hFileMGRWnd)) {
        int mgrH = (height > topOffset) ? (height - topOffset) : 0;
        SetWindowPos(hFileMGRWnd, NULL, 0, topOffset, width, mgrH, flags);
        if (repaint) {
            detectFileOver(hFileMGRWnd);
            InvalidateRect(hFileMGRWnd, NULL, TRUE);
        }
    }
}

void ActivateSelectedFile()
{
    if (!hFileMGRWnd || !IsWindow(hFileMGRWnd)) {
        return;
    }

    int totalFiles = (int)files.size();
    if (selectedIndex < 0 || selectedIndex >= totalFiles) {
        return;
    }

    int rows = max(1, visibleRows);
    int x = 12;
    int y = 4;

    if (viewMode == 0) {
        int col = (selectedIndex / rows) - scrollPos;
        int row = selectedIndex % rows;
        int safeColW = (colWidth > 0) ? colWidth : 106;

        x = 8 + col * safeColW + min(20, safeColW / 2);
        y = row * rowHeight + (rowHeight / 2);
    } else {
        int row = selectedIndex - scrollPos;
        x = 16;
        y = row * rowHeight + (rowHeight / 2);
    }

    HandleFileClick(hFileMGRWnd, x, y);
}