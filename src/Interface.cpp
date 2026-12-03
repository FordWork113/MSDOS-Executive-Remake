// PaintDirectory, PaintDrive, PaintDriveIcon, PaintPath, GetFileIndex

#include <windows.h>
#include "MainWnd.h"
#include "Interface.h"
#include "FileMGR.h"
#include "DriveMGR.h"

int rowHeight = 16;
int scrollPos = 0;

int colWidth = 106;      // ширина одного столбца (обновляется при отрисовке)
int visibleRows = 1;        // сколько строк влезает в окно (обновляется при отрисовке)
int visibleCols = 1;        // сколько столбцов влезает в окно (обновляется при отрисовке)

int driveSpaceX;

static RECT g_pathRect = {};          // область каталога в клиентских координатах окна
static bool g_pathTracking = false;   // кнопка зажата, мышь захвачена
static bool g_pathPressed = false;    // зажата и курсор сейчас над путём

void PaintDirectory(HWND hwnd, HDC hdc)
{
    RECT rc;
    GetClientRect(hwnd, &rc);
    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    if (width <= 0 || height <= 0) return;

    // 1. Создаём буфер в памяти (Double Buffering)
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, width, height);
    HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

    // Заливаем фон буфера белым цветом
    FillRect(memDC, &rc, (HBRUSH)(COLOR_WINDOW + 1));

    HFONT font = CreateFontW(10, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"System");
    HFONT boldFont = CreateFontW(10, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"System");
    HFONT oldFont = (HFONT)SelectObject(memDC, font);

    int availHeight = rc.bottom;
    if (availHeight < rowHeight) availHeight = rowHeight;
    visibleRows = max(1, availHeight / rowHeight);

    SetBkMode(memDC, TRANSPARENT);
    COLORREF clrSelBg = RGB(0, 0, 0);
    COLORREF clrSelText = RGB(255, 255, 255);
    COLORREF clrNormText = GetSysColor(COLOR_WINDOWTEXT);
    HBRUSH hSelBrush = CreateSolidBrush(clrSelBg);
    HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(0x81, 0x81, 0x81));

    int totalFiles = (int)files.size();

    if (viewMode == 0)
    {
        int maxNameWidth = 0;
        for (const auto& file : files) {
            wstring upper = file.name;
            ToUpperStr(upper);
            SIZE sz;
            GetTextExtentPoint32W(memDC, upper.c_str(), (int)upper.length(), &sz);
            if (sz.cx > maxNameWidth) maxNameWidth = sz.cx;
        }

        colWidth = maxNameWidth + 16;
        if (colWidth < 100) colWidth = 100;
        colWidth = ((colWidth + 7) / 8) * 8;
        visibleCols = max(1, (rc.right - 8) / colWidth);

        int index = scrollPos * visibleRows;
        for (int col = 0; col < visibleCols && index < totalFiles; ++col)
        {
            int colX = 8 + col * colWidth;
            if (colX >= rc.right) break;

            for (int row = 0; row < visibleRows && index < totalFiles; ++row)
            {
                int y = row * rowHeight;
                const auto& file = files[index];

                wstring FileName = ToUpperStr(file.name);

                bool bSelected = (index == selectedIndex);

                SetTextColor(memDC, GetSysColor(COLOR_WINDOWTEXT));
                SelectObject(memDC, file.directory ? boldFont : font);

                TextOutW(memDC, colX, y, FileName.c_str(), (int)FileName.length());

                if (bSelected)
                {
                    RECT selRect = { colX - 2, y, colX + colWidth - 4, y + rowHeight };

                    if (selRect.left < 0)          selRect.left = 0;
                    if (selRect.right > rc.right)   selRect.right = rc.right;
                    if (selRect.top < 0)          selRect.top = 0;
                    if (selRect.bottom > rc.bottom)  selRect.bottom = rc.bottom;

                    // 1. Инверсия
                    InvertRect(memDC, &selRect);

                    // 2. Тонкая рамка 1px
                    HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(0x81, 0x81, 0x81));
                    HPEN hOldPen = (HPEN)SelectObject(memDC, hBorderPen);
                    HBRUSH hOldBrush = (HBRUSH)SelectObject(memDC, GetStockObject(NULL_BRUSH));

                    Rectangle(memDC, selRect.left, selRect.top, selRect.right, selRect.bottom);

                    SelectObject(memDC, hOldPen);
                    SelectObject(memDC, hOldBrush);
                    DeleteObject(hBorderPen);

                    // 3. Чёрные углы
                    SetPixel(memDC, selRect.left, selRect.top, RGB(0, 0, 0));
                    SetPixel(memDC, selRect.right - 1, selRect.bottom - 1, RGB(0, 0, 0));
                } else {
                    SetTextColor(memDC, clrNormText);
                }

                ++index;
            }
        }
    } else {
        visibleCols = 1;
        colWidth = rc.right - 16;

        for (int row = 0; row < visibleRows && row < totalFiles; ++row)
        {
            int index = scrollPos + row;
            int y = row * rowHeight;
            const auto& file = files[index];

            // 1. Формируем отдельно имя файла (выровненное до 14 символов) и строку метаданных
            wstring name = ToUpperStr(file.name);

            wchar_t nameCol[32];
            swprintf_s(nameCol, L"%-14s", name.c_str());

            wchar_t infoCol[96];
            if (file.directory)
            {
                swprintf_s(infoCol, L"<DIR>");
            }
            else
            {
                uint64_t size = 0;
                SYSTEMTIME date = {}, time = {};
                GetFileSize(file.name, &size);
                GetFileDate(file.name, &date);
                GetFileTime(file.name, &time);

                swprintf_s(infoCol, L"%7llu  %02d/%02d/%02d  %02d:%02d",
                    size,
                    date.wDay, date.wMonth, date.wYear % 100,
                    time.wHour, time.wMinute);
            }

            SetTextColor(memDC, GetSysColor(COLOR_WINDOWTEXT));

            // 2. Рисуем имя файла жирным шрифтом и вычисляем его ширину в пикселях
            SelectObject(memDC, boldFont);
            int nameLen = (int)wcslen(nameCol);
            TextOutW(memDC, 8, y, nameCol, nameLen);

            SIZE szName = {};
            GetTextExtentPoint32W(memDC, nameCol, nameLen, &szName);

            // 3. Рисуем информацию обычным шрифтом сразу после имени файла
            SelectObject(memDC, font);
            TextOutW(memDC, 8 + szName.cx, y, infoCol, (int)wcslen(infoCol));

            bool bSelected = (index == selectedIndex);

            if (bSelected)
            {
                RECT selRect = { 6, y, 434, y + rowHeight };
                if (selRect.top < 0) selRect.top = 0;

                InvertRect(memDC, &selRect);

                HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(0x81, 0x81, 0x81));
                HPEN hOldPen = (HPEN)SelectObject(memDC, hBorderPen);
                HBRUSH hOldBrush = (HBRUSH)SelectObject(memDC, GetStockObject(NULL_BRUSH));

                Rectangle(memDC, selRect.left, selRect.top, selRect.right, selRect.bottom);

                SelectObject(memDC, hOldPen);
                SelectObject(memDC, hOldBrush);
                DeleteObject(hBorderPen);

                SetPixel(memDC, selRect.left, selRect.top, RGB(0, 0, 0));
                SetPixel(memDC, selRect.right - 1, selRect.bottom - 1, RGB(0, 0, 0));

            } else {
                SetTextColor(memDC, clrNormText);
            }
        }
    }

    // 2. Копируем готовый кадр из памяти на экран за один проход
    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

    // В конце PaintDirectory (Interface.cpp):
    static int prevColWidth = 0;
    if (colWidth != prevColWidth) {
        prevColWidth = colWidth;
        detectFileOver(hwnd);
    }

    // 3. Освобождаем ресурсы
    DeleteObject(hBorderPen);
    DeleteObject(hSelBrush);
    SelectObject(memDC, oldFont);
    DeleteObject(font);
    DeleteObject(boldFont);

    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);

}

void PaintDrive(HWND hwnd, HDC hdc) {
    if (dskList.empty()) {
        GetDrive();
    }

    wchar_t currentDrive = L'\0';
    if (!dirPath.empty() && dirPath.length() >= 2 && dirPath[1] == L':') {
        currentDrive = towupper(dirPath[0]);
    }

    HFONT hFont = (HFONT)GetStockObject(SYSTEM_FONT);
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    driveSpaceX = 7;
    int y = 4;
    int spacing = 12;

    for (wchar_t driveLetter : dskList) {
        bool bSelected = (driveLetter == currentDrive);

        PaintDriveIcon(hdc, driveSpaceX, y, driveLetter, bSelected);

        wchar_t szDrive[2] = { driveLetter, L'\0' };
        SIZE textSize;
        GetTextExtentPoint32W(hdc, szDrive, 1, &textSize);

        int itemWidth = textSize.cx + 35 + (2 * 3);
        driveSpaceX += itemWidth + spacing;
    }

    SelectObject(hdc, hOldFont);
}

void PaintDriveIcon(HDC hdc, int x, int y, wchar_t driveLetter, bool bSelected)
{
    const int iconWidth = 40;
    const int iconHeight = 16;
    const int padding = 2;

    int oldBkMode = SetBkMode(hdc, TRANSPARENT);
    COLORREF oldTextColor = GetTextColor(hdc);

    COLORREF fg = GetSysColor(COLOR_WINDOWTEXT);

    HPEN   hFgPen = CreatePen(PS_SOLID, 1, fg);
    HBRUSH hFgBrush = CreateSolidBrush(fg);

    HPEN   hOldPen = (HPEN)SelectObject(hdc, hFgPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

    wchar_t szDrive[2] = { driveLetter, L'\0' };
    SIZE textSize = {};
    GetTextExtentPoint32W(hdc, szDrive, 1, &textSize);

    int totalWidth = textSize.cx + iconWidth + (padding * 3);
    int totalHeight = iconHeight + (padding * 2);
    RECT rectTotal = { x, y, x + totalWidth, y + totalHeight };

    // Текст и иконка обычным системным цветом
    SetTextColor(hdc, fg);
    TextOutW(hdc, x + padding, y + padding, szDrive, 1);

    int iconX = x + textSize.cx + (padding * 2);
    int iconY = y + padding;

    RECT rectIcon = { iconX, iconY, iconX + iconWidth, iconY + iconHeight };
    FrameRect(hdc, &rectIcon, hFgBrush);

    int midY = iconY + (iconHeight / 2);
    MoveToEx(hdc, iconX + 3, midY, NULL);
    LineTo(hdc, iconX + iconWidth - 3, midY);

    int latchW = 7, latchH = 3;
    int latchX = iconX + (iconWidth - latchW) / 2;
    int latchY = midY - (latchH / 2);
    RECT rectLatch = { latchX, latchY, latchX + latchW, latchY + latchH };
    FillRect(hdc, &rectLatch, hFgBrush);

    // Выбранный диск — инвертируем всю область
    if (bSelected)
        InvertRect(hdc, &rectTotal);

    SetTextColor(hdc, oldTextColor);
    SetBkMode(hdc, oldBkMode);
    SelectObject(hdc, hOldPen);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hFgPen);
    DeleteObject(hFgBrush);
}

// Переводит Y-координату клика мыши (в клиентских координатах окна) в индекс

// элемента списка files. Возвращает -1, если клик пришёлся мимо списка.

// Преобразует координаты клика (x, y) в индекс элемента в files.
// Возвращает -1, если клик мимо строки.
int GetFileIndex(int x, int y) {
    if (y < 0) return -1;

    int relY = y + scrollPos;
    if (relY < 0) return -1;

    int row = relY / rowHeight;
    if (row < 0 || row >= visibleRows) return -1;

    int index = -1;
    if (viewMode == 0) {
        int col = (x - 8) / colWidth;
        if (col < 0 || col >= visibleCols) return -1;
        index = (scrollPos + col) * visibleRows + row;
    }
    else {
        // В режиме Details (Long) всегда 1 столбец на всю ширину окна
        if (x < 6 || x > colWidth + 10) return -1;
        index = scrollPos + row; // + (scrollPos / rowHeight), если скролл будет построчным
    }

    if (index < 0 || index >= (int)files.size()) return -1;
    return index;
}

void PaintPath(HWND hwnd, HDC hdc) {
    SetRectEmpty(&g_pathRect);        // чтобы не остался старый прямоугольник
    if (dirPath.empty())
        return;

    wchar_t currentDrive = L'\0';
    if (dirPath.length() >= 2 && dirPath[1] == L':')
        currentDrive = towupper(dirPath[0]);

    HFONT hOldFont = (HFONT)SelectObject(hdc, GetStockObject(SYSTEM_FONT));

    WCHAR volumeName[MAX_PATH] = { 0 };
    WCHAR rootPath[4] = { currentDrive, L':', L'\\', L'\0' };

    BOOL success = GetVolumeInformationW(
        rootPath, volumeName, ARRAYSIZE(volumeName),
        NULL, NULL, NULL, NULL, 0);

    // Часть 1: "C:МЕТКА " (не кликабельная)
    wstring prefix = wstring(1, currentDrive) + L":";
    if (success && volumeName[0]) {
        for (wchar_t* p = volumeName; *p; ++p)
            *p = towupper(*p);
        prefix += volumeName;
    }
    prefix += L" ";

    // Часть 2: "\WIN386" (кликабельная)
    wstring relPath = dirPath;
    if (relPath.length() >= 2 && relPath[1] == L':')
        relPath = relPath.substr(2);
    for (auto& ch : relPath)
        ch = towupper(ch);

    if (partialView && !currentFilter.empty() && currentFilter != L"*.*") {
        // Добавляем слэш, если путь не корневой ("\")
        if (relPath.empty() || relPath.back() != L'\\') {
            relPath += L"\\";
        }
        currentFilter = ToUpperStr(currentFilter);
        relPath += currentFilter;
    }

    const int y = 6;

    SIZE szPrefix = {}, szPath = {};
    GetTextExtentPoint32W(hdc, prefix.c_str(), (int)prefix.length(), &szPrefix);
    GetTextExtentPoint32W(hdc, relPath.c_str(), (int)relPath.length(), &szPath);

    int pathX = szPrefix.cx;
    g_pathRect = { pathX - 1, y, pathX + szPath.cx + 1, y + szPath.cy };

    SetBkMode(hdc, TRANSPARENT);

    SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
    TextOutW(hdc, 0, y, prefix.c_str(), (int)prefix.length());
    TextOutW(hdc, pathX, y, relPath.c_str(), (int)relPath.length());

    if (g_pathPressed) {              // инверсия: чёрный фон, белый текст
        InvertRect(hdc, &g_pathRect);
    }

    SelectObject(hdc, hOldFont);
}

static void InvalidatePathRect(HWND hwnd) {
    RECT r = g_pathRect;
    InflateRect(&r, 2, 2);
    InvalidateRect(hwnd, &r, TRUE);
}

// true: нажатие пришлось на путь и обработано
bool PathMouseDown(HWND hwnd, int x, int y) {
    POINT pt = { x, y };
    if (IsRectEmpty(&g_pathRect) || !PtInRect(&g_pathRect, pt))
        return false;

    g_pathTracking = true;
    g_pathPressed = true;
    SetCapture(hwnd);
    InvalidatePathRect(hwnd);
    return true;
}

bool PathMouseMove(HWND hwnd, int x, int y) {
    if (!g_pathTracking)
        return false;

    POINT pt = { x, y };
    bool inside = PtInRect(&g_pathRect, pt) != FALSE;
    if (inside != g_pathPressed) {    // курсор ушёл с пути или вернулся
        g_pathPressed = inside;
        InvalidatePathRect(hwnd);
    }
    return true;
}

bool PathMouseUp(HWND hwnd, int x, int y) {
    if (!g_pathTracking)
        return false;

    bool press = g_pathPressed;        // отпустили над путём?
    g_pathTracking = false;
    g_pathPressed = false;
    ReleaseCapture();

    InvalidatePathRect(hwnd);
    UpdateWindow(hwnd);               // снять подсветку до открытия диалога

    if (press)                         // то же самое, что выбор Special → Change Directory...
    SendMessageW(
        GetParent(hwnd),
        WM_COMMAND,
        MAKEWPARAM(CHDIR, 0),
        0
    );

    return true;
}

void PathCaptureLost(HWND hwnd) {     // захват отобрали (Alt+Tab, всплывшее окно)
    if (g_pathTracking) {
        g_pathTracking = false;
        g_pathPressed = false;
        InvalidatePathRect(hwnd);
    }
}