#pragma once

INT_PTR CALLBACK PrintMsg(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
void PrintOp(HWND hwndDlg, int idControl);
bool CheckPrinter();