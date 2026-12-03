#include <windowsx.h>

#include "MSDOS.h"
#include "SHSTRING.h"
#include "MsgHandler.h"
#include "FileMGR.h"
#include "Interface.h"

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
        return 1; // Сообщаем системе, что фон мы закрашиваем сами в WM_PAINT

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

        // Прокручиваем на 1 столбец или 3 строки за один щелчок колеса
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
    printf("FileMgr reg class\n");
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
    RECT rc;
    GetClientRect(hParent, &rc);

    int width = rc.right;
    int height = rc.bottom ;
    int diskW = CalcDiskBarWidth(hDiskWnd ? hDiskWnd : hParent);

    if (hDiskWnd && IsWindow(hDiskWnd)) {
        MoveWindow(
            hDiskWnd,
            0, 0,
            diskW, HEIGHTW,
            TRUE
        );
    }

    if (hPathWnd && IsWindow(hPathWnd)) {
        MoveWindow(
            hPathWnd,
            diskW, 0,
            max(0, width - diskW), HEIGHTW,
            TRUE
        );
    }

    if (hFileMGRWnd && IsWindow(hFileMGRWnd)) {
        MoveWindow(
            hFileMGRWnd, 0, HEIGHTW,
            width, height > HEIGHTW ? height - HEIGHTW : 0, TRUE
        );
    }
}

// Исправленная функция управления скроллбарами
void showShBar(HWND hWnd, int mode) {
    // SB_HORZ = 0 (горизонтальный - для Short mode с колонками)
    // SB_VERT = 1 (вертикальный - для Long mode со списком)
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
        InvalidateRect(hFileMGRWnd, NULL, FALSE); // Перерисовываем без мерцания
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
    printf("Diskbar reg class\n");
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

    case WM_LBUTTONDOWN:                 // один клик
    {
        int x = GET_X_LPARAM(lParam);
        int y = GET_Y_LPARAM(lParam);

        if (PathMouseDown(hWnd, x, y))        // клик по пути перехватываем первым
            return 0;

        return 0;
    }

    case WM_LBUTTONDBLCLK:               // двойной клик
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
    printf("Pathbar reg class\n");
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

    printf("CHECK ITEM\n");
}

void menu(HWND hwnd) {
    if (!debugMode) {
        // File
        menuItem(hwnd, FPRINT, FALSE);

        // View
        menuItem(hwnd, SPROGRAM, FALSE);

        // Spec
        menuItem(hwnd, FORMAT, FALSE);
    }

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
            wchar_t msg[96];
            wsprintfW(msg, L"Shutdown failed. Error code: %lu", GetLastError());
            MessageBoxW(hWnd, msg, L"MS-DOS", MB_OK | MB_ICONERROR);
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
        // Short mode: прокрутка по горизонтали (по колонкам)
        int safeColWidth = (colWidth > 0) ? colWidth : 106;
        int visibleColsCount = max(1, (rc.right - 8) / safeColWidth);
        int totalCols = (totalFiles + rows - 1) / rows; // Сколько всего колонок занимают файлы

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
            si.nPos = scrollPos; // Текущая позиция в колонках (или скорректируйте под вашу логику)
            SetScrollInfo(hWnd, SB_HORZ, &si, TRUE); // TRUE заставляет перерисовать ползунок
            printf("FILES OVER SCREEN\n");
        } else {
            scrollPos = 0;
            ShowScrollBar(hWnd, SB_BOTH, FALSE);
        }
    } else {
        // Long mode: прокрутка по вертикали (по строкам)
        isOverflow = (totalFiles > rows);

        int safeColWidth = (colWidth > 0) ? colWidth : 106;
        int visibleColsCount = max(1, (rc.right - 8) / safeColWidth);
        int totalCols = (totalFiles + rows - 1) / rows; // Сколько всего колонок занимают файлы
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
            printf("FILES OVER SCREEN\n");
        } else {
            scrollPos = 0;
            ShowScrollBar(hWnd, SB_BOTH, FALSE);
        }
    }

    // Принудительно перерисовываем неклиентскую область (рамку и скроллбары)
    RedrawWindow(hWnd, NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW);

    return isOverflow;
}

// Вспомогательная функция обработки сообщений прокрутки (WM_HSCROLL / WM_VSCROLL)
void HandleScroll(HWND hWnd, int barType, WPARAM wParam) {
    SCROLLINFO si = {};
    si.cbSize = sizeof(si);
    si.fMask = SIF_ALL;
    if (!GetScrollInfo(hWnd, barType, &si)) {
        return;
    }

    int pos = si.nPos;

    switch (LOWORD(wParam)) {
    case SB_LINELEFT:   // или SB_LINEUP (одно и то же значение 0)
        pos -= 1;
        break;
    case SB_LINERIGHT:  // или SB_LINEDOWN (одно и то же значение 1)
        pos += 1;
        break;
    case SB_PAGELEFT:   // или SB_PAGEUP (2)
        pos -= (int)si.nPage;
        break;
    case SB_PAGERIGHT:  // или SB_PAGEDOWN (3)
        pos += (int)si.nPage;
        break;
    case SB_THUMBTRACK: // Перетаскивание ползунка мышью в реальном времени
        pos = si.nTrackPos;
        break;
    case SB_TOP:        // или SB_LEFT (6)
        pos = si.nMin;
        break;
    case SB_BOTTOM:     // или SB_RIGHT (7)
        pos = si.nMax;
        break;
    default:
        return;
    }

    // Ограничиваем позицию так, чтобы последняя страница не уезжала за край
    int maxScrollPos = max(0, si.nMax - (int)si.nPage + 1);
    if (pos < si.nMin) pos = si.nMin;
    if (pos > maxScrollPos) pos = maxScrollPos;

    if (pos != si.nPos) {
        si.fMask = SIF_POS;
        si.nPos = pos;
        SetScrollInfo(hWnd, barType, &si, TRUE);

        scrollPos = pos;
        InvalidateRect(hWnd, NULL, FALSE); // Перерисовываем без мерцания
    }
}