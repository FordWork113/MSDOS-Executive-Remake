#include <stdio.h>
#include <windowsx.h>

#include "framework.h"
#include "MSDOS.h"

#include "MainWnd.h"
#include "InfoWnd.h"
#include "MsgHandler.h"

#define MAX_LOADSTRING 100

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

ATOM                RegisterClassWindow(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);

using ExitWindowsDialog_t = HRESULT(WINAPI*)(HWND);

bool debugMode;
LPCWSTR verBuild;
LPCWSTR devStage;
LPCWSTR LICENSE;
int returnWnd;

void InitConsole(HWND hWnd);
bool EndSession();
bool RunAdmin();

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    SetViewMode(0);

    debugMode = false;

    setVersion();
    SetLICENSE();

    lstrcpyW(szWindowClass, L"MSDOS_Frame");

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
        if (debugMode) {
            InitConsole(hWnd);
        }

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

        if (RunAdmin()) {
            printf("run admin\n");
        } else {
            printf("run default user\n");
        }

        if (!CheckPrinter()) {
           menuItem(hWnd, FPRINT, FALSE);
        } else {
           menuItem(hWnd, FPRINT, TRUE);
        }

        SetFocus(hFileMGRWnd);

        return 0;

    case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            switch (wmId) {

            case SABOUT:
                printf("about func\n");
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
                printf("GetInfo func click\n");
                ShowGetInfoWnd(hWnd);        

                break;
            case SSHORT:
                checkMenuItem(hWnd, SSHORT, true);
                checkMenuItem(hWnd, SLONG, false);

                SetViewMode(0);

                break;

            case SLONG:

                returnWnd = MessageDefault(
                    L"This view mode is unstable. Program may crash at any moment.",
                    MB_YESNO,
                    MB_ICONWARNING,
                    L"MS-DOS",
                    hWnd
                );

                if (returnWnd == IDYES) {
                    checkMenuItem(hWnd, SSHORT, false);
                    checkMenuItem(hWnd, SLONG, true);
                    SetViewMode(1);
                }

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
                SetFileFilter(L"*.exe;*.com;*.bat;*.cmd;*.pif;*.lnk");
                update(hWnd);

                break;

            case SPARTIAL:
                if (partialView) {
                    checkMenuItem(hWnd, SALL, false);
                    checkMenuItem(hWnd, SPROGRAM, false);
                    checkMenuItem(hWnd, SPARTIAL, true);
                }

                //partialView = true;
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
                DialogBox(hInst, MAKEINTRESOURCE(FORMATD), hWnd, FormatDriveDlgProc);
                break;

            case SETVNAME:
                DialogBox(hInst, MAKEINTRESOURCE(SETVNAME), hWnd, SetLabelDlgProc);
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
            switch (wParam)
            {
            case VK_LEFT:
                printf("Left\n");
                break;

            case VK_RIGHT:
                printf("Right\n");
                break;

            case VK_UP:
                printf("Up\n");
                break;

            case VK_DOWN:
                printf("Down\n");
                break;

            case VK_SHIFT:
                printf("Shift\n");
                break;
            }

            return 0;
            break;
        }

    case WM_DEVICECHANGE:
        if (wParam == 0x8000 || wParam == 0x8004) {
            if (CheckDrives(hWnd)) {
                if (!dirPath.empty() && GetFileAttributesW(dirPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
                   SetCurrentDirectoryW(L"C:\\");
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
        MessageBoxW(hWnd, L"Cannot create console!", L"Error", MB_OK | MB_ICONERROR);
    }
}

void setVersion() {
    verBuild = L"2.11";
    devStage = L"(Beta 05.12.26)";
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