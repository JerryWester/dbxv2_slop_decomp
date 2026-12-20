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
extern void sub_1800ceec0(std::string& out, const char* root_dir, const char* path);
extern IProfileKey* sub_1800c6360(Profile::Impl* impl, const char* name);

namespace {

// Local view of IProfileKey with slot 2 typed as GetString() (Profile.h keeps
// vf02() as void so Afx/Profile.cpp does not need edits outside its claim).
struct ProfileKeyStringView {
    virtual ~ProfileKeyStringView();
    virtual void vf01() = 0;
    virtual const char* GetString() const = 0;
};

}  // namespace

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

void GetProfilePath(std::string& out, Profile& profile) {
    const auto* path_key = reinterpret_cast<const ProfileKeyStringView*>(
        sub_1800c6360(profile.GetImpl(), "System/Profile/Path"));
    const auto* root_key = reinterpret_cast<const ProfileKeyStringView*>(
        sub_1800c6360(profile.GetImpl(), "System/Profile/RootDir"));
    const char* path = path_key->GetString();
    const char* root = root_key->GetString();
    sub_1800ceec0(out, root, path);
}

}  // namespace Afx
}  // namespace XG
