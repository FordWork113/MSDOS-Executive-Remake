#include "framework.h"

#include "MainWnd.h"
#include "DIALOG.H"
#include "FileMGR.h"
#include "shstring.h"

#include "MsgHandler.h"

bool partialView;

INT_PTR CALLBACK AboutDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK RunDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK LoadDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK CopyDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK DeleteDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK PrintDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK RenameDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK PartialDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK MakeDirDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK ChangeDirDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK FormatDriveDlgProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK SetLabelDlgProc(HWND, UINT, WPARAM, LPARAM);

INT_PTR CALLBACK AboutDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message) {

    case WM_INITDIALOG: {
        wchar_t szMemBuffer[64] = { 0 };

        GetRAMFreeMEM(szMemBuffer, ARRAYSIZE(szMemBuffer));
        SetDlgItemTextW(hDlg, 11, szMemBuffer);

        GetDriveFreeMEM(NULL, szMemBuffer, ARRAYSIZE(szMemBuffer));
        SetDlgItemTextW(hDlg, 10, szMemBuffer);

        wchar_t version[64];
        swprintf_s(version, L"%s %s", verBuild, devStage);

        SetDlgItemResText(hDlg, 3, DVERSION, version);
        SetDlgItemResText(hDlg, 5, DLICENSE, LICENSE);
        UpdateWindow(hDlg);

        return (INT_PTR)TRUE;

    } case WM_COMMAND:
        if (LOWORD(wParam) == 13)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }

    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK RunDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        FillSelectedName(hDlg, 4);
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        BOOL bMinimizeShell = (IsDlgButtonChecked(hDlg, 12) == BST_CHECKED);

        if (LOWORD(wParam) == IDOK) {
           EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
           UpdateWindow(hDlg);

           if (bMinimizeShell) {
               HWND hMain = GetParent(hDlg);
               if (hMain) {
                  ShowWindow(hMain, SW_MINIMIZE);
               }
           }
               
           RunFunc(hDlg, 4, false);
           EndDialog(hDlg, LOWORD(wParam));
           return (INT_PTR)TRUE;
        } if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }

        break;
    }

    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK LoadDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        FillSelectedName(hDlg, 4);
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);
            RunFunc(hDlg, 4, true);
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        } if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }

        break;
    }

    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK CopyDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        FillSelectedName(hDlg, 4);
        SetFocus(GetDlgItem(hDlg, 6));
        return (INT_PTR)FALSE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t oldFile[MAX_PATH] = {};
            wchar_t newFile[MAX_PATH] = {};

            GetDlgItemTextW(hDlg, 4, oldFile, MAX_PATH);
            GetDlgItemTextW(hDlg, 6, newFile, MAX_PATH);

            SetDlgItemResText(hDlg, 7, MCOPYING, oldFile);
            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);

            HWND hParent = GetParent(hDlg);

            if (CopyOp(oldFile, newFile, hDlg)) {
               update(hParent);
            } else {
               MessageDefaultRes(ECOPYTOSAME, MB_OK, MB_ICONWARNING, nullptr, nullptr, hDlg);
            }

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        }

        if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }

    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK DeleteDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        FillSelectedName(hDlg, 4);

        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {

            wchar_t file[MAX_PATH] = {};

            GetDlgItemTextW(hDlg, 4, file, MAX_PATH);

            SetDlgItemResText(hDlg, 7, MDELETING, file);
            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);

            HWND hParent = GetParent(hDlg);

            if (DeleteOp(file, hDlg)) {
                update(hParent);
            }

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        } if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK PrintDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t file[MAX_PATH] = { 0 };
            GetDlgItemTextW(hDlg, 4, file, MAX_PATH);
            HWND hParent = GetParent(hDlg);

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;

        } if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }

        break;
    }

    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK RenameDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        FillSelectedName(hDlg, 4);
        SetFocus(GetDlgItem(hDlg, 6));
        return (INT_PTR)FALSE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t oldPath[MAX_PATH] = {};
            wchar_t newPath[MAX_PATH] = {};

            GetDlgItemTextW(hDlg, 4, oldPath, MAX_PATH);
            GetDlgItemTextW(hDlg, 6, newPath, MAX_PATH);

            SetDlgItemResText(hDlg, 7, MRENAMING, oldPath);
            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);

            HWND hParent = GetParent(hDlg);
            if (RenameOp(oldPath, newPath, hDlg)) {
                update(hParent);
            }

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        } else if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }

        break;
    }

    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK PartialDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        if (currentFilter != L"*.*" && currentFilter != L"*.exe;*.com;*.bat;*.cmd;*.pif;.lnk") {
            SetDlgItemTextW(hDlg, 4, currentFilter.c_str());
        }

        SendDlgItemMessageW(hDlg, 4, EM_SETSEL, 0, -1);
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t format[MAX_PATH] = {};

            GetDlgItemTextW(hDlg, 4, format, MAX_PATH);
            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);

            HWND hParent = GetParent(hDlg);

            if (IsValidFilter(format)) {
                SetFileFilter(format);
                update(hParent);
                partialView = true;
            } else {
                MessageDefault(L"Incorrect file format.", MB_OK, MB_ICONWARNING, L"MS-DOS", hDlg);
            }

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        }

        if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK MakeDirDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);

    switch (message) {

    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t path[MAX_PATH] = {};
            GetDlgItemTextW(hDlg, 4, path, MAX_PATH);

            SetDlgItemResText(hDlg, 7, MMAKEDIR, path);
            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);

            HWND hParent = GetParent(hDlg);

            if (MakeDirectory(path)) {
                update(hParent);
            } else {
                MessageDefaultRes(ECREATEDIR, MB_OK, MB_ICONWARNING, nullptr, nullptr, hDlg);
            }

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        } if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }

        break;
    }

    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK ChangeDirDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message) {

    case WM_INITDIALOG: {
        wstring relativePath = dirPath;

        if (relativePath.length() >= 2 && relativePath[1] == L':') {
            relativePath.erase(0, 2);
        }

        for (auto& ch : relativePath)
            ch = towupper(ch);

        SetDlgItemTextW(hDlg, 4, relativePath.c_str());
        return (INT_PTR)TRUE;
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t path[MAX_PATH] = {};
            GetDlgItemTextW(hDlg, 4, path, MAX_PATH);

            HWND hParent = GetParent(hDlg);

            if (ChangeDIR(hParent, path)) {
                update(hParent);
            }

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        } if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK FormatDriveDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        BOOL DISKA = (IsDlgButtonChecked(hDlg, 8) == BST_CHECKED);
        BOOL DISKB = (IsDlgButtonChecked(hDlg, 9) == BST_CHECKED);
        BOOL DISKC = (IsDlgButtonChecked(hDlg, 10) == BST_CHECKED);
        BOOL DISKD = (IsDlgButtonChecked(hDlg, 11) == BST_CHECKED);

        if (LOWORD(wParam) == IDOK)
        {

            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);

            HWND hParent = GetParent(hDlg);

            if (RunAdmin()) {
                if (DISKA) {
                    printf("SELECTED DISK A");
                    update(hParent);
                    FormatDrive(hDlg, 0);
                }
                else if (DISKB) {
                    printf("SELECTED DISK B");
                    update(hParent);
                    FormatDrive(hDlg, 1);
                }
                else if (DISKC) {
                    printf("SELECTED DISK C");
                    update(hParent);
                    FormatDrive(hDlg, 2);
                }
                else if (DISKD) {
                    printf("SELECTED DISK D");
                    update(hParent);
                    FormatDrive(hDlg, 3);
                }
                else {
                    MessageDefaultRes(ECANTFORMAT, MB_OK, MB_ICONWARNING, nullptr, nullptr, hDlg);
                }
            } else {
                adminSystemError(hDlg);
            }

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        } if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }

        break;
    }
    return (INT_PTR)FALSE;
}

INT_PTR CALLBACK SetLabelDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        GetVolumeName(hDlg, 4);
        SelectedNameDlg(hDlg, 4);

        return (INT_PTR)TRUE;

    case WM_COMMAND:

        if (LOWORD(wParam) == IDOK) {
            wchar_t newName[MAX_PATH] = { 0 };
            GetDlgItemTextW(hDlg, 4, newName, MAX_PATH);

            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);

            HWND hParent = GetParent(hDlg);

            wchar_t rootPath[4] = {};
            if (!dirPath.empty() && dirPath.length() >= 2 && dirPath[1] == L':')
            {
                rootPath[0] = towupper(dirPath[0]);
                rootPath[1] = L':';
                rootPath[2] = L'\\';
                rootPath[3] = L'\0';
            } else {
                MessageBoxW(hDlg, L"Cannot determine current drive!", L"Error",
                    MB_OK | MB_ICONERROR);
                return (INT_PTR)TRUE;
            }
            
            if (RunAdmin()) {
                if (SetVolumeName(rootPath, newName)) {
                    update(hParent);
                }
                else {
                    MessageDefaultRes(EVOLSET, MB_OK, MB_ICONWARNING, nullptr, nullptr, hDlg);
                }
            } else {
                adminSystemError(hDlg);
            }

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        } if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }

        break;
    }
    return (INT_PTR)FALSE;
}