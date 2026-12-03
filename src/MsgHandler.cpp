#include <windows.h>
#include <stdarg.h>
#include <string>
#include "shstring.h"

static HINSTANCE g_hInst;
static HWND      g_hwndMain;

void WarnInit(HINSTANCE hInst, HWND hWndMain) {
    g_hInst = hInst;
    g_hwndMain = hWndMain;
}

std::wstring FormatResString(UINT idMsg, LPCWSTR name)
{
    wchar_t buf[256];
    if (!LoadStringW(g_hInst, idMsg, buf, ARRAYSIZE(buf)))
        return L"";

    std::wstring text = buf;
    if (!name)
        return text;

    const std::wstring mark = L"%%";
    size_t pos = text.find(mark);

    if (pos == std::wstring::npos)
        return text + name;

    size_t nameLen = wcslen(name);
    while (pos != std::wstring::npos) {
        text.replace(pos, mark.length(), name);
        pos = text.find(mark, pos + nameLen);
    }
    return text;
}

void SetDlgItemResText(HWND hDlg, int idControl, UINT idMsg, LPCWSTR name)
{
    SetDlgItemTextW(hDlg, idControl, FormatResString(idMsg, name).c_str());
}

int MessageDefault(LPCWSTR text, UINT buttons, UINT icon, LPCWSTR title, HWND owner)
{
    wchar_t szTitle[64];

    if (!title) {
        if (!LoadStringW(g_hInst, MSYSERROR, szTitle, ARRAYSIZE(szTitle)))
            lstrcpyW(szTitle, L"Warning");
        title = szTitle;
    }

    if (!text || !*text)
        text = L"Unknown error.";


    UINT style = (buttons & MB_TYPEMASK) | (icon & MB_ICONMASK);

    return MessageBoxW(owner ? owner : g_hwndMain, text, title, style);
}

int MessageDefaultRes(UINT idMsg, UINT buttons, UINT icon, LPCWSTR title, LPCWSTR name, HWND owner)
{
    std::wstring text = FormatResString(idMsg, name);
    if (text.empty())
        text = L"Unknown error.";

    return MessageDefault(text.c_str(), buttons, icon, title, owner);
}