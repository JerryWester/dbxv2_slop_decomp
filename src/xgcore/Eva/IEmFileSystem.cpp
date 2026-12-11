#include "Eva/IEmFileSystem.h"
#include "XG/HeapManager.h"

#include <string.h>
#include <windows.h>

extern "C" unsigned long crc32(unsigned long crc, const unsigned char* buf, unsigned int len);  // sub_180008f20

namespace XG {
namespace Eva {

// The concrete file system (anonymous in the binary).
class EmFileSystemImpl : public IEmFileSystem {
public:
    static EmFileSystemImpl* GetInstance();  // sub_1800268e0
    static void SetDefaultPath(const char* path);  // sub_1800274b0

    void Initialize(const EmFileSystemCaps* caps);  // sub_180026950
    void Finalize();                                // sub_180027000
    void GetEntryInfo(int index, EmEntryInfo& info);  // sub_180027600
    void GetFileInfo(int index, EmFileInfo& info);    // sub_180027680
};

class EmArchiveList {
public:
    void GetArchiveInfo(std::vector<EmArchiveInfo>& info);  // sub_180021f10
};

struct EmFileSystemImplLayout {
    unsigned char m_unk00[0xa8];
    EmArchiveList* m_archives;  // 0xa8
};

extern CRITICAL_SECTION g_path_list_lock;  // dat_1805d2dc8
extern IEmFilePathList* g_path_list;       // dat_1805c2cd0

IEmFileSystem* IEmFileSystem::Instantiate(const char*, int, const char*) { return EmFileSystemImpl::GetInstance(); }

static inline void initializeFileSystem(const EmFileSystemCaps* caps, EmFileSystemImpl* filesystem) {
    filesystem->Initialize(caps);
}

void IEmFileSystem::Initialize(const EmFileSystemCaps* caps) {
    initializeFileSystem(caps, EmFileSystemImpl::GetInstance());
}

void IEmFileSystem::Finalize() { EmFileSystemImpl::GetInstance()->Finalize(); }

void IEmFileSystem::SetDefaultPath(const char* path) { EmFileSystemImpl::SetDefaultPath(path); }

IEmFilePathList* IEmFileSystem::SetPathList(IEmFilePathList* list) {
    EnterCriticalSection(&g_path_list_lock);
    IEmFilePathList* old = g_path_list;
    g_path_list = list;
    LeaveCriticalSection(&g_path_list_lock);
    return old;
}

unsigned int IEmFileSystem::CalcCRC(const void* data, int size) {
    if (!data || size <= 0) return (unsigned int)-1;
    return crc32(0, static_cast<const unsigned char*>(data), size);
}

void IEmFileSystem::GetEntryInfo(int index, EmEntryInfo& info) {
    EmFileSystemImpl::GetInstance()->GetEntryInfo(index, info);
}

EmEntryInfo IEmFileSystem::GetEntryInfo(int index) {
    EmEntryInfo info;
    EmFileSystemImpl::GetInstance()->GetEntryInfo(index, info);
    return info;
}

void IEmFileSystem::GetFileInfo(int index, EmFileInfo& info) {
    EmFileSystemImpl::GetInstance()->GetFileInfo(index, info);
}

EmFileInfo IEmFileSystem::GetFileInfo(int index) {
    EmFileInfo info;
    EmFileSystemImpl::GetInstance()->GetFileInfo(index, info);
    return info;
}

void IEmFileSystem::GetArchiveInfo(std::vector<EmArchiveInfo>& info) {
    reinterpret_cast<EmFileSystemImplLayout*>(EmFileSystemImpl::GetInstance())->m_archives->GetArchiveInfo(info);
}

void IEmFileSystem::GetBaseFileName(const char* path, char* out, unsigned int size) {
    if (!path || !out) return;
    memset(out, 0, size);
    std::string name(path);
    std::string::size_type pos = name.rfind('\\');
    if (pos != std::string::npos && pos < name.length()) {
        strncpy(out, name.substr(pos + 1).c_str(), size);
    }
}

IEmFileSystem::~IEmFileSystem() {}

IEmFile* IEmFileSystem::Load(const char* name, unsigned int flags, void* buffer, __int64 size,
                             EmFileCallback callback) {
    EmFileCallbackObj* obj = XG_NEW EmFileCallbackObj(callback);
    if (!obj) return nullptr;
    IEmFile* file = LoadFile(name, flags, buffer, size, obj);
    if (!file) delete obj;
    return file;
}

IEmFile* IEmFileSystem::Load(const char* name, unsigned int flags) { return Load(name, flags, nullptr, 0, nullptr); }

IEmFile* IEmFileSystem::Load(const char* name, unsigned int flags, EmFileCallback callback) {
    return Load(name, flags, nullptr, 0, callback);
}

IEmFile* IEmFileSystem::Load(const char* name, EmFileCallback callback) {
    return Load(name, LOAD_DEFAULT, nullptr, 0, callback);
}

IEmFile* IEmFileSystem::Load(const char* name, unsigned int flags, void* buffer, __int64 size) {
    return Load(name, flags, buffer, size, nullptr);
}

IEmFile* IEmFileSystem::Load(const char* name, void* buffer, __int64 size) {
    return Load(name, LOAD_DEFAULT, buffer, size, nullptr);
}

}  // namespace Eva
}  // namespace XG
