// GetDrive, SetVolumeName, HandleDriveClick, FormatDrive

#include <Shlobj.h>
#include <windows.h>
#include <stdio.h>

#include "MSDOS.h"
#include "MainWnd.h"
#include "MsgHandler.h"
#include "DriveMGR.h"

wstring dskList;
wchar_t selectedDrive = L'\0';
static DWORD lastDrive = 0;

wstring GetDrive() {
    dskList.clear();
    DWORD DSK = GetLogicalDrives();

    for (char i = 0; i < 26; i++) {
        if (DSK & (1 << i)) {
            dskList += (wchar_t)(L'A' + i);
        }
    }

    return dskList;
}

static bool ChangeDrive(HWND hWnd, wchar_t drive)
{
    wchar_t path[4] = { drive, L':', L'\\', L'\0' };

    while (!SetCurrentDirectoryW(path))
    {
        wchar_t msg[64];
        swprintf_s(msg, L"Cannot read from drive %c:", drive);

        // владелец hWnd: сообщение поверх главного окна
        if (MessageDefault(msg, MB_RETRYCANCEL, MB_ICONERROR, L"System Error", hWnd) != IDRETRY)
            return false;                 // Cancel (или закрытие окна): отказываемся
        // IDRETRY: цикл повторяет попытку
    }
    return true;
}

// Предполагаем, что у вас уже есть что-то вроде:
// extern int  g_nDriveCount;          // сколько дисков нарисовали
// extern char g_szDrives[];           // массив букв 'A','B','C'...
// или просто используем стандартный способ перечисления дисков

void HandleDriveClick(HWND hWnd, int x, int y)
{
    // Панель дисков рисуется начиная с y = 4
    // Высота одного элемента ≈ 20 (iconHeight 16 + padding*2)
    const int PANEL_TOP = 4;
    const int PANEL_HEIGHT = 22;   // небольшой запас

    if (y < PANEL_TOP || y > PANEL_TOP + PANEL_HEIGHT)
        return;   // клик не по панели дисков

    // Если список дисков ещё не получен
    if (dskList.empty())
        GetDrive();

    // Те же константы, что использует PaintDrive / PaintDriveIcon
    const int startX = 7;
    const int spacing = 12;
    const int iconWidth = 40;   // из PaintDriveIcon
    const int padding = 2;

    // Нам нужен HDC, чтобы измерить ширину буквы так же, как при отрисовке
    HDC hdc = GetDC(hWnd);
    HFONT hFont = (HFONT)GetStockObject(SYSTEM_FONT);
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    int curX = startX;
    wchar_t clickedDrive = L'\0';

    for (wchar_t driveLetter : dskList)
    {
        // Ширина буквы
        wchar_t szDrive[2] = { driveLetter, L'\0' };
        SIZE textSize = {};
        GetTextExtentPoint32W(hdc, szDrive, 1, &textSize);

        // Полная ширина элемента (точно как в PaintDriveIcon + PaintDrive)
        // totalWidth = textSize.cx + iconWidth + (padding * 3)
        int itemWidth = textSize.cx + iconWidth + (padding * 3);

        // Проверяем, попал ли клик в этот элемент
        if (x >= curX && x < curX + itemWidth)
        {
            clickedDrive = driveLetter;
            break;
        }

        // Переходим к следующему диску (как в PaintDrive)
        curX += itemWidth + spacing;
    }

    SelectObject(hdc, hOldFont);
    ReleaseDC(hWnd, hdc);

    // Не попали ни в один диск
    if (clickedDrive == L'\0')
        return;

    // Формируем путь "X:\"
    wchar_t newPath[4] = { clickedDrive, L':', L'\\', L'\0' };

    // Меняем текущий диск
    if (ChangeDrive(hWnd, clickedDrive))
    {
        GetDrive();          // обновить dskList (на всякий случай)
        update(GetParent(hWnd));

        printf("Drive select\n");
    }

    update(hWnd);
}

bool SetVolumeName(const wchar_t* drive, const wchar_t* name) {
    if (!drive || !drive[0]) {
        return false;
    }

    if (!SetVolumeLabelW(drive, name))
    {
        printf("Cannot rename volume!\n");
        return false;
    }

    printf("Volume renamed\n");
    return true;
}

bool GetVolumeName(HWND hDlg, int idControl)
{
    if (dirPath.length() < 2 || dirPath[1] != L':')
        return false;

    wchar_t currentDrive = towupper(dirPath[0]);

    WCHAR rootPath[4] = {
        currentDrive, L':', L'\\', L'\0'
    };

    WCHAR volumeName[MAX_PATH] = {};

    BOOL success = GetVolumeInformationW(
        rootPath,
        volumeName,
        ARRAYSIZE(volumeName),
        NULL,
        NULL,
        NULL,
        NULL,
        0
    );

    for (auto& ch : volumeName)
        ch = towupper(ch);

    if (success)
    {
        SetDlgItemTextW(hDlg, idControl, volumeName);
        return true;
    }

    return false;
}

bool FormatDrive(HWND HWnd, int drive) {
    SHFormatDrive(HWnd, drive, SHFMT_ID_DEFAULT, SHFMT_OPT_FULL);
    printf("Lets format drive\n");
    return true;
}

int CalcDiskBarWidth(HWND hWnd) {
    if (dskList.empty()) {
        GetDrive();
    }

    const int startX = 7;
    const int spacing = 12;
    const int iconWidth = 40;
    const int padding = 2;

    HDC hdc = GetDC(hWnd);
    HFONT hFont = (HFONT)GetStockObject(SYSTEM_FONT);
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    int curX = startX;
    for (wchar_t driveLetter : dskList) {
        wchar_t szDrive[2] = { driveLetter, L'\0' };
        SIZE textSize = {};
        GetTextExtentPoint32W(hdc, szDrive, 1, &textSize);

        int itemWidth = textSize.cx + iconWidth + (padding * 3);
        curX += itemWidth + spacing;
    }

    SelectObject(hdc, hOldFont);
    ReleaseDC(hWnd, hdc);

    // Убираем лишний spacing после последнего диска и оставляем небольшой правый отступ
    int totalWidth = (dskList.empty()) ? 60 : (curX - spacing + startX);
    return totalWidth;
}

// Проверка появления или извлечения дисков
bool CheckDrives(HWND hParent) {
    DWORD currentMask = GetLogicalDrives();
    if (currentMask == lastDrive) {
        return false; // Состав дисков не изменился
    }

    DWORD addedDrives = currentMask & ~lastDrive;
    GetDrive(); // Обновляем dskList и lastDriveMask

    if (hParent && IsWindow(hParent)) {
        ResizeWnd(hParent); // Пересчитываем ширину DiskBar и сдвигаем PathBar
    }

    // Если появился новый диск — уведомляем (опционально) и обновляем интерфейс
    if (addedDrives != 0) {
        for (int i = 0; i < 26; i++) {
            if (addedDrives & (1 << i)) {
                wchar_t newDriveLetter = (wchar_t)(L'A' + i);
                printf("New drive detected: %c:\\\n", (char)newDriveLetter);
            }
        }
    }

    return true;
}