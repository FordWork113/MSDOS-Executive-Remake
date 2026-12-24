#include <stdio.h>
#include <windowsx.h>

#include "framework.h"
#include "MSDOS.hpp"

#include "MainWnd.hpp"
#include "InfoWnd.hpp"
#include "MsgHandler.hpp"

#define MAX_LOADSTRING 100

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

ATOM                RegisterClassWindow(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);

using ExitWindowsDialog_t = HRESULT(WINAPI*)(HWND);

LPCWSTR verBuild;
LPCWSTR devStage;
LPCWSTR LICENSE;
int returnWnd;

void InitConsole(HWND hWnd);
bool EndSession();
bool RunAdmin();
/*void checkVC();
bool checkFileVC(const wstring& dir, const wchar_t* name);*/

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    //checkVC();

    SetViewMode(0);

    setVersion();
    SetLICENSE();

    lstrcpyW(szWindowClass, L"MainFrame");

    if (LoadStringW(hInstance, MMSDOSNAME, szTitle, MAX_LOADSTRING) == 0)
    {
        lstrcpyW(szTitle, L"MS-DOS Executive");
    }

    if (!RegisterClassWindow(hInstance))
    {
        MessageBoxW(NULL, L"Error on register window class!", L"Fatal error", MB_ICONERROR);
        return FALSE;
    }

    if (!InitInstance(hInstance, nCmdShow))
    {

        DWORD err = GetLastError();
        WCHAR errStr[256];
        wsprintfW(errStr, L"CreateWindowW return NULL. Error code: %lu", err);
        MessageBoxW(NULL, errStr, L"Fatal Error", MB_ICONERROR);
        return FALSE;
    }

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}

ATOM RegisterClassWindow(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(wcex);

    wcex.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;

    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(SHELLICON));
    if (!wcex.hIcon) wcex.hIcon = LoadIcon(NULL, IDI_APPLICATION);

    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    wcex.lpszMenuName = MAKEINTRESOURCEW(MTSHELL);
    wcex.lpszClassName = szWindowClass;

    wcex.hIconSm = wcex.hIcon;

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance;

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {

    case WM_CREATE:

        /*if (_DEBUG) {
            InitConsole(hWnd);
        }*/

        GetDrive();
        ReadDirectory();

        menu(hWnd);

        RegisterManagerClass(hInst);

        RegisterDiskClass(hInst);
        RegisterPathClass(hInst);

        RegisterGetInfoClass(hInst);

        ShowFileMGRWnd(hWnd);
        ShowDiskWnd(hWnd);
        ShowPathWnd(hWnd);

        SetFocus(hFileMGRWnd);

        return 0;

    case WM_INITMENUPOPUP: {
        //BOOL sel = (selectedIndex >= 0 && selectedIndex < (int)files.size()) ? true : false;
        //menuItem(hWnd, MGETINFO, sel);
        menuItem(hWnd, FPRINT, (CheckPrinter()) ? true : false);

        if (partialView) {
            checkMenuItem(hWnd, SALL, false);
            checkMenuItem(hWnd, SPROGRAM, false);
            checkMenuItem(hWnd, SPARTIAL, true);
        }

        return 0;
        break;
    }

    case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            switch (wmId) {

            case SABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(SABOUT), hWnd, AboutDlgProc);
                break;

            case FRUN:
                DialogBox(hInst, MAKEINTRESOURCE(FRUN), hWnd, RunDlgProc);
                break;

            case FLOAD:
                DialogBox(hInst, MAKEINTRESOURCE(FLOAD), hWnd, LoadDlgProc);
                break;

            case FCOPY:
                DialogBox(hInst, MAKEINTRESOURCE(FCOPY), hWnd, CopyDlgProc);
                break;

            case FDELETE:
                DialogBox(hInst, MAKEINTRESOURCE(FDELETE), hWnd, DeleteDlgProc);
                break;

            case FPRINT:
                DialogBox(hInst, MAKEINTRESOURCE(FPRINT), hWnd, PrintDlgProc);
                break;

            case FRENAME:
                DialogBox(hInst, MAKEINTRESOURCE(FRENAME), hWnd, RenameDlgProc);
                break;

            case GETINFO:
                if (selectedIndex < 0 || selectedIndex >= (int)files.size()) {
                    break;
                }

                ShowGetInfoWnd(hWnd);        

                break;
            case SSHORT:
                checkMenuItem(hWnd, SSHORT, true);
                checkMenuItem(hWnd, SLONG, false);

                SetViewMode(0);

                break;

            case SLONG:
                checkMenuItem(hWnd, SSHORT, false);
                checkMenuItem(hWnd, SLONG, true);
                SetViewMode(1);

                break;

            case SALL:
                checkMenuItem(hWnd, SALL, true);
                checkMenuItem(hWnd, SPROGRAM, false);
                checkMenuItem(hWnd, SPARTIAL, false);

                programView = false;
                partialView = false;
                ResetFileFilter();
                update(hWnd);
                break;

            case SPROGRAM:
                checkMenuItem(hWnd, SALL, false);
                checkMenuItem(hWnd, SPROGRAM, true);
                checkMenuItem(hWnd, SPARTIAL, false);

                programView = true;
                partialView = false;
                SetFileFilter(programFilter);
                update(hWnd);

                break;

            case SPARTIAL:
                DialogBox(hInst, MAKEINTRESOURCE(SPARTIAL), hWnd, PartialDlgProc);
                break;

            case SNAME:
                checkMenuItem(hWnd, SDATE, false);
                checkMenuItem(hWnd, SSIZE, false);
                checkMenuItem(hWnd, SEXTENSION, false);
                checkMenuItem(hWnd, SNAME, true);

                SetSortMode(hWnd, S_NAME);
                break;

            case SDATE:
                checkMenuItem(hWnd, SDATE, true);
                checkMenuItem(hWnd, SSIZE, false);
                checkMenuItem(hWnd, SEXTENSION, false);
                checkMenuItem(hWnd, SNAME, false);

                SetSortMode(hWnd, S_DATE);
                break;

            case SSIZE:
                checkMenuItem(hWnd, SDATE, false);
                checkMenuItem(hWnd, SSIZE, true);
                checkMenuItem(hWnd, SEXTENSION, false);
                checkMenuItem(hWnd, SNAME, false);

                SetSortMode(hWnd, S_SIZE);
                break;
            case SEXTENSION:
                checkMenuItem(hWnd, SDATE, false);
                checkMenuItem(hWnd, SSIZE, false);
                checkMenuItem(hWnd, SEXTENSION, true);
                checkMenuItem(hWnd, SNAME, false);

                SetSortMode(hWnd, S_KIND);
                break;

            case MKDIR:
                DialogBox(hInst, MAKEINTRESOURCE(MKDIR), hWnd, MakeDirDlgProc);
                break;

            case CHDIR:
                DialogBox(hInst, MAKEINTRESOURCE(CHDIR), hWnd, ChangeDirDlgProc);
                break;

            case FORMAT:
                //if (_DEBUG || RunAdmin()) {
                if (RunAdmin()) {
                   DialogBox(hInst, MAKEINTRESOURCE(FORMATD), hWnd, FormatDriveDlgProc);
                } else {
                   adminSystemError(hWnd);
                }

                break;

            case SETVNAME:
                //if (_DEBUG || RunAdmin()) {
                if (RunAdmin()) {
                   DialogBox(hInst, MAKEINTRESOURCE(SETVNAME), hWnd, SetLabelDlgProc);
                } else {
                    adminSystemError(hWnd);
                }

                break;

            case EXIT:
                DestroyWindow(hWnd);
                break;

            case ENDSESSION: {
                endSessionDlg(hWnd);
                break;
            } default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }

        }

        break;

        case WM_KEYDOWN:
        {
            bool shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;

            switch (wParam)
            {

            case VK_LEFT: {
                MoveSelection(-1, 0);

                if (shift) {
                    DBG_PRINT("KEY: SHIFT + LEFT\n");
                } else {
                    DBG_PRINT("KEY: LEFT\n");
                }

                break;
            }

            case VK_RIGHT: {
                MoveSelection(1, 0);

                if (shift) {
                    DBG_PRINT("KEY: SHIFT + RIGHT\n");
                } else {
                    DBG_PRINT("KEY: RIGHT\n");
                }

                break;
            }

            case VK_UP: {
                MoveSelection(0, -1);

                if (shift) {
                    DBG_PRINT("KEY: SHIFT + UP\n");
                } else {
                    DBG_PRINT("KEY: UP\n");
                }

                break;
            }

            case VK_DOWN: {
                MoveSelection(0, 1);

                if (shift) {
                    DBG_PRINT("KEY: SHIFT + DOWN\n");
                } else {
                    DBG_PRINT("KEY: DOWN\n");
                }

                break;
            }

            case VK_RETURN: {
                DBG_PRINT("KEY: ENTER\n");
                ActivateSelectedFile();
                break;
            }

            default: 
                break;

            return 0;
        }
    }

    case WM_DEVICECHANGE:
        if (wParam == 0x8000 || wParam == 0x8004) {
            if (CheckDrives(hWnd)) {
                if (!dirPath.empty() && GetFileAttributesW(dirPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
                    wchar_t drive = L'\0';
                    if (dirPath.length() >= 2 && dirPath[1] == L':') {
                        drive = (wchar_t)towupper(dirPath[0]);
                    }
                    if (drive == L'\0') {
                        drive = L'C';
                    }

                    wchar_t path[4] = { drive, L':', L'\\', L'\0' };
                    wchar_t driveStr[3] = { drive, L':', L'\0' };

                    while (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES || !SetCurrentDirectoryW(path))
                    {
                        int wnd = MessageDefaultRes(
                            EREADDRIVE,
                            MB_RETRYCANCEL,
                            MB_ICONERROR,
                            nullptr,
                            driveStr,
                            hWnd
                        );

                        if (wnd != IDRETRY)
                        {
                            dirPath = L"C:\\";
                            SetCurrentDirectoryW(dirPath.c_str());
                            update(hWnd);
                            return 0;
                        }
                    }

                    return 0;
                } else {
                    update(hWnd);
                }
            }
        }

        break;


    case WM_SIZE:
    {
        ResizeWnd(hWnd);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }

    return 0;
}

bool EndSession() {
    HANDLE hToken = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(),
        TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken))
        return false;

    TOKEN_PRIVILEGES tp = {};
    tp.PrivilegeCount = 1;
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

    if (!LookupPrivilegeValueW(nullptr, SE_SHUTDOWN_NAME, &tp.Privileges[0].Luid))
    {
        CloseHandle(hToken);
        return false;
    }

    AdjustTokenPrivileges(hToken, FALSE, &tp, 0, nullptr, nullptr);

    DWORD err = GetLastError();
    CloseHandle(hToken);
    if (err != ERROR_SUCCESS)
        return false;

    UINT flags = EWX_LOGOFF;
    return ExitWindowsEx(flags, NULL) != FALSE;
}

void InitConsole(HWND hWnd) {
    if (AllocConsole()) {
        FILE* pCout;
        freopen_s(&pCout, "CONOUT$", "w", stdout);

        SetConsoleTitleW(L"Debug Console");

        FILE* pCerr;
        freopen_s(&pCerr, "CONOUT$", "w", stderr);
    } else {
        MessageDefault(L"Cannot create console!", MB_OK, MB_ICONERROR, L"ERROR", hWnd);
    }
}

void setVersion() {
    verBuild = L"2.11";
    devStage = L"(Beta 1.0 / R3, 25.12.26)";
}

void SetLICENSE() {
    LICENSE = L"MIT";
}

bool RunAdmin()
{
    BOOL isAdmin = FALSE;
    PSID adminGroup = NULL;

    SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
    if (AllocateAndInitializeSid(&ntAuth, 2,
        SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS,
        0, 0, 0, 0, 0, 0, &adminGroup))
    {
        CheckTokenMembership(NULL, adminGroup, &isAdmin);
        FreeSid(adminGroup);
    }
    return isAdmin != FALSE;
}

/*void checkVC()
{
    wchar_t rootBuf[MAX_PATH] = {};
    DWORD varRoot = GetEnvironmentVariableW(L"SYSTEMROOT", rootBuf, ARRAYSIZE(rootBuf));
    if (varRoot == 0 || varRoot >= ARRAYSIZE(rootBuf)) {
        MessageDefault(L"Error found or buffet with var SYSTEMROOT", MB_OK, MB_ICONERROR, L"ERROR", nullptr);
        return;
    }

    wstring sysRoot(rootBuf);
    wstring sysDir = sysRoot + L"\\System32\\";

    constexpr const wchar_t* debugLib[] = {
            L"msvcp140d.dll",
            L"vcruntime140d.dll",
            L"vcruntime140_1d.dll",
            L"ucrtbased.dll"
    };

    constexpr const wchar_t* relLib[] = {
        L"msvcp140.dll",
        L"vcruntime140.dll",
        L"vcruntime140_1.dll"
    };

    if (_DEBUG) {
        for (const wchar_t* libName : debugLib) {
            if (!checkFileVC(sysDir, libName)) {
                break;
            }
        }
    } else {
        for (const wchar_t* libName : relLib) {
            if (!checkFileVC(sysDir, libName)) {
                break;
            }
        }
    }

}

bool checkFileVC(const wstring& dir, const wchar_t* name)
{
    wstring path = dir + name;
    WIN32_FIND_DATAW data = {};
    HANDLE hFind = FindFirstFileW(path.c_str(), &data);
    bool found = ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0);
    FindClose(hFind);

    if (hFind == INVALID_HANDLE_VALUE) {
        MessageDefault(L"Visual C++ Runtime redistributable package not installed. For startup install package", MB_OK, MB_ICONERROR, L"ERROR", nullptr);
        return false;
    }

    if (!found) {
        MessageDefault(L"Visual C++ Runtime redistributable package not installed. For startup install package", MB_OK, MB_ICONERROR, L"ERROR", nullptr);
        return false;
    }

    DBG_WPRINT(L"LIB: %s\n", path.c_str());
    return true;
}*/