// MEMORY MANAGER
// 
// Класс для вычислений памяти. 
//
// Создан 19/09/2026

#include "framework.h"

#include "FileMGR.h"

// Функция вычисляющая свободного места на текущем диске
bool GetDriveFreeMEM(LPCWSTR szDrivePath, wchar_t* szOutBuffer, size_t bufferSize) {
    ULARGE_INTEGER free;
    ULARGE_INTEGER totalMem;
    ULARGE_INTEGER totalFree;

    BOOL DriveMEM = GetDiskFreeSpaceExW(
        szDrivePath,                  // Путь к диску (например, L"C:\\")
        &free,  // Доступно пользователю
        &totalMem,          // Общий объем диска
        &totalFree     // Всего свободного места
    );

    if (DriveMEM) {
        ULONGLONG freeKB = free.QuadPart / 1024;
        swprintf_s(szOutBuffer, bufferSize, L"%lluK", freeKB);
        return true;
    }

    swprintf_s(szOutBuffer, bufferSize, L"N/A");
    return false;
}

// Функция вычисляющая объём свободной оп памяти
bool GetRAMFreeMEM(wchar_t* szOutBuffer, size_t bufferSize) {
    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(memStatus);

    if (GlobalMemoryStatusEx(&memStatus)) {
        DWORDLONG freeRamKB = memStatus.ullAvailPhys / 1024;
        swprintf_s(szOutBuffer, bufferSize, L"%lluK", freeRamKB);
        return true;
    }

    swprintf_s(szOutBuffer, bufferSize, L"N/A");
    return false;
}

// Эта функция будет нужна для вычисления размеров файла
bool GetFileSize(const wstring& file, uint64_t* size)
{
    if (file.empty() || !size) {
        return false;
    }

    wstring fullPath = dirPath;
    if (!fullPath.empty() && fullPath.back() != L'\\') {
        fullPath += L'\\';
    }

    fullPath += file;

    WIN32_FILE_ATTRIBUTE_DATA data = {};
    if (!GetFileAttributesExW(fullPath.c_str(), GetFileExInfoStandard, &data)) {
        return false;
    }

    *size = ((uint64_t)data.nFileSizeHigh << 32) | data.nFileSizeLow;
    return true;
}

bool GetFileDate(const wstring& file, SYSTEMTIME* date)
{
    if (file.empty() || !date) {
        return false;
    }

    wstring fullPath = dirPath;
    if (!fullPath.empty() && fullPath.back() != L'\\') {
        fullPath += L'\\';
    }

    fullPath += file;

    WIN32_FILE_ATTRIBUTE_DATA data = {};
    if (!GetFileAttributesExW(fullPath.c_str(), GetFileExInfoStandard, &data)) {
        return false;
    }

    FILETIME localFileTime;
    if (!FileTimeToLocalFileTime(&data.ftLastWriteTime, &localFileTime)) {
        return false;
    }

    SYSTEMTIME st;
    if (!FileTimeToSystemTime(&localFileTime, &st)) {
        return false;
    }

    date->wYear = st.wYear;
    date->wMonth = st.wMonth;
    date->wDay = st.wDay;

    date->wHour = date->wMinute = date->wSecond = date->wMilliseconds = 0;
    date->wDayOfWeek = 0;

    return true;
}

bool GetFileTime(const wstring& file, SYSTEMTIME* time)
{
    if (file.empty() || !time) {
        return false;
    }

    wstring fullPath = dirPath;
    if (!fullPath.empty() && fullPath.back() != L'\\') {
        fullPath += L'\\';
    }

    fullPath += file;

    WIN32_FILE_ATTRIBUTE_DATA data = {};
    if (!GetFileAttributesExW(fullPath.c_str(), GetFileExInfoStandard, &data)) {
        return false;
    }

    FILETIME localFileTime;
    if (!FileTimeToLocalFileTime(&data.ftLastWriteTime, &localFileTime)) {
        return false;
    }

    SYSTEMTIME st;
    if (!FileTimeToSystemTime(&localFileTime, &st)) {
        return false;
    }

    time->wHour = st.wHour;
    time->wMinute = st.wMinute;
    time->wSecond = st.wSecond;
    time->wMilliseconds = st.wMilliseconds;

    time->wYear = time->wMonth = time->wDay = 0;
    time->wDayOfWeek = 0;

    return true;
}