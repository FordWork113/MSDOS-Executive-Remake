#include "framework.h"

extern int visibleRows;
extern int rowHeight;
extern int colWidth;
extern int scrollPos;

void SelectPaint(HWND hwnd, HDC hdc, const RECT& rc, int x, int y);
void PaintDirectory(HWND hwnd, HDC hdc);
void PaintDrive(HWND hwnd, HDC hdc);
void PaintDriveIcon(HDC hdc, int x, int y, wchar_t driveLetter, bool bSelected);
void PaintPath(HWND hwnd, HDC hdc);

int GetFileIndex(int x, int y);
RECT GetFileItemRect(HWND hWnd, int index);

bool PathMouseDown(HWND hwnd, int x, int y);
bool PathMouseMove(HWND hwnd, int x, int y);
bool PathMouseUp(HWND hwnd, int x, int y);
void PathCaptureLost(HWND hwnd);
void GenerateDiskForm(HWND hWnd, LPCWSTR disk, int id, int x, bool start);