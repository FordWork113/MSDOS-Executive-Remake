#include <windows.h>
#include "MSDOS.h"
#include "MainWnd.h"
#include "FileMGR.h"

static HWND hInfoWnd = NULL;
static LPCWSTR InfoWindowClass = L"GetInfoWindow";

LRESULT CALLBACK GetInfoWnd(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));

        wstring info = GetFileInfoString();

        TextOutW(hdc, 8, 8, info.c_str(), (int)info.length());

        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_CLOSE:
        DestroyWindow(hWnd);
        return 0;

    case WM_DESTROY:
        HWND hOwner = GetWindow(hWnd, GW_OWNER);
        if (hOwner && IsWindow(hOwner)) {
            menuItem(hOwner, GETINFO, true);
        }

        hInfoWnd = NULL;
        return 0;
    }

    return DefWindowProcW(hWnd, message, wParam, lParam);
}

void RegisterGetInfoClass(HINSTANCE hInstance)
{
    WNDCLASSW wc = {};

    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = GetInfoWnd;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;

    wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(SHELLICON));
    if (!wc.hIcon) wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);

    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = InfoWindowClass;

    RegisterClassW(&wc);
    printf("GetInfo reg class\n");
}

void ShowGetInfoWnd(HWND hParent)
{

    if (hInfoWnd && IsWindow(hInfoWnd))
    {
        SetForegroundWindow(hInfoWnd);
        return;
    }

    wstring info = GetFileInfoString();
    const int width = 400 + (int)info.length();
    const int height = 70;

    RECT rc;
    GetWindowRect(hParent, &rc);

    int x = rc.left + (rc.right - rc.left - width) / 2;
    int y = rc.top + (rc.bottom - rc.top - height) / 2;

    wchar_t title[256];

    LoadStringW(
        GetModuleHandleW(NULL),
        MGETINFO,
        title,
        256
    );

    HWND hInfo = CreateWindowExW(
        0,
        InfoWindowClass,
        title,
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        x, y,
        width, height,
        hParent,
        NULL,
        GetModuleHandle(NULL),
        NULL
    );

    if (!hInfo)
    {
        DWORD err = GetLastError();
        wchar_t buf[64];
        wsprintfW(buf, L"CreateWindow failed: %lu", err);
        MessageBoxW(hParent, buf, L"Error", MB_OK | MB_ICONERROR);
    }

    hInfoWnd = hInfo;
    menuItem(hParent, GETINFO, false);
}