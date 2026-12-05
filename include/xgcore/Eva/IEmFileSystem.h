#pragma once
#include "XG/Api.h"
#include <string>
#include <vector>

namespace XG {
namespace Eva {

class IEmFile;
class IEmFilePathList;
struct EmFileSystemCaps;
struct EmArchiveInfo;

struct EmNameInfo {
    EmNameInfo() : m_unk20(0), m_unk28(0) {}

    std::string m_name;              // 0x00
    unsigned long long m_unk20;
    unsigned long long m_unk28;
};

struct EmEntryInfo {
    EmEntryInfo() : m_unk60(0), m_unk68(0) {}

    EmNameInfo m_name;               // 0x00
    EmNameInfo m_path;               // 0x30
    unsigned long long m_unk60;
    unsigned long long m_unk68;
};

struct EmFileInfo {
    EmFileInfo() : m_unk20(0), m_unk28(0), m_unk30(0), m_unk38(0) {}

    std::string m_name;              // 0x00
    unsigned long long m_unk20;
    unsigned long long m_unk28;
    unsigned long long m_unk30;
    unsigned long long m_unk38;
};

typedef void (*EmFileCallback)(IEmFile* file);

class XGCORE_API IEmFileSystem {
public:
    enum { LOAD_DEFAULT = 0x4000 };

    static IEmFileSystem* Instantiate(const char* file, int line, const char* name);
    static void Initialize(const EmFileSystemCaps* caps);
    static void Finalize();
    static void SetDefaultPath(const char* path);
    static IEmFilePathList* SetPathList(IEmFilePathList* list);
    static unsigned int CalcCRC(const void* data, int size);
    static void GetEntryInfo(int index, EmEntryInfo& info);
    static EmEntryInfo GetEntryInfo(int index);
    static void GetFileInfo(int index, EmFileInfo& info);
    static EmFileInfo GetFileInfo(int index);
    static void GetArchiveInfo(std::vector<EmArchiveInfo>& info);
    static void GetBaseFileName(const char* path, char* out, unsigned int size);

    IEmFile* Load(const char* name, unsigned int flags, void* buffer, __int64 size, EmFileCallback callback);
    IEmFile* Load(const char* name, unsigned int flags);
    IEmFile* Load(const char* name, unsigned int flags, EmFileCallback callback);
    IEmFile* Load(const char* name, EmFileCallback callback);
    IEmFile* Load(const char* name, unsigned int flags, void* buffer, __int64 size);
    IEmFile* Load(const char* name, void* buffer, __int64 size);

protected:
    virtual ~IEmFileSystem();
};

}  // namespace Eva
}  // namespace XG
