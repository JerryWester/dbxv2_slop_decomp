#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "Afx/Profile.h"
#include <string>

namespace XG {
namespace Afx {

class XGCORE_API ProfileStream {
    // The DLL exports no assignment.
    ProfileStream& operator=(const ProfileStream&) = delete;

public:
#ifdef XGCORE_EXPORTS
    // LTCG inlined these inside xgcore; the export still emits them.
    explicit ProfileStream(Profile& profile) : m_profile(&profile) {}
    ProfileStream(const ProfileStream& other) : m_profile(other.m_profile) {}
    virtual ~ProfileStream() {}
#else
    explicit ProfileStream(Profile& profile);
    ProfileStream(const ProfileStream& other);
    virtual ~ProfileStream();
#endif

    ErrorCode Read(const char* dir, const char* filename);
    ErrorCode Write(const char* dir, const char* filename);

    static void GetBootDir(std::string& out);
    static void GetCurrentDir(std::string& out);
    static void GetAppLocalDir(std::string& out);

private:
    Profile* m_profile;  // 0x08
};

XGCORE_API void GetProfilePath(std::string& out, Profile& profile);

}  // namespace Afx
}  // namespace XG
