#pragma once

#include <windows.h>
#include <string>

using namespace std;

int MessageDefault(LPCWSTR text, UINT buttons, UINT icon, LPCWSTR title, HWND owner = nullptr);
int MessageDefaultRes(UINT idMsg, UINT buttons = MB_OK, UINT icon = MB_ICONEXCLAMATION,
    LPCWSTR title = nullptr, LPCWSTR name = nullptr, HWND owner = nullptr);

wstring FormatResString(UINT idMsg, LPCWSTR name = nullptr);
void SetDlgItemResText(HWND hDlg, int idControl, UINT idMsg, LPCWSTR name = nullptr);