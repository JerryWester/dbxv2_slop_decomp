#define _CRT_SECURE_NO_WARNINGS
#include "Afx/ProfileStream.h"
#include "XG/Heap.h"
#include <windows.h>
#include <shlobj.h>
#include <stdlib.h>
#include <wchar.h>

namespace XG {
namespace Afx {

extern std::string sub_1800cedf0(const std::wstring& src);

ProfileStream::ProfileStream(Profile& profile) : m_profile(&profile) {}

ProfileStream::ProfileStream(const ProfileStream& other) : m_profile(other.m_profile) {}

ProfileStream::~ProfileStream() {}

// NON_MATCHING: large XML/profile serializer/deserializer pending sub-helper recovery.
ErrorCode ProfileStream::Read(const char* dir, const char* filename) {
    (void)dir;
    (void)filename;
    return static_cast<ErrorCode>(0);
}

// NON_MATCHING: large XML/profile serializer/deserializer pending sub-helper recovery.
ErrorCode ProfileStream::Write(const char* dir, const char* filename) {
    (void)dir;
    (void)filename;
    return static_cast<ErrorCode>(0);
}

void ProfileStream::GetBootDir(std::string& out) {
    wchar_t path[MAX_PATH];
    wchar_t drive[_MAX_DRIVE];
    wchar_t dir[_MAX_DIR];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    _wsplitpath(path, drive, dir, nullptr, nullptr);
    _wmakepath(path, drive, dir, nullptr, nullptr);
    std::wstring wstr(path);
    out = sub_1800cedf0(wstr);
}

void ProfileStream::GetCurrentDir(std::string& out) {
    wchar_t path[MAX_PATH];
    GetCurrentDirectoryW(MAX_PATH, path);
    wcscat(path, L"\\");
    std::wstring wstr(path);
    out = sub_1800cedf0(wstr);
}

void ProfileStream::GetAppLocalDir(std::string& out) {
    wchar_t path[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, path);
    wcscat(path, L"\\");
    std::wstring wstr(path);
    out = sub_1800cedf0(wstr);
}

}  // namespace Afx
}  // namespace XG
