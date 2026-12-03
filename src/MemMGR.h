// MEMORY MANAGER
// Создан 19/09/2026

#ifndef MEMMGR

#include "framework.h"

#include "FileMGR.h"

bool GetDriveFreeMEM(LPCWSTR szDrivePath, wchar_t* szOutBuffer, size_t bufferSize);
bool GetRAMFreeMEM(wchar_t* szOutBuffer, size_t bufferSize);

bool GetFileSize(const wstring& file, uint64_t* size);

bool GetFileDate(const wstring& file, SYSTEMTIME* date);
bool GetFileTime(const wstring& file, SYSTEMTIME* time);

#endif