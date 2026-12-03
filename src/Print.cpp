#include <windows.h>
#include "MSDOS.h"
#include "MainWnd.h"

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

        SetDlgItemTextW(hDlg, 4, (LPCWSTR)lParam);

        return (INT_PTR)TRUE;
    }

    case WM_COMMAND:
        /*wchar_t file[MAX_PATH] = {0};

        GetDlgItemTextW(hDlg, 4, file, MAX_PATH);

        HWND hParent = GetParent(hDlg);*/
        if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }

        break;
    }
    return (INT_PTR)FALSE;
}

void PrintFileOp() {

}