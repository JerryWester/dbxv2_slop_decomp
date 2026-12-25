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

// One file of the pool. GUESS: the member names here and below.
struct EmFileInfo {
    EmFileInfo() : m_is_write(0), m_flags(0), m_status(0), m_error(0), m_size(0), m_processed_size(0) {}

    std::string m_name;        // 0x00
    int m_is_write;            // 0x20
    unsigned int m_flags;      // 0x24
    int m_status;              // 0x28
    int m_error;               // 0x2c
    __int64 m_size;            // 0x30
    __int64 m_processed_size;  // 0x38
};

// One request for a file, and the file it got.
struct EmEntryInfo {
    EmEntryInfo() : m_flags(0), m_is_used(0), m_is_queued(0), m_has_file(0) {}

    std::string m_name;    // 0x00
    unsigned int m_flags;  // 0x20
    int m_is_used;         // 0x24
    int m_is_queued;       // 0x28
    int m_has_file;        // 0x2c
    EmFileInfo m_file;     // 0x30
};

// Only cleared by the one implementation.
struct EmFileSystemUnknown16 {
    int m_unk00;
    int m_unk04;
};

struct EmFoundFile {
    enum { IS_DIRECTORY = 1 };

    unsigned int flags;  // 0x000
    char name[0x100];    // 0x004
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
    // Lets the thread look at the new orders.
    virtual void Wake() = 0;
    virtual void SetPaused(int paused) = 0;
    virtual int IsPaused() const = 0;
    virtual int IsRunning() const = 0;
    virtual IEmFile* LoadFile(const char* name, unsigned int flags, void* buffer, __int64 size,
                              EmFileCallbackBase* callback) = 0;  // [5]
    virtual IEmFile* SaveFile(const char* name, const void* data, __int64 size, unsigned int flags) = 0;
    virtual int CloseFile(IEmFile* file) = 0;
    virtual void Lock() = 0;
    virtual void Unlock() = 0;
    virtual int GetOpenFileCount() const = 0;  // [10]
    virtual int GetMaxFileCount() const = 0;
    virtual int GetRequestCount() const = 0;
    virtual int GetMaxRequestCount() const = 0;
    virtual int GetOrderCount() const = 0;
    virtual int GetMaxOrderCount() const = 0;  // [15]
    virtual void vf16(EmFileSystemUnknown16& value) = 0;
    virtual int vf17() const = 0;                    // the same as IsRunning
    virtual int vf18() const = 0;
    virtual void FindFiles(const char* directory, std::vector<EmFoundFile>& files) = 0;
    virtual int HasError() const = 0;  // [20]
    virtual int GetLastError() const = 0;
    virtual void ClearError() = 0;
    virtual void AddArchive(const char* path, const char* directory) = 0;
    virtual void RemoveArchive(const char* path) = 0;
    virtual void UpdateProgress() = 0;  // [25]
    virtual __int64 GetProcessedSize() const = 0;
    virtual __int64 GetTotalSize() const = 0;

protected:
    virtual ~IEmFileSystem();
};

}  // namespace Eva
}  // namespace XG
