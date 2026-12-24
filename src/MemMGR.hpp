#pragma once

#include "framework.h"

#include "FileMGR.hpp"

bool GetDriveFreeMEM(LPCWSTR szDrivePath, wchar_t* szOutBuffer, size_t bufferSize);
bool GetRAMFreeMEM(wchar_t* szOutBuffer, size_t bufferSize);

bool GetFileSize(const wstring& file, uint64_t* size);

bool GetFileDate(const wstring& file, SYSTEMTIME* date);
bool GetFileTime(const wstring& file, SYSTEMTIME* time);

void FormatTime(WORD hour, WORD minute, int& partHour, const wchar_t*& out);