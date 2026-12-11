#include "ao/Storage.h"
#include "ao/System.h"
#include "XG/File.h"
#include "XG/Heap.h"
#include <cstdio>
#include <cstring>
#include <vector>

extern "C" {
__declspec(dllimport) unsigned long __stdcall GetEnvironmentVariableA(
    const char* lpName, char* lpBuffer, unsigned long nSize);
__declspec(dllimport) int __cdecl SteamAPI_GetHSteamUser();
__declspec(dllimport) void* __cdecl SteamInternal_FindOrCreateUserInterface(
    int hSteamUser, const char* pszVersion);
}

namespace XG {
namespace ao {

struct CSteamID {
    unsigned long long id;
    unsigned int GetAccountID() const { return static_cast<unsigned int>(id); }
};

class ISteamUser {
public:
    virtual int GetHSteamUser() = 0;
    virtual bool BLoggedOn() = 0;
    virtual CSteamID GetSteamID() = 0;  // +0x10
};

void __cdecl InitSteamUser(void* pCtx) {
    *reinterpret_cast<void**>(pCtx) =
        SteamInternal_FindOrCreateUserInterface(SteamAPI_GetHSteamUser(), "SteamUser021");
}

static inline ISteamUser* SteamUser() {
    static void* s_ctx[3] = { reinterpret_cast<void*>(&InitSteamUser), nullptr, nullptr };
    return *reinterpret_cast<ISteamUser**>(SteamInternal_ContextInit(s_ctx));
}

struct FileCheckDesc {
    const char* path;
    long long unk08;
    long long unk10;
};

struct FileCheckHandle {
    long long unk00;
    long long unk08;
    long long unk10;
};

extern int OpenFileCheck(const FileCheckDesc* desc, FileCheckHandle* handle);
extern void CloseFileCheck(FileCheckHandle* handle);
extern int InitPlatformStorage(int flags);
extern int ShutdownPlatformStorage();

// Keep vector<unsigned char>(size_t) and ~vector<unsigned char>() emitted in this TU.
void ForceEmitByteVector(std::size_t n) {
    std::vector<unsigned char> v(n);
    (void)v;
}

int CheckSaveFileExists(const char* path) {
    FileCheckDesc desc;
    FileCheckHandle handle;
    desc.path = path;
    handle.unk00 = 0;
    handle.unk08 = 0;
    handle.unk10 = 0;
    desc.unk10 = 9;
    desc.unk08 = 0;
    if (OpenFileCheck(&desc, &handle) == 0) {
        CloseFileCheck(&handle);
        return 1;
    }
    return 0;
}

void WriteCollaboFile(const void* data, long long size) {
    char path[260];
    char env[260];
    int len = static_cast<int>(GetEnvironmentVariableA("USERPROFILE", env, sizeof(env)));
    if (len > 0) {
        env[sizeof(env) - 1] = '\0';
        if (len < static_cast<int>(sizeof(env))) {
            std::snprintf(path, sizeof(path),
                          "%s\\AppData\\Local\\%s\\%s\\Saved\\SaveGames\\%u\\%s",
                          env, "BANDAI NAMCO Entertainment", "DB Xenoverse 2",
                          SteamUser()->GetSteamID().GetAccountID(), "collabo.DAT");
        }
    }
    int plen = static_cast<int>(std::strlen(path)) + 1;
    char* dir = static_cast<char*>(XG::HeapAlloc(nullptr, -1, nullptr, plen, 16));
    char* dst = dir;
    int last_sep = -1;
    for (int idx = 0; path[idx] != '\0'; ++idx) {
        if (path[idx] == '\\' || path[idx] == '/') {
            last_sep = idx;
        }
    }
    if (last_sep + 1 < plen) {
        const char* src = path;
        while (last_sep >= 0) {
            *dst++ = *src++;
            --last_sep;
        }
        *dst = '\0';
    }
    XG::DirCreate(dir);
    XG::HeapFree(dir);
    void* fh = XG::FileOpen(path, kFileMode_Write);
    if (fh != reinterpret_cast<void*>(-1)) {
        if (data != nullptr && size != 0) {
            long long written = 0;
            XG::FileWrite(fh, data, size, &written);
        }
        XG::FileClose(fh);
    }
}

void WriteSaveFile(const void* data1, long long size1, const void* data2, long long size2) {
    unsigned long long pad[4] = { 0, 0, 0, 0 };
    const void* ptrs[3];
    long long sizes[3];
    ptrs[0] = data1;
    ptrs[1] = data2;
    ptrs[2] = pad;
    sizes[0] = size1;
    sizes[1] = size2;
    long long total = size1 + size2;
    sizes[2] = ((total + 31) & ~31LL) - total;

    char path[260];
    char env[260];
    int len = static_cast<int>(GetEnvironmentVariableA("USERPROFILE", env, sizeof(env)));
    if (len > 0) {
        env[sizeof(env) - 1] = '\0';
        if (len < static_cast<int>(sizeof(env))) {
            std::snprintf(path, sizeof(path),
                          "%s\\AppData\\Local\\%s\\%s\\Saved\\SaveGames\\%u\\%s",
                          env, "BANDAI NAMCO Entertainment", "DB Xenoverse 2",
                          SteamUser()->GetSteamID().GetAccountID(), "DBXV2.sav");
        }
    }
    int plen = static_cast<int>(std::strlen(path)) + 1;
    char* dir = static_cast<char*>(XG::HeapAlloc(nullptr, -1, nullptr, plen, 16));
    char* dst = dir;
    int last_sep = -1;
    for (int idx = 0; path[idx] != '\0'; ++idx) {
        if (path[idx] == '\\' || path[idx] == '/') {
            last_sep = idx;
        }
    }
    if (last_sep + 1 < plen) {
        const char* src = path;
        while (last_sep >= 0) {
            *dst++ = *src++;
            --last_sep;
        }
        *dst = '\0';
    }
    XG::DirCreate(dir);
    XG::HeapFree(dir);
    void* fh = XG::FileOpen(path, kFileMode_Write);
    if (fh != reinterpret_cast<void*>(-1)) {
        for (int i = 0; i < 3; ++i) {
            if (ptrs[i] != nullptr && sizes[i] != 0) {
                long long written = 0;
                XG::FileWrite(fh, ptrs[i], sizes[i], &written);
            }
        }
        XG::FileClose(fh);
    }
}

Storage* Storage::s_instance = nullptr;

void Storage::Create() {
    s_instance = XG_NEW CStorage();
}

void Storage::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

Storage* Storage::GetInstance() {
    return s_instance;
}

int Storage::IsValid() {
    return s_instance != nullptr;
}

inline CStorage::CStorage()
    : m_error(0),
      m_busy(0),
      m_unk_dc(0),
      m_ok(0),
      m_loaded_size(0),
      m_unk_e8(0),
      m_unk_ec(0),
      m_unk_f0(nullptr) {
    std::memset(m_backup_name, 0, sizeof(m_backup_name));
    std::memset(&m_check, 0, sizeof(m_check) + sizeof(m_io));
    m_initialized = 0;
    std::snprintf(m_backup_name, sizeof(m_backup_name), "");
    std::memset(m_slot_names, 0, sizeof(m_slot_names));
    std::memset(m_alt_name, 0, sizeof(m_alt_name));
}

inline CStorage::~CStorage() {
    if (m_initialized != 0) {
        if (!IsFinished(0)) {
            RequestStop(0);
            Wait(0);
        }
        SetProc(nullptr);
        ShutdownPlatformStorage();
        m_initialized = 0;
    }
}

void CStorage::ScopeGuard::Finish(int status) {
    if (*file_handle != reinterpret_cast<void*>(-1)) {
        XG::FileClose(*file_handle);
        *file_handle = reinterpret_cast<void*>(-1);
    }
    storage->SetProc(nullptr);
    storage->m_busy = 0;
    storage->m_ok = (status == 0);
    if (storage->m_error == 0 || storage->m_error == 5) {
        storage->m_error = status;
    }
}

void CStorage::Initialize() {
    Finalize();
    if (InitPlatformStorage(0) >= 0) {
        m_initialized = 1;
    }
}

void CStorage::Finalize() {
    if (m_initialized != 0) {
        if (!IsFinished(0)) {
            RequestStop(0);
            Wait(0);
        }
        SetProc(nullptr);
        ShutdownPlatformStorage();
        m_initialized = 0;
    }
}

void CStorage::Update() {
    Exec(0);
}

void CStorage::SetBaseName(const char* name) {
    for (int i = 0; i < 2; ++i) {
        if (i == 0) {
            std::snprintf(m_slot_names[i], sizeof(m_slot_names[i]), "%s", name);
        } else {
            std::snprintf(m_slot_names[i], sizeof(m_slot_names[i]), "%s%d", name, i);
        }
    }
    std::snprintf(m_alt_name, sizeof(m_alt_name), "%s", name);
}

int CStorage::HasError() const {
    return m_error != 0;
}

int CStorage::GetError() const {
    return m_error;
}

void CStorage::ClearError() {
    m_error = 0;
}

const char* CStorage::GetSlotFileName(int slot, int is_alt) const {
    if (is_alt != 0) {
        return m_alt_name;
    }
    if (slot < 2) {
        return m_slot_names[slot];
    }
    return m_slot_names[1];
}

void CStorage::Check(int mode, void* buf, int p2, int p3, int p4, int p5) {
    m_check.mode = mode;
    m_check.buf = buf;
    m_check.p2 = p2;
    m_check.p3 = p3;
    m_check.p4 = p4;
    m_check.p5 = p5;
    m_check.is_alt = 0;
    m_unk_e8 = 0;
    m_busy = 1;
    SetThreadFunc(&CStorage::threadCheck);
    Start(0, static_cast<ThreadPriority>(3), 0x4000);
}

int CStorage::IsCheckComplete() const {
    return m_busy == 0;
}

int CStorage::GetCheckResult() const {
    return m_unk_dc;
}

void CStorage::CheckAlt(int mode, void* buf, int p2, int p3, int p4, int p5) {
    m_check.mode = mode;
    m_check.buf = buf;
    m_check.p2 = p2;
    m_check.p3 = p3;
    m_check.p4 = p4;
    m_check.p5 = p5;
    m_check.is_alt = 1;
    m_unk_e8 = 0;
    m_busy = 1;
    SetThreadFunc(&CStorage::threadCheckAlt);
    Start(0, static_cast<ThreadPriority>(3), 0x4000);
}

void CStorage::Load(int slot, void* buf, int size, int s1, int s2, int s3,
                    const void* p5, const void* p6, const void* p7) {
    m_io.slot = slot;
    m_io.buf = buf;
    m_io.size = size;
    m_io.sub_size1 = s1;
    m_io.sub_size2 = s2;
    m_io.sub_size3 = s3;
    m_io.sub_size4 = 0;
    m_io.p5 = p5;
    m_io.p6 = p6;
    m_io.p7 = p7;
    m_io.p8 = -1;
    m_io.p9 = -1;
    m_io.p10 = nullptr;
    m_io.unk1f8 = 4;
    m_io.unk1fc = 4;
    m_io.unk200 = 0;
    m_loaded_size = 0;
    m_unk_e8 = 0;
    m_busy = 1;
    SetThreadFunc(&CStorage::threadLoad);
    Start(0, static_cast<ThreadPriority>(3), 0x4000);
}

void CStorage::LoadWithSub(int slot, void* buf, int size, const void* p5, const void* p6,
                           const void* p7, int p8, const void* p10) {
    m_io.slot = slot;
    m_io.buf = buf;
    m_io.size = size;
    m_io.sub_size1 = size;
    m_io.sub_size2 = size;
    m_io.sub_size3 = size;
    m_io.sub_size4 = size;
    m_io.p5 = p5;
    m_io.p6 = p6;
    m_io.p7 = p7;
    m_io.p8 = p8;
    m_io.p9 = -1;
    m_io.p10 = p10;
    m_io.unk1f8 = 4;
    m_io.unk1fc = 4;
    m_io.unk200 = 0;
    m_loaded_size = size;
    m_unk_e8 = 0;
    m_busy = 1;
    SetThreadFunc(&CStorage::threadLoad);
    Start(0, static_cast<ThreadPriority>(3), 0x4000);
}

void CStorage::UnsupportedOp14() {
    if (m_error == 0 || m_error == 5) {
        m_error = 5;
    }
    m_ok = 0;
}

void CStorage::UnsupportedOp15() {
    if (m_error == 0 || m_error == 5) {
        m_error = 5;
    }
    m_ok = 0;
}

void CStorage::Save(int slot, void* buf, int size, const void* p5, const void* p6,
                    const void* p7, int p8) {
    m_io.slot = slot;
    m_io.buf = buf;
    m_io.size = size;
    m_io.sub_size1 = size;
    m_io.sub_size2 = size;
    m_io.sub_size3 = size;
    m_io.sub_size4 = 0;
    m_io.p5 = p5;
    m_io.p6 = p6;
    m_io.p7 = p7;
    m_io.p8 = -1;
    m_io.p9 = -1;
    m_io.p10 = nullptr;
    m_io.unk1f8 = 4;
    m_io.unk1fc = p8;
    m_io.unk200 = 0;
    m_loaded_size = 0;
    m_unk_e8 = 0;
    m_busy = 1;
    SetThreadFunc(&CStorage::threadSave);
    Start(0, static_cast<ThreadPriority>(3), 0x4000);
}

void CStorage::SaveAlt(int slot, void* buf, int size, const void* p5, const void* p6,
                       const void* p7, int p8) {
    m_io.slot = slot;
    m_io.buf = buf;
    m_io.size = size;
    m_io.sub_size1 = size;
    m_io.sub_size2 = size;
    m_io.sub_size3 = size;
    m_io.sub_size4 = 0;
    m_io.p5 = p5;
    m_io.p6 = p6;
    m_io.p7 = p7;
    m_io.p8 = -1;
    m_io.p9 = -1;
    m_io.p10 = nullptr;
    m_io.unk1f8 = 4;
    m_io.unk1fc = p8;
    m_io.unk200 = 1;
    m_loaded_size = 0;
    m_unk_e8 = 0;
    m_busy = 1;
    SetThreadFunc(&CStorage::threadSaveAlt);
    Start(0, static_cast<ThreadPriority>(3), 0x4000);
}

void CStorage::UnsupportedOp18() {
    if (m_error == 0 || m_error == 5) {
        m_error = 5;
    }
    m_ok = 0;
}

int CStorage::IsIoComplete() const {
    return m_busy == 0;
}

int CStorage::IsOk() const {
    return m_ok;
}

int CStorage::GetLoadedSize() const {
    return m_loaded_size;
}

int CStorage::GetUnkEC() const {
    return m_unk_ec;
}

template <>
void CProc<CStorage>::ClearProc() {
    SetProc(nullptr);
}

}  // namespace ao
}  // namespace XG
