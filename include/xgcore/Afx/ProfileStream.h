#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "Afx/Profile.h"
#include <string>

namespace XG {
namespace Afx {

class XGCORE_API ProfileStream {
public:
    explicit ProfileStream(Profile& profile);
    ProfileStream(const ProfileStream& other);
    virtual ~ProfileStream();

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
