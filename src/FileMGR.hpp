#pragma once

#include <iostream>
#include <vector>
#include "framework.h"

using namespace std;

struct FileEntry {
    wstring  name;
    bool     directory;
    wstring  ext;
    uint64_t size;
    uint64_t lastWrite;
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
//extern vector<bool> selectedFiles;
extern wstring dirPath;
extern int selectedIndex;

extern const wchar_t* programFilter;

// Dir
void ReadDirectory();
void GetDIRPath();
bool ChangeDIR(HWND hwnd, const wstring& path);
bool MakeDirectory(LPCTSTR DirName);
static bool CheckDirectoryExt(const wstring& dir);
static bool CopyDirectory(const wstring& srcDir, const wstring& dstDir);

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
void SelectFile(HWND hWnd, int index);
void HandleFileListClick(HWND hWnd, int x, int y);
void HandleFileClick(HWND hWnd, int x, int y);
void SelectTest(int index, bool clearPrevious);

// File info
wstring GetFileInfo(const wstring& file);
wstring GetFileInfoString();

// Dialog
wstring FillSelectedName(HWND hDlg, int idControl);
wstring FillSelectedNameFlt(HWND hDlg, int idControl, const wchar_t* Filter);
void SelectedNameDlg(HWND hDlg, int idControl);

bool FindFile(const wstring& file);
void FindWnd(HWND hWnd, const wstring& entry);
bool CheckDirectory(const wstring& path);
