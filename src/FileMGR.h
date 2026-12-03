#pragma once

#include <iostream>
#include <vector>
#include "framework.h"

using namespace std;

struct FileEntry {
    wstring  name;
    bool     directory;
    wstring  ext;        // расширение без точки ("txt"), у папок пустое
    uint64_t size;       // размер в байтах, у папок 0
    uint64_t lastWrite;  // FILETIME как 64-битное число (удобно сравнивать)
};

enum SortMode {
    S_NAME = 0,
    S_DATE,
    S_SIZE,
    S_KIND
};

extern SortMode currentSort;

void SetSortMode(HWND hWnd, SortMode mode);
void SortFiles();

extern wstring currentFilter;
extern vector<FileEntry> files;
extern wstring dirPath;
extern int selectedIndex;

// Dir
void ReadDirectory();
void GetDIRPath();
bool ChangeDIR(HWND hwnd, const wstring& path);
bool MakeDirectory(LPCTSTR DirName);
// File op
void RunFunc(HWND hwndDlg, int idControl, bool min);
bool RenameOp(const wstring& oldName, const wstring& newName, HWND hWnd);
bool DeleteOp(const wstring& fileEntiry, HWND hWnd);
bool CopyOp(const wchar_t* source, const wchar_t* dest, HWND hWnd);

// Filter
void ApplyFilter();
bool MatchesFilter(const wstring& fileName, const wstring& filterMask);
void SetFileFilter(const wstring& filterMask);
void ResetFileFilter();
bool IsValidFilter(const wchar_t* mask);

// File click
void HandleFileListClick(HWND hWnd, int x, int y);
void HandleFileClick(HWND hWnd, int x, int y);

// File info
wstring GetFileInfo(const wstring& file);
wstring GetFileInfoString();

// Dialog
wstring FillSelectedName(HWND hDlg, int idControl);
void SelectedNameDlg(HWND hDlg, int idControl);

bool FindFile(LPCTSTR file);
void FindWnd(HWND hWnd, const wstring& entry);
bool CheckDirectory(const wstring& path);