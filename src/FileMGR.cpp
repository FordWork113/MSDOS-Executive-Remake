// FILE MANAGER
// Создан 15.09.2026

#include <windows.h>
#include <shlwapi.h>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>

#pragma comment(lib, "Shlwapi.lib")

#include "MSDOS.h"
#include "MainWnd.h"
#include "MsgHandler.h"

using namespace std;

SortMode currentSort = S_NAME;

vector<FileEntry> files;      // отфильтрованный список — именно он рисуется на экране
vector<FileEntry> allFiles;   // полный список файлов текущей папки, без фильтра
wstring currentFilter = L"*.*"; // текущая маска фильтра ("*.*" = показывать всё)
wstring dirPath;

int selectedIndex = -1;

void ApplyFilter();
void SortFiles();

bool FindFile(const wstring& file);
void FindWnd(HWND hWnd, const wstring& entry);
bool CheckDirectory(const wstring& path);

// Имя выбранного файла (пустая строка, если ничего не выбрано)
static wstring SelectedName()
{
    if (selectedIndex >= 0 && selectedIndex < (int)files.size())
        return files[selectedIndex].name;
    return L"";
}

// Выбирает файл по имени; если его нет в списке, выбирается первый элемент
static void SelectByName(const wstring& name)
{
    selectedIndex = -1;

    if (!name.empty()) {
        for (int i = 0; i < (int)files.size(); ++i) {
            if (files[i].name == name) {
                selectedIndex = i;
                break;
            }
        }
    }

    if (selectedIndex < 0 && !files.empty())
        selectedIndex = 0;
}

void GetDIRPath()
{
    wchar_t buffer[MAX_PATH];

    DWORD len = GetCurrentDirectoryW(
        MAX_PATH,
        buffer
    );

    if (len > 0 && len < MAX_PATH)
        dirPath = buffer;
    else
        dirPath = L"";
}

bool ChangeDIR(HWND hWnd, const wstring& path)
{
    if (!SetCurrentDirectoryW(path.c_str())) {
        MessageDefaultRes(ECHDIR, MB_OK, MB_ICONWARNING, nullptr, path.c_str());
        return false;
    }

    return true;
}

static wstring GetExtension(const wstring& name)
{
    size_t dot = name.find_last_of(L'.');
    return (dot == wstring::npos) ? L"" : name.substr(dot + 1);
}

void ReadDirectory()
{
    wstring prevDir = dirPath;        // папка до чтения
    wstring prevName = SelectedName(); // выбранный файл до чтения

    files.clear();
    allFiles.clear();
    selectedIndex = -1;                // если каталог не прочитается, выбора нет

    GetDIRPath();

    WIN32_FIND_DATAW data;
    HANDLE hFind = FindFirstFileW(L"*", &data);

    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        // Пропускаем "." и ".."
        if (wcscmp(data.cFileName, L".") == 0 ||
            wcscmp(data.cFileName, L"..") == 0)
            continue;

        FileEntry entry;
        entry.name = data.cFileName;
        entry.directory = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;

        // расширение
        size_t dot = entry.name.find_last_of(L'.');
        entry.ext = (!entry.directory && dot != wstring::npos && dot > 0)
            ? entry.name.substr(dot + 1)
            : L"";

        // размер
        entry.size = ((uint64_t)data.nFileSizeHigh << 32) | data.nFileSizeLow;

        // дата изменения (FILETIME → 64-бит)
        ULARGE_INTEGER ul;
        ul.LowPart = data.ftLastWriteTime.dwLowDateTime;
        ul.HighPart = data.ftLastWriteTime.dwHighDateTime;
        entry.lastWrite = ul.QuadPart;

        allFiles.push_back(entry);

    } while (FindNextFileW(hFind, &data));

    FindClose(hFind);

    /*sort(allFiles.begin(), allFiles.end(), [](const FileEntry& a, const FileEntry& b) {
        if (a.directory != b.directory) {
            return a.directory > b.directory; // true (папка) идёт раньше false (файл)
        }

        // Сравнение без учёта регистра, чтобы "Apple" и "apple" не разъезжались
        wstring nameA = a.name, nameB = b.name;
        for (auto& ch : nameA) ch = towlower(ch);
        for (auto& ch : nameB) ch = towlower(ch);
        return nameA < nameB;
        });*/

    SortFiles();
    ApplyFilter();

    SelectByName(dirPath == prevDir ? prevName : L"");
}

bool MatchesFilter(const wstring& fileName, const wstring& filterMask)
{
    if (filterMask.empty() || filterMask == L"*.*" || filterMask == L"*") {
        return true;
    }

    size_t start = 0;
    while (start <= filterMask.size()) {
        size_t sep = filterMask.find(L';', start);
        wstring pattern = (sep == wstring::npos)
            ? filterMask.substr(start)
            : filterMask.substr(start, sep - start);

        // Обрезаем пробелы по краям отдельного шаблона
        size_t first = pattern.find_first_not_of(L" \t");
        if (first != wstring::npos) {
            size_t last = pattern.find_last_not_of(L" \t");
            pattern = pattern.substr(first, last - first + 1);

            if (PathMatchSpecW(fileName.c_str(), pattern.c_str())) {
                return true;
            }
        }

        if (sep == wstring::npos) break;
        start = sep + 1;
    }

    return false;
}

// Применяет currentFilter к allFiles и формирует files — список, который реально рисуется.
// Папки всегда проходят фильтр (стандартное поведение файловых менеджеров вроде NC/FAR).
void ApplyFilter()
{
    files.clear();
    files.reserve(allFiles.size());

    for (const auto& entry : allFiles) {
        if (entry.directory || MatchesFilter(entry.name, currentFilter)) {
            files.push_back(entry);
        }
    }
}

// Устанавливает новую маску фильтра (например, L"*.txt" или L"*.exe;*.bat")
// и сразу пересчитывает отображаемый список files из уже прочитанного allFiles.
void SetFileFilter(const wstring& filterMask)
{
    wstring keep = SelectedName();

    currentFilter = filterMask.empty() ? L"*.*" : filterMask;
    ApplyFilter();
    //update();

    SelectByName(keep);
}

// Сбрасывает фильтр — показываются все файлы и папки
void ResetFileFilter()
{
    SetFileFilter(L"*.*");
    //update();
}

bool MakeDirectory(LPCTSTR DirName) {
    if (CreateDirectory(DirName, NULL)) {
        printf("Make dir\n");
        return true;
    }

    return false;
}

// File operations


void RunFunc(HWND hwndDlg, int idControl, bool min) {
    wchar_t szBuffer[1024] = {};      // с запасом: имя + аргументы
    UINT uLen = GetDlgItemTextW(hwndDlg, idControl, szBuffer, ARRAYSIZE(szBuffer));
    if (uLen == 0) return;

    PathRemoveBlanksW(szBuffer);      // пробелы по краям
    if (!szBuffer[0]) return;

    wchar_t file[1024];
    LPCWSTR args = nullptr;

    if (PathFileExistsW(szBuffer)) {
        // Вся строка — существующий файл (в том числе путь с пробелами без кавычек)
        wcscpy_s(file, szBuffer);
    }
    else {
        // Иначе делим на "программа" и "аргументы"
        wcscpy_s(file, szBuffer);
        PathRemoveArgsW(file);        // убирает аргументы из file
        PathUnquoteSpacesW(file);     // снимает кавычки: "C:\A B\x.exe" -> C:\A B\x.exe

        args = PathGetArgsW(szBuffer);        // указатель на аргументы внутри строки
        if (args && !*args) args = nullptr;   // аргументов нет
    }

    HINSTANCE hRun = ShellExecuteW(
        hwndDlg,                                  // родительское окно
        L"open",                                  // операция
        file,                                     // программа или документ
        args,                                     // аргументы
        dirPath.empty() ? nullptr : dirPath.c_str(),   // рабочая папка запускаемой программы
        min ? SW_SHOWMINNOACTIVE : SW_SHOWNORMAL
    );

    //wstring fileStr(file);

    // ShellExecute при успехе возвращает значение > 32
    if ((INT_PTR)hRun <= 32) {
        MessageDefaultRes(ECANTRUN, MB_OK, MB_ICONWARNING, nullptr, file, hwndDlg);
    } else {
        printf("File run\n");
    }

    EndDialog(hwndDlg, IDOK);
}

bool RenameOp(const wstring& oldName, const wstring& newName, HWND hWnd) {
    if (!FindFile(oldName)) {
        FindWnd(hWnd, oldName);
        return false;
    }

    if (oldName.empty() || newName.empty()) {
        return false;
    }

    if (MoveFileW(oldName.c_str(), newName.c_str())) {
        printf("Rename file\n");
        return true;
    } else {
        MessageDefaultRes(ERENAMING, MB_OK, MB_ICONWARNING, nullptr, oldName.c_str(), hWnd);
    }
    
    return false;
}

bool DeleteOp(const wstring& fileEntiry, HWND hWnd) {
    if (!FindFile(fileEntiry)) {
       FindWnd(hWnd, fileEntiry);
       return false;
    }

    if (files[selectedIndex].directory) {
        if (!CheckDirectory(fileEntiry)) {
            MessageDefaultRes(EDIRNOTEMPTY, MB_OK, MB_ICONWARNING, nullptr, fileEntiry.c_str(), hWnd);
            return false;
        }

        // Удаляем пустую папку
        if (RemoveDirectoryW(fileEntiry.c_str())) {
            printf("Delete directory\n");
            return true;
        }
    }

    if (DeleteFileW(fileEntiry.c_str())) {
       printf("Delete file\n");
       return true;
    } else {
       MessageDefaultRes(ECANTDEL, MB_OK, MB_ICONWARNING, nullptr, fileEntiry.c_str(), hWnd);
       return false;
    }

    return false;
}

bool CopyOp(const wchar_t* source, const wchar_t* dest, HWND hWnd)
{

    if (!source || !source[0] || !dest || !dest[0])
        return false;

    wchar_t sourceFull[MAX_PATH] = {};
    wchar_t destFull[MAX_PATH] = {};
    wchar_t fileName[MAX_PATH] = {};

    // Получаем полный путь к исходному файлу
    DWORD len = GetFullPathNameW(
        source,
        ARRAYSIZE(sourceFull),
        sourceFull,
        nullptr
    );

    if (len == 0 || len >= ARRAYSIZE(sourceFull))
        return false;

    // Проверяем, что источник существует и является файлом
    DWORD attributes = GetFileAttributesW(sourceFull);

    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY))
    {
        FindWnd(hWnd, source);
        return false;
    }

    // Извлекаем имя файла из исходного пути
    const wchar_t* name = wcsrchr(sourceFull, L'\\');

    if (name)
        name++;
    else
        name = sourceFull;

    wcscpy_s(fileName, name);

    // Получаем полный путь назначения
    len = GetFullPathNameW(
        dest,
        ARRAYSIZE(destFull),
        destFull,
        nullptr
    );

    if (len == 0 || len >= ARRAYSIZE(destFull))
        return false;

    // Если назначение — папка, добавляем к ней имя исходного файла
    DWORD destAttributes = GetFileAttributesW(destFull);

    if (destAttributes != INVALID_FILE_ATTRIBUTES &&
        (destAttributes & FILE_ATTRIBUTE_DIRECTORY))
    {
        size_t destLen = wcslen(destFull);

        if (destLen > 0 && destFull[destLen - 1] != L'\\')
            wcscat_s(destFull, L"\\");

        wcscat_s(destFull, fileName);
    }

    // Запрещаем копирование файла самого в себя
    if (CompareStringOrdinal(
        sourceFull, -1,
        destFull, -1,
        TRUE) == CSTR_EQUAL)
    {
        return false;
    }

    // TRUE — не перезаписывать существующий файл
    return CopyFileW(sourceFull, destFull, FALSE) != FALSE;
}

// Выделяет элемент по индексу (или снимает выделение, если index == -1)
// и просит окно перерисоваться.

void SelectFile(HWND hWnd, int index) {
    if (index == selectedIndex) {
        return; // ничего не изменилось — лишняя перерисовка не нужна
    }

    selectedIndex = index;

    if (hWnd != NULL) {
        InvalidateRect(hWnd, NULL, TRUE);
        printf("File selected\n");
    }
}

void HandleFileListClick(HWND hWnd, int x, int y) {
    int index = GetFileIndex(x, y);
    if (index < 0) {
        return;                // мимо списка: оставляем последний выбранный файл
    }

    SelectFile(hWnd, index);
}

void HandleFileClick(HWND hWnd, int x, int y)
{
    int index = GetFileIndex(x, y);
    if (index < 0 || index >= (int)files.size())
        return;

    const FileEntry& entry = files[index];

    // Папка → заходим
    if (entry.directory)
    {
        if (ChangeDIR(hWnd, entry.name))
        {
            update(hWnd);
            printf("Dir changed\n");
        }
        else
        {
            MessageDefaultRes(ECHDIR, MB_OK, MB_ICONWARNING, nullptr, entry.name.c_str());
        }
        return;
    }

    // Файл → запускаем
    wstring fullPath = dirPath;
    if (!fullPath.empty() && fullPath.back() != L'\\')
        fullPath += L'\\';
    fullPath += entry.name;

    HINSTANCE hRun = ShellExecuteW(
        hWnd,                   // родительское окно
        L"open",                // операция
        fullPath.c_str(),       // файл
        NULL,                   // параметры
        NULL,                   // рабочая папка (текущая)
        SW_SHOWNORMAL           // показать нормально
    );

    // ShellExecute возвращает значение > 32 при успехе
    if ((INT_PTR)hRun <= 32) {
       MessageDefaultRes(ECANTRUN, MB_OK, MB_ICONWARNING, nullptr, entry.name.c_str(), hWnd);
    } else {
       printf("File run\n");
    }
}

wstring GetFileInfo(const wstring& file)
{
    wstring name = file;
    wstring extension = L"";
    uint64_t size = 0;
    SYSTEMTIME date = {}, time = {};

    if (!GetFileSize(file, &size) ||
        !GetFileDate(file, &date) ||
        !GetFileTime(file, &time))
    {
        return file + L"(info unavailable)";
    }

    if (!files[selectedIndex].directory)
    {
        size_t dot = file.find_last_of(L'.');

        if (dot != wstring::npos && dot > 0)
        {
            name = file.substr(0, dot);
            extension = file.substr(dot);
        }
    }

    wchar_t buf[MAX_PATH + 64];
    if (files[selectedIndex].directory)
    {
        swprintf_s(buf, L"%-13s <DIR>", file.c_str());
    } else {
        swprintf_s(buf, ARRAYSIZE(buf),
            L"%-8s %-2s %8llu  %02d/%02d/%02d   %02d:%02d",
            name.c_str(),
            extension.c_str(),
            size,
            date.wDay, date.wMonth, date.wYear % 100,
            time.wHour, time.wMinute);
    }


    _wcsupr_s(buf, ARRAYSIZE(buf));

    return buf;
}

wstring GetFileInfoString() {
    if (selectedIndex < 0 || selectedIndex >= (int)files.size()) {
        return L"";
    }

    return GetFileInfo(files[selectedIndex].name);
}

// Вставляет имя выбранного файла в поле ввода диалога и выделяет его текст
wstring FillSelectedName(HWND hDlg, int idControl)
{
    if (selectedIndex < 0 || selectedIndex >= (int)files.size())
        return L"";

    wstring name = files[selectedIndex].name;     // копия, список files не портим
    for (auto& ch : name)
        ch = towupper(ch);

    SetDlgItemTextW(hDlg, idControl, name.c_str());
    return name;
}

void SelectedNameDlg(HWND hDlg, int idControl) {
    SendDlgItemMessageW(hDlg, idControl, EM_SETSEL, 0, -1);   // выделить, чтобы набор заменял имя
}

bool IsValidFilter(const wchar_t* mask) {
    if (!mask || mask[0] == L'\0') {
        return false; // Пустая строка
    }

    int dotCount = 0;
    const wchar_t* invalidChars = L";, /\\:<>|\"";

    for (const wchar_t* p = mask; *p != L'\0'; ++p) {
        // Запрещаем пробелы, разделители нескольких масок (;, ) и недопустимые символы путей
        if (wcschr(invalidChars, *p) != nullptr) {
            return false;
        }
        if (*p == L'.') {
            dotCount++;
        }
    }

    // Должна быть ровно одна точка, и она не может быть первым или последним символом
    // (соответствует шаблону "*.*", где есть часть до точки и расширение после)
    size_t len = wcslen(mask);
    if (dotCount != 1 || mask[0] == L'.' || mask[len - 1] == L'.') {
        return false;
    }

    return true;
}

bool FindFile(const wstring& file) {
    DWORD ex = GetFileAttributesW(file.c_str());

    return (ex != INVALID_FILE_ATTRIBUTES &&
        !(ex & FILE_ATTRIBUTE_DIRECTORY));
}

void FindWnd(HWND hWnd, const wstring& entry) {
    MessageDefaultRes(
        ECANTFIND,
        MB_OK,
        MB_ICONWARNING,
        nullptr,
        entry.c_str(),
        hWnd
    );
}

bool CheckDirectory(const wstring& path)
{
    wstring searchPath = path;

    if (!searchPath.empty() && searchPath.back() != L'\\') {
        searchPath += L'\\';
    }

    searchPath += L'*';

    WIN32_FIND_DATAW findData = {};
    HANDLE hFind = FindFirstFileW(searchPath.c_str(), &findData);

    if (hFind == INVALID_HANDLE_VALUE) {
        return false;
    }

    bool isEmpty = true;

    do {
        if (wcscmp(findData.cFileName, L".") != 0 &&
            wcscmp(findData.cFileName, L"..") != 0) {
            isEmpty = false;
            break;
        }
    } while (FindNextFileW(hFind, &findData));

    FindClose(hFind);

    return isEmpty;
}

// Сравнение без учёта регистра
static int CompareNoCase(const wstring& a, const wstring& b)
{
    return CompareStringOrdinal(
        a.c_str(), (int)a.length(),
        b.c_str(), (int)b.length(),
        TRUE) - CSTR_EQUAL;
}

static bool FileCompare(const FileEntry& a, const FileEntry& b)
{
    // Папки всегда выше файлов
    if (a.directory != b.directory)
        return a.directory > b.directory;

    switch (currentSort)
    {
    case S_DATE:
        if (a.lastWrite != b.lastWrite)
            return a.lastWrite > b.lastWrite;   // новые сверху
        break;

    case S_SIZE:
        if (!a.directory && a.size != b.size)
            return a.size > b.size;             // большие сверху
        break;

    case S_KIND:
    {
        int c = CompareNoCase(a.ext, b.ext);
        if (c != 0)
            return c < 0;
        break;
    }

    case S_NAME:
    default:
        break;
    }

    // При равенстве — по имени
    return CompareNoCase(a.name, b.name) < 0;
}

void SortFiles()
{
    sort(allFiles.begin(), allFiles.end(), FileCompare);
    ApplyFilter();
}

void SetSortMode(HWND hWnd, SortMode mode)
{
    if (currentSort == mode)
        return;

    currentSort = mode;

    wstring keep = SelectedName();
    SortFiles();
    SelectByName(keep);

    if (hWnd)
        InvalidateRect(hWnd, NULL, TRUE);
}