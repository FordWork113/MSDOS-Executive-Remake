#include <windows.h>
#include <shlwapi.h>

#pragma comment(lib, "Shlwapi.lib")

#include "MSDOS.h"
#include "MainWnd.h"
#include "MsgHandler.h"

INT_PTR CALLBACK PrintMsg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG: {

        HICON ICON = (HICON)LoadImage(
            GetModuleHandle(NULL),
            MAKEINTRESOURCE(SHELLICON),
            IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON),
            GetSystemMetrics(SM_CYSMICON),
            0
        );

        SendMessage(hDlg, WM_SETICON, ICON_SMALL, (LPARAM)ICON);

        //SetDlgItemTextW(hDlg, 4, (LPCWSTR)lParam);
        SetDlgItemTextW(hDlg, 4, L"PLACEHOLDER");

        return (INT_PTR)TRUE;
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == IDCANCEL)
        {
            DestroyWindow(hDlg);
            return (INT_PTR)TRUE;
        }

        break;
    }
    return (INT_PTR)FALSE;
}

void PrintOp(HWND hwndDlg, int idControl) {
    wchar_t szBuffer[1024] = {};
    UINT uLen = GetDlgItemTextW(hwndDlg, idControl, szBuffer, ARRAYSIZE(szBuffer));
    if (uLen == 0) return;

    PathRemoveBlanksW(szBuffer);
    PathUnquoteSpacesW(szBuffer);
    if (!szBuffer[0]) {
        return;
    }

    wchar_t fullPath[MAX_PATH] = {};
    if (PathIsRelativeW(szBuffer) && !dirPath.empty()) {
        PathCombineW(fullPath, dirPath.c_str(), szBuffer);
    } else {
        wcscpy_s(fullPath, szBuffer);
    }

    if (!PathFileExistsW(fullPath)) {
        MessageDefaultRes(ECANTFIND, MB_OK, MB_ICONWARNING, nullptr, szBuffer, hwndDlg);
        return;
    }

    if (PathIsDirectoryW(fullPath)) {
        MessageDefaultRes(ECANTPRINT, MB_OK, MB_ICONWARNING, nullptr, nullptr, hwndDlg);
        return;
    }

    //LPCWSTR fileName = PathFindFileNameW(fullPath);

    HWND hStatusDlg = CreateDialogParamW(
        GetModuleHandle(NULL),
        MAKEINTRESOURCEW(DTABORTDLG),
        GetParent(hwndDlg),
        PrintMsg,
        //(LPARAM)fileName
        0
    );

    if (hStatusDlg) {
        ShowWindow(hStatusDlg, SW_SHOW);
        UpdateWindow(hStatusDlg);
    }

    HINSTANCE hPrint = ShellExecuteW(
        hwndDlg,
        L"print",
        fullPath,
        nullptr,
        dirPath.empty() ? nullptr : dirPath.c_str(),
        SW_HIDE
    );

    if (hStatusDlg && IsWindow(hStatusDlg)) {
        DestroyWindow(hStatusDlg);
    }

    if ((INT_PTR)hPrint <= 32) {
        wprintf(L"ShellExecute print failed with code: %Id\n", (INT_PTR)hPrint);
        MessageDefaultRes(ECANTPRINT, MB_OK, MB_ICONWARNING, nullptr, nullptr, hwndDlg);
    } else {
        printf("File print!\n");
    }
}

bool CheckPrinter() {
    DWORD need = 0;
    DWORD returnP = 0;

    EnumPrintersW(
        PRINTER_ENUM_LOCAL | PRINTER_ENUM_CONNECTIONS,
        nullptr,
        4,
        nullptr,
        0,
        &need,
        &returnP
    );

    if (need == 0) {
        return false;
    }

    BYTE* buffer = new BYTE[need];
    bool hasPrinter = false;

    if (EnumPrintersW(
        PRINTER_ENUM_LOCAL | PRINTER_ENUM_CONNECTIONS,
        nullptr,
        4,
        buffer,
        need,
        &need,
        &returnP))
    {
        hasPrinter = (returnP > 0);
    }

    delete[] buffer;
    return hasPrinter;
}