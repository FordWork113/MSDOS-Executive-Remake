#include "framework.h"

#include "MainWnd.hpp"
#include "Dialog.hpp"
#include "FileMGR.hpp"
#include "Print.hpp"

#include "shstring.h"
#include "MsgHandler.hpp"

bool minShell;
bool programView;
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
        FillSelectedNameFlt(hDlg, 4, programFilter);
        CheckDlgButton(hDlg, 12, minShell ? BST_CHECKED : BST_UNCHECKED);
        return (INT_PTR)TRUE;

    case WM_COMMAND:

        if (LOWORD(wParam) == 12 && HIWORD(wParam) == BN_CLICKED) {
            minShell = (IsDlgButtonChecked(hDlg, 12) == BST_CHECKED);
            return (INT_PTR)TRUE;
        }

        if (LOWORD(wParam) == IDOK) {
           EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
           UpdateWindow(hDlg);

           if (minShell) {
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
        FillSelectedNameFlt(hDlg, 4, programFilter);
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
        if (selectedIndex < 0 || selectedIndex >= (int)files.size()) {
            SetFocus(GetDlgItem(hDlg, 4));
        } else {
            SetFocus(GetDlgItem(hDlg, 6));
        }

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

            wstring name = ToUpperStr(oldFile);

            if (CopyOp(oldFile, newFile, hDlg)) {
                update(hParent);
            } else {
                DWORD err = GetLastError();

                if(!FindFile(oldFile)) {
                    FindWnd(hDlg, name.c_str());
                } else if (err == ERROR_WRITE_FAULT) {
                    MessageDefaultRes(EWRITING, MB_OK, MB_ICONWARNING, nullptr, name.c_str(), hDlg);
                } /*else if (err == ERROR_WRITE_PROTECT || err == ERROR_ACCESS_DENIED || err == ERROR_PATH_NOT_FOUND) {
                    MessageDefaultRes(ECREATE, MB_OK, MB_ICONWARNING, nullptr, name.c_str(), hDlg);
                } */else if (err == ERROR_WRITE_PROTECT) {
                    MessageDefaultRes(EWRITING, MB_OK, MB_ICONWARNING, nullptr, name.c_str(), hDlg);
                } else if (err == ERROR_ACCESS_DENIED) {
                    MessageDefault(L"ACCESS DENIED", MB_OK, MB_ICONWARNING, L"MS-DOS", hDlg);
                } else if (err == ERROR_PATH_NOT_FOUND) {
                    MessageDefault(L"PATH NOT FOUND", MB_OK, MB_ICONWARNING, L"MS-DOS", hDlg);
                } else if (err == ERROR_DISK_FULL || err == ERROR_HANDLE_DISK_FULL) {
                    MessageDefaultRes(EDISKFULL, MB_OK, MB_ICONWARNING, nullptr, name.c_str(), hDlg);
                } else {
                    MessageDefaultRes(ECOPYTOSAME, MB_OK, MB_ICONWARNING, nullptr, nullptr, hDlg);
                }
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

            wstring name = ToUpperStr(file);

            SetDlgItemResText(hDlg, 7, MDELETING, name.c_str());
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
        FillSelectedName(hDlg, 4);
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t file[MAX_PATH] = { 0 };
            GetDlgItemTextW(hDlg, 4, file, MAX_PATH);
            HWND hParent = GetParent(hDlg);
            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);

            PrintOp(hDlg, 4);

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

        if (selectedIndex < 0 || selectedIndex >= (int)files.size()) {
            SetFocus(GetDlgItem(hDlg, 4));
        } else {
            SetFocus(GetDlgItem(hDlg, 6));
        }

        return (INT_PTR)FALSE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            wchar_t oldPath[MAX_PATH] = {};
            wchar_t newPath[MAX_PATH] = {};

            GetDlgItemTextW(hDlg, 4, oldPath, MAX_PATH);
            GetDlgItemTextW(hDlg, 6, newPath, MAX_PATH);

            wstring name = ToUpperStr(oldPath);

            SetDlgItemResText(hDlg, 7, MRENAMING, name.c_str());
            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);

            HWND hParent = GetParent(hDlg);
            if (RenameOp(oldPath, newPath, hDlg)) {
                update(hParent);
            } else if (!FindFile(name)) {
                FindWnd(hDlg, name);
            } else {
                MessageDefaultRes(ERENAMING, MB_OK, MB_ICONWARNING, nullptr, name.c_str(), hDlg);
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
        if (currentFilter != L"*.*" && !programView) {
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
                programView = false;
                partialView = true;
                SetFileFilter(format);
                update(hParent);
            } else {
                MessageDefaultRes(EFORMATN, MB_OK, MB_ICONWARNING, nullptr, nullptr, hDlg);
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

            wstring name = ToUpperStr(path);

            SetDlgItemResText(hDlg, 7, MMAKEDIR, name.c_str());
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

    constexpr int id = 100;

    switch (message)
    {
    case WM_INITDIALOG: {

        DWORD drv = GetLogicalDrives();
        int x = 20;
        const int letter = 24;
        int dlgWidth = 140;
        int firstID = 0;
        int count = 0;

        if (drv == 0) {
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }

        if (count > 4) {
            dlgWidth = 140 + (count - 4) * letter;
            RECT rcExt = { 0, 0, dlgWidth - 140, 0 };
            MapDialogRect(hDlg, &rcExt);
            int extPx = rcExt.right;

            RECT rcWnd;
            GetWindowRect(hDlg, &rcWnd);
            SetWindowPos(hDlg, NULL, 0, 0,
                (rcWnd.right - rcWnd.left) + extPx,
                rcWnd.bottom - rcWnd.top,
                SWP_NOMOVE | SWP_NOZORDER);

            int shiftControls[] = { 20, IDOK, IDCANCEL };
            for (int ctrl : shiftControls) {
                HWND hCtrl = GetDlgItem(hDlg, ctrl);
                if (hCtrl) {
                    RECT rcCtrl;
                    GetWindowRect(hCtrl, &rcCtrl);
                    MapWindowPoints(HWND_DESKTOP, hDlg, (LPPOINT)&rcCtrl, 2);
                    SetWindowPos(hCtrl, NULL, rcCtrl.left + extPx / 2, rcCtrl.top,
                        0, 0, SWP_NOSIZE | SWP_NOZORDER);
                }
            }
        }


        //int groupWidth = (count - 1) * letter + x;
        //int dlgX = (dlgWidth - groupWidth) / 2;

        for (int i = 0; i < 26; i++) {
            if (drv & (1 << i)) {
                wstring drive(1, L'A' + i);
                int ctrlID = id + i;
                bool start = (firstID == 0);

                if (firstID == 0) {
                    firstID = ctrlID;
                }

                GenerateDiskForm(hDlg, drive.c_str(), ctrlID, x, start);

                x += letter; //dlgX;
                count++;
            }
        }

        if (firstID != 0) {
            CheckDlgButton(hDlg, firstID, BST_CHECKED);
        }

        return (INT_PTR)TRUE;
    }

    case WM_COMMAND: {

        if (LOWORD(wParam) == IDOK)
        {
            int driveIndex = -1;
            for (int i = 0; i < 26; i++) {
                if (IsDlgButtonChecked(hDlg, id + i) == BST_CHECKED) {
                    driveIndex = i;
                    break;
                }
            }

            if (driveIndex == -1) {
                MessageDefaultRes(ECANTFORMAT, MB_OK, MB_ICONWARNING, nullptr, nullptr, hDlg);
                return (INT_PTR)TRUE;
            }

            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            UpdateWindow(hDlg);

            HWND hParent = GetParent(hDlg);

            if (!FormatDrive(hDlg, driveIndex)) {
                MessageDefaultRes(ECANTFORMAT, MB_OK, MB_ICONWARNING, nullptr, nullptr, hDlg);
            }

            update(hParent);

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        } if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }

        break;
    }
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
                MessageDefaultRes(EVOLSET, MB_OK, MB_ICONWARNING, nullptr, nullptr, hDlg);
                return (INT_PTR)TRUE;
            }
            
            if (SetVolumeName(rootPath, newName)) {
               update(hParent);
            } else {
               MessageDefaultRes(EVOLSET, MB_OK, MB_ICONWARNING, nullptr, nullptr, hDlg);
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