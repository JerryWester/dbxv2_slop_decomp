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

// GUESS: names. Load wraps its plain callback in this heap object and hands it
// to the implementation (vtable dat_180340e98 for the base, dat_18034fdf0 for
// the wrapper; the wrapper's deleting dtor folds into the base's
// shared_vfunc_180026100).
class EmFileCallbackBase {
public:
    virtual void Invoke(IEmFile* file) = 0;
    virtual ~EmFileCallbackBase() {}
};

class EmFileCallbackObj : public EmFileCallbackBase {
public:
    explicit EmFileCallbackObj(EmFileCallback callback) : m_callback(callback) {}
    void Invoke(IEmFile* file) {  // sub_180096a00
        if (m_callback) m_callback(file);
    }

    EmFileCallback m_callback;  // 0x08
};

class XGCORE_API IEmFileSystem {
public:
    enum { LOAD_DEFAULT = 0x4000 };

    static IEmFileSystem* Instantiate(const char* file, int line, const char* name);
    static void Initialize(const EmFileSystemCaps* caps);
    static IEmFileSystem* GetInstance();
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

    // The 29-slot interface (??_7 0x180340db0, no RTTI): slot 0 is an empty
    // default, slots 1-27 are pure and the protected destructor comes last.
    // GUESS: every name.
    virtual void vf00() {}
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual IEmFile* LoadFile(const char* name, unsigned int flags, void* buffer, __int64 size,
                              EmFileCallbackBase* callback) = 0;  // slot 5
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual int GetLastError() const = 0;  // slot 21
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;

protected:
    virtual ~IEmFileSystem();
};

}  // namespace Eva
}  // namespace XG
