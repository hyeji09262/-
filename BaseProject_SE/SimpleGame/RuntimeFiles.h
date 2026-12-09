#pragma once
#include <string>

namespace RuntimeFiles
{
// Windows user-local data, independent of the executable / debugger working directory.
std::wstring Directory();
std::wstring Path(const wchar_t* filename);
std::wstring MonitorPath(const wchar_t* filename);
std::wstring ResourcePath(const wchar_t* relative);
bool Commit(const std::wstring& temporary, const std::wstring& destination);
} // namespace RuntimeFiles
