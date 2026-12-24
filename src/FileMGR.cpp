#include <windows.h>
#include <shlwapi.h>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>

#pragma comment(lib, "Shlwapi.lib")

#include "MSDOS.hpp"
#include "MainWnd.hpp"
#include "MsgHandler.hpp"

using namespace std;

SortMode currentSort = S_NAME;

vector<FileEntry> files;
vector<FileEntry> allFiles;
vector<bool> selectedFiles;
wstring currentFilter = L"*.*";
wstring dirPath;

int selectedIndex = -1;

void ApplyFilter();
void SortFiles();

bool FindFile(const wstring& file);
void FindWnd(HWND hWnd, const wstring& entry);
bool CheckDirectory(const wstring& path);

void SelectTest(int index, bool clearPrevious);

const wchar_t* programFilter = L"*.exe;*.com;*.bat;*.cmd;*.pif;*.lnk";

static wstring SelectedName()
{
    if (selectedIndex >= 0 && selectedIndex < (int)files.size()) {
        return files[selectedIndex].name;
    }

    return L"";
}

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

    if (selectedIndex < 0 && !files.empty()) {
        selectedIndex = 0;
    }
}

void GetDIRPath()
{
    wchar_t buffer[MAX_PATH];

    DWORD len = GetCurrentDirectoryW(
        MAX_PATH,
        buffer
    );

    if (len > 0 && len < MAX_PATH) {
        dirPath = buffer;
    } else {
        dirPath = L"";
    }
}

bool ChangeDIR(HWND hWnd, const wstring& path)
{
    wstring name = ToUpperStr(path);

    if (!SetCurrentDirectoryW(path.c_str())) {
        MessageDefaultRes(ECHDIR, MB_OK, MB_ICONWARNING, nullptr, name.c_str());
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
    wstring prevDir = dirPath;
    wstring prevName = SelectedName();

    files.clear();
    allFiles.clear();
    selectedIndex = -1;

    GetDIRPath();

    WIN32_FIND_DATAW data;
    HANDLE hFind = FindFirstFileW(L"*", &data);

    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        if (wcscmp(data.cFileName, L".") == 0 ||
            wcscmp(data.cFileName, L"..") == 0)
            continue;

        FileEntry entry;
        entry.name = data.cFileName;
        entry.directory = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;

        size_t dot = entry.name.find_last_of(L'.');
        entry.ext = (!entry.directory && dot != wstring::npos && dot > 0)
            ? entry.name.substr(dot + 1)
            : L"";

        entry.size = ((uint64_t)data.nFileSizeHigh << 32) | data.nFileSizeLow;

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

void SetFileFilter(const wstring& filterMask)
{
    wstring keep = SelectedName();

    currentFilter = filterMask.empty() ? L"*.*" : filterMask;
    ApplyFilter();
    //update();

    SelectByName(keep);
}

void ResetFileFilter()
{
    SetFileFilter(L"*.*");
    //update();
}

bool MakeDirectory(LPCTSTR DirName) {
    if (CreateDirectory(DirName, NULL)) {
        return true;
    }

    return false;
}

void RunFunc(HWND hwndDlg, int idControl, bool min) {
    wchar_t szBuffer[1024] = {};
    UINT uLen = GetDlgItemTextW(hwndDlg, idControl, szBuffer, ARRAYSIZE(szBuffer));
    if (uLen == 0) return;

    PathRemoveBlanksW(szBuffer);
    if (!szBuffer[0]) {
        return;
    }

    wchar_t file[1024];
    LPCWSTR args = nullptr;

    if (PathFileExistsW(szBuffer)) {
        wcscpy_s(file, szBuffer);
    } else {
        wcscpy_s(file, szBuffer);
        PathRemoveArgsW(file);
        PathUnquoteSpacesW(file);

        args = PathGetArgsW(szBuffer);
        if (args && !*args) args = nullptr;
    }

    if (!FindFile(file)) {
        FindWnd(hwndDlg, file);
        return;
    }

    HINSTANCE hRun = ShellExecuteW(
        hwndDlg,
        L"open",
        file,
        args,
        dirPath.empty() ? nullptr : dirPath.c_str(),
        min ? SW_SHOWMINNOACTIVE : SW_SHOWNORMAL
    );

    wstring fileStr = ToUpperStr(file);

    if ((INT_PTR)hRun <= 32) {
        MessageDefaultRes(ECANTRUN, MB_OK, MB_ICONWARNING, nullptr, fileStr.c_str(), hwndDlg);
    }

    EndDialog(hwndDlg, IDOK);
}

bool RenameOp(const wstring& oldName, const wstring& newName, HWND hWnd) {
    if (!FindFile(oldName)) {
        FindWnd(hWnd, oldName);
    }

    if (oldName.empty() || newName.empty()) {
        return false;
    }

    if (MoveFileW(oldName.c_str(), newName.c_str())) {
        return true;
    } else {
        wstring name = ToUpperStr(oldName.c_str());
        MessageDefaultRes(ERENAMING, MB_OK, MB_ICONWARNING, nullptr, name.c_str(), hWnd);
    }
    
    return false;
}

bool DeleteOp(const wstring& fileEntiry, HWND hWnd) {
    wstring name = ToUpperStr(fileEntiry.c_str());

    if (files[selectedIndex].directory) {
        if (!CheckDirectory(fileEntiry)) {
            MessageDefaultRes(EDIRNOTEMPTY, MB_OK, MB_ICONWARNING, nullptr, name.c_str(), hWnd);
            return false;
        }

        if (RemoveDirectoryW(fileEntiry.c_str())) {
            DBG_PRINT("Delete directory\n");
            return true;
        }
    }

    if (DeleteFileW(fileEntiry.c_str())) {
       DBG_PRINT("Delete file\n");
       return true;
    }

    return false;
}

void SelectFile(HWND hWnd, int index) {
    if (index == selectedIndex) {
        return;
    }

    selectedIndex = index;

    if (hWnd != NULL) {
        InvalidateRect(hWnd, NULL, TRUE);
    }
}

void HandleFileListClick(HWND hWnd, int x, int y) {
    int index = GetFileIndex(x, y);
    if (index < 0) {
        return;
    }

    SelectFile(hWnd, index);
    //SelectTest(index, true);
    DBG_PRINT("File selected\n");
}

void HandleFileClick(HWND hWnd, int x, int y)
{
    int index = GetFileIndex(x, y);
    if (index < 0 || index >= (int)files.size())
        return;

    const FileEntry& entry = files[index];
    wstring name = ToUpperStr(entry.name);

    if (entry.directory)
    {
        if (ChangeDIR(hWnd, entry.name))
        {
            update(hWnd);
        } else {
            MessageDefaultRes(ECHDIR, MB_OK, MB_ICONWARNING, nullptr, name.c_str());
        }

        return;
    }

    wstring fullPath = dirPath;
    if (!fullPath.empty() && fullPath.back() != L'\\')
        fullPath += L'\\';
    fullPath += entry.name;

    HINSTANCE hRun = ShellExecuteW(
        hWnd,
        L"open",
        fullPath.c_str(),
        NULL,
        NULL,
        SW_SHOWNORMAL
    );

    if ((INT_PTR)hRun <= 32) {
       MessageDefaultRes(ECANTRUN, MB_OK, MB_ICONWARNING, nullptr, name.c_str(), hWnd);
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
        return file + L" (info unavailable)";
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
        int hour12 = 12;
        const wchar_t* ampm = L"am";
        FormatTime(time.wHour, time.wMinute, hour12, ampm);

        swprintf_s(buf, ARRAYSIZE(buf),
            L"%-8s %-2s %8llu  %02d/%02d/%02d   %02d:%02d%s",
            name.c_str(),
            extension.c_str(),
            size,
            date.wDay, date.wMonth, date.wYear % 100,
            hour12, time.wMinute, ampm);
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

wstring FillSelectedName(HWND hDlg, int idControl)
{
    if (selectedIndex < 0 || selectedIndex >= (int)files.size()) {
        return L"";
    }

    wstring name = files[selectedIndex].name;
    for (auto& ch : name) {
        ch = towupper(ch);
    }

    SetDlgItemTextW(hDlg, idControl, name.c_str());
    return name;
}


void SelectedNameDlg(HWND hDlg, int idControl) {
    SendDlgItemMessageW(hDlg, idControl, EM_SETSEL, 0, -1);
}

bool IsValidFilter(const wchar_t* mask) {
    if (!mask || mask[0] == L'\0') {
        return false;
    }

    int dotCount = 0;
    const wchar_t* invalidChars = L";, /\\:<>|\"";

    for (const wchar_t* p = mask; *p != L'\0'; ++p) {
        if (wcschr(invalidChars, *p) != nullptr) {
            return false;
        } if (*p == L'.') {
            dotCount++;
        }
    }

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
    wstring str = ToUpperStr(entry);

    MessageDefaultRes(
        ECANTFIND,
        MB_OK,
        MB_ICONWARNING,
        nullptr,
        str.c_str(),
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

static int CompareNoCase(const wstring& a, const wstring& b)
{
    return CompareStringOrdinal(
        a.c_str(), (int)a.length(),
        b.c_str(), (int)b.length(),
        TRUE) - CSTR_EQUAL;
}

static bool FileCompare(const FileEntry& a, const FileEntry& b)
{
    if (a.directory != b.directory)
        return a.directory > b.directory;

    switch (currentSort)
    {
    case S_DATE:
        if (a.lastWrite != b.lastWrite)
            return a.lastWrite > b.lastWrite;
        break;

    case S_SIZE:
        if (!a.directory && a.size != b.size)
            return a.size > b.size;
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

void SelectTest(int index, bool clearPrevious)
{
    int total = (int)files.size();
    if (total <= 0) {
        selectedFiles.clear();
        selectedIndex = -1;
        return;
    }

    if ((int)selectedFiles.size() != total) {
        selectedFiles.assign(total, false);
    }

    if (index < 0 || index >= total) {
        return;
    }

    if (clearPrevious) {
        fill(selectedFiles.begin(), selectedFiles.end(), false);
        selectedFiles[index] = true;
    } else {
        selectedFiles[index] = !selectedFiles[index];
    }

    selectedIndex = index;

    if (hFileMGRWnd && IsWindow(hFileMGRWnd)) {
        InvalidateRect(hFileMGRWnd, NULL, FALSE);
    }
}

wstring FillSelectedNameFlt(HWND hDlg, int idControl, const wchar_t* Filter)
{

    auto setEdit = [&](const wstring& text) {
        if (!hDlg) {
            return;
        }
        SetDlgItemTextW(hDlg, idControl, text.c_str());
    };

    if (selectedIndex < 0 || selectedIndex >= (int)files.size()) {
       setEdit(L"");
       return L"";
    }

    const FileEntry& entry = files[selectedIndex];

    if (entry.directory || !Filter || !MatchesFilter(entry.name, Filter)) {
        setEdit(L"");
        return L"";
    }

    wstring name = entry.name;
    for (auto& ch : name) {
        ch = towupper(ch);
    }

    setEdit(name);
    SendDlgItemMessageW(hDlg, idControl, EM_SETSEL, 0, -1);
    return name;
}

static bool CheckDirectoryExt(const wstring& dir)
{
    if (dir.empty()) {
        return false;
    }

    DWORD attr = GetFileAttributesW(dir.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES) {
        return (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }

    size_t pos = 0;
    // Пропускаем префикс диска (например "C:\") или UNC-префикс
    if (dir.size() >= 3 && iswalpha(dir[0]) && dir[1] == L':' && (dir[2] == L'\\' || dir[2] == L'/')) {
        pos = 3;
    }
    else if (dir.size() >= 2 && (dir[0] == L'\\' || dir[0] == L'/') && (dir[1] == L'\\' || dir[1] == L'/')) {
        pos = 2;
        size_t slash1 = dir.find_first_of(L"\\/", pos);
        if (slash1 != wstring::npos) {
            size_t slash2 = dir.find_first_of(L"\\/", slash1 + 1);
            pos = (slash2 == wstring::npos) ? dir.size() : slash2 + 1;
        }
    }

    while (pos <= dir.size()) {
        size_t nextSep = dir.find_first_of(L"\\/", pos);
        wstring part = (nextSep == wstring::npos) ? dir : dir.substr(0, nextSep);

        if (!part.empty()) {
            DWORD pAttr = GetFileAttributesW(part.c_str());
            if (pAttr == INVALID_FILE_ATTRIBUTES) {
                if (!CreateDirectoryW(part.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
                    return false;
                }
            }
            else if ((pAttr & FILE_ATTRIBUTE_DIRECTORY) == 0) {
                return false;
            }
        }

        if (nextSep == wstring::npos) {
            break;
        }
        pos = nextSep + 1;
    }

    return true;
}

static bool CopyDirectory(const wstring& srcDir, const wstring& dstDir)
{
    if (CompareStringOrdinal(srcDir.c_str(), -1, dstDir.c_str(), -1, TRUE) == CSTR_EQUAL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    // Защита от копирования каталога внутрь самого себя
    wstring srcPrefix = srcDir;
    if (!srcPrefix.empty() && srcPrefix.back() != L'\\') {
        srcPrefix += L'\\';
    }
    if (dstDir.size() > srcPrefix.size() &&
        CompareStringOrdinal(dstDir.c_str(), (int)srcPrefix.size(), srcPrefix.c_str(), (int)srcPrefix.size(), TRUE) == CSTR_EQUAL) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    if (!CheckDirectoryExt(dstDir)) {
        return false;
    }

    wstring pattern = srcPrefix + L"*";
    WIN32_FIND_DATAW ffd = {};
    HANDLE hFind = FindFirstFileW(pattern.c_str(), &ffd);
    if (hFind == INVALID_HANDLE_VALUE) {
        return false;
    }

    bool ok = true;
    do {
        if (wcscmp(ffd.cFileName, L".") == 0 || wcscmp(ffd.cFileName, L"..") == 0) {
            continue;
        }

        wstring childSrc = srcPrefix + ffd.cFileName;
        wstring childDst = dstDir;
        if (!childDst.empty() && childDst.back() != L'\\') {
            childDst += L'\\';
        }
        childDst += ffd.cFileName;

        if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!CopyDirectory(childSrc, childDst)) {
                ok = false;
                break;
            }
        }
        else {
            if (!CopyFileW(childSrc.c_str(), childDst.c_str(), FALSE)) {
                ok = false;
                break;
            }
        }
    } while (FindNextFileW(hFind, &ffd));

    FindClose(hFind);
    return ok;
}

bool CopyOp(const wchar_t* source, const wchar_t* dest, HWND hWnd)
{
    UNREFERENCED_PARAMETER(hWnd);

    if (!source || !source[0] || !dest || !dest[0]) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    wchar_t sourceFull[MAX_PATH] = {};
    wchar_t destFull[MAX_PATH] = {};

    if (GetFullPathNameW(source, ARRAYSIZE(sourceFull), sourceFull, nullptr) == 0) {
        return false;
    }

    DWORD srcAttr = GetFileAttributesW(sourceFull);
    if (srcAttr == INVALID_FILE_ATTRIBUTES) {
        return false;
    }

    if (GetFullPathNameW(dest, ARRAYSIZE(destFull), destFull, nullptr) == 0) {
        return false;
    }

    size_t destRawLen = wcslen(dest);
    bool endsWithSlash = (destRawLen > 0 && (dest[destRawLen - 1] == L'\\' || dest[destRawLen - 1] == L'/'));

    const wchar_t* baseName = wcsrchr(sourceFull, L'\\');
    baseName = baseName ? (baseName + 1) : sourceFull;

    if (srcAttr & FILE_ATTRIBUTE_DIRECTORY) {
        wstring targetDir = destFull;
        DWORD dstAttr = GetFileAttributesW(destFull);

        if (dstAttr != INVALID_FILE_ATTRIBUTES && (dstAttr & FILE_ATTRIBUTE_DIRECTORY)) {
            if (!targetDir.empty() && targetDir.back() != L'\\') {
                targetDir += L'\\';
            }
            targetDir += baseName;
        }

        return CopyDirectory(sourceFull, targetDir);
    }

    wstring finalDestFile = destFull;
    DWORD dstAttr = GetFileAttributesW(destFull);

    if (endsWithSlash || (dstAttr != INVALID_FILE_ATTRIBUTES && (dstAttr & FILE_ATTRIBUTE_DIRECTORY))) {
        if (!finalDestFile.empty() && finalDestFile.back() != L'\\') {
            finalDestFile += L'\\';
        }
        finalDestFile += baseName;
    }

    size_t lastSlash = finalDestFile.find_last_of(L"\\/");
    if (lastSlash != wstring::npos) {
        wstring parentDir = finalDestFile.substr(0, lastSlash);
        if (!CheckDirectoryExt(parentDir)) {
            return false;
        }
    }

    if (CompareStringOrdinal(sourceFull, -1, finalDestFile.c_str(), -1, TRUE) == CSTR_EQUAL) {
        SetLastError(ERROR_SHARING_VIOLATION);
        return false;
    }

    return CopyFileW(sourceFull, finalDestFile.c_str(), FALSE) != FALSE;
}