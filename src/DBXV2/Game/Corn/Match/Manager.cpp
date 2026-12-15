#include "ao/CProcBase.h"
#include "XG/Heap.h"
#include "Afx/IFramework.h"
#include <string.h>

// GUESS: network-library entry points (game code outside the Corn classes).
int sub_140972ae0(unsigned __int64* out);  // negative on failure
void sub_140973db0();

namespace XG {
namespace Game {
namespace Corn {
class CInternet {
public:
    static CInternet* GetInstance();
    virtual void v0(); virtual void v1(); virtual void v2(); virtual void v3(); virtual void v4(); virtual void v5();
    virtual int IsBusy();  // [6]
};
template <class T>
class CPointerTable {
public:
    CPointerTable() {
        m_data = nullptr;
        m_capacity = 0;
        m_count = 0;
    }
    virtual ~CPointerTable() { Clear(); }
    void Initialize(unsigned int capacity) {
        Clear();
        m_capacity = capacity;
        m_count = 0;
        m_data = XG_NEW T*[capacity];
        memset(m_data, 0, capacity * sizeof(T*));
    }
    void Clear() {
        if (m_data) {
            delete[] m_data;
            m_data = nullptr;
        }
        m_capacity = 0;
        m_count = 0;
    }
    void Add(T* p) { m_data[m_count] = p; m_count++; }
    void Remove(T* p) {
        for (unsigned int i = 0; i < m_count; i++) {
            if (m_data[i] == p) {
                for (unsigned int j = i + 1; j < m_count; j++) m_data[j - 1] = m_data[j];
                m_count--;
                m_data[m_count] = nullptr;
                return;
            }
        }
    }
    unsigned int GetCount() const { return m_count; }
    T* Get(unsigned int index) const { return m_data[index]; }
    unsigned int m_capacity;  // 0x08
    unsigned int m_count;     // 0x0c
    T** m_data;               // 0x10
};
namespace Match {
class CManager;
class CSearcher {
public:
    CSearcher(CManager* owner);
    virtual void vf00();
    virtual void Release();  // [1]
    char pad[0x140];
};
class CSession {
public:
    CSession(CManager* owner, unsigned int a, unsigned int b);
    virtual void vf00();
    virtual void Release();  // [1]
    virtual void vf02(); virtual void vf03(); virtual void vf04(); virtual void vf05(); virtual void vf06();
    virtual void vf07();
    virtual int IsConnected();  // [8]
    void Update();
    void* GetKey() const;  // ICF 0x14057b650 (+0x200)
    // GUESS: per-session network event handlers forwarded from CManager.
    void OnData(unsigned short channel, const void* data);                         // sub_140761af0
    void OnStatus(const void* data, unsigned short kind, const void* extra);        // ICF 0x14001f580
    void OnPacket(const void* data, unsigned short kind, unsigned int size);       // sub_1407631c0
    char pad[0x7c8];
};

// Pure interface (vtable 0x1410fd910: deleting dtor plus 22 _purecall slots).
class Manager {
public:
    virtual ~Manager() {}
    virtual void Initialize() = 0;                                  // [1]
    virtual int IsActive() = 0;                                     // [2]
    virtual void Terminate() = 0;                                   // [3]
    virtual void Begin() = 0;                                       // [4]
    virtual void UpdateSessions() = 0;                              // [5]
    virtual int IsBelowPhase3() = 0;                                // [6]
    virtual unsigned int GetPhase() = 0;                            // [7]
    virtual void SetFinished() = 0;                                 // [8]
    virtual void Start() = 0;                                       // [9]
    virtual int IsSearching() = 0;                                  // [10]
    virtual int IsReady() = 0;                                      // [11]
    virtual void Cancel() = 0;                                      // [12]
    virtual int IsCancelling() = 0;                                 // [13]
    virtual int IsIdle() = 0;                                       // [14]
    virtual CSearcher* CreateSearcher() = 0;                        // [15]
    virtual unsigned int GetSearcherCount() = 0;                    // [16]
    // MSVC lays overloads out in reverse declaration order: the non-const form is slot 18/22.
    virtual CSearcher* GetSearcher(unsigned int index) = 0;         // [18]
    virtual CSearcher* GetSearcher(unsigned int index) const = 0;   // [17]
    virtual CSession* CreateSession(unsigned int a, unsigned int b) = 0;  // [19]
    virtual unsigned int GetSessionCount() = 0;                     // [20]
    virtual CSession* GetSession(unsigned int index) = 0;           // [22]
    virtual CSession* GetSession(unsigned int index) const = 0;     // [21]
};

// Network event sink (RTTI NetworkCallback, vtable 0x1410feca0); empty handlers fold to 0x14001f580.
class NetworkCallback {
public:
    NetworkCallback();           // sub_140764a00
    virtual ~NetworkCallback();  // sub_140764a20
    virtual void OnEvent(unsigned int unused, unsigned short code, void* arg3, int result) {}  // [1]
    virtual void vf02() {}                                                                          // [2]
    virtual void OnData(unsigned int unused, void* key, unsigned short channel, const void* data) {}  // [3]
    virtual void OnStatus(unsigned int unused, void* key, const void* data, unsigned short kind,
                          const void* extra) {}                                                       // [4]
    virtual void vf05() {}                                                                          // [5]
    virtual void vf06() {}                                                                          // [6]
    virtual void OnPacket(unsigned int unused, void* key, const void* data, unsigned short kind,
                          unsigned int size) {}                                                       // [7]
    unsigned short m_unk08;  // ctor writes only this word; six tail-padding bytes unchanged
};

struct NetworkServer {
    NetworkServer();   // 0x140765af0
    ~NetworkServer();  // 0x140765be0
    char pad[0x78];
};
struct NetworkWorld {
    NetworkWorld();   // 0x140765ef0
    ~NetworkWorld();  // 0x140765fb0
    char pad[0xb8];
};

class CManager : public Manager, public NetworkCallback, public ao::CProc<CManager> {
public:
    CManager() {
        m_unk78 = 0;
        m_unk7c = 0;
        m_unk80 = 0;
        m_unk84 = 0;
        m_connected = 0;
        m_closed = 1;
        m_unk90 = 0;
        m_unk98 = 0;
        Terminate();
    }
    virtual ~CManager() { Terminate(); }
    virtual void Initialize();
    virtual int IsActive();
    virtual void Terminate();
    virtual void Begin();
    virtual void UpdateSessions();
    virtual int IsBelowPhase3();
    virtual unsigned int GetPhase() { return m_phase; }
    virtual void SetFinished();
    virtual void Start();
    virtual int IsSearching();
    virtual int IsReady();
    virtual void Cancel();
    virtual int IsCancelling();
    virtual int IsIdle();
    virtual CSearcher* CreateSearcher();
    virtual unsigned int GetSearcherCount() { return m_searchers.GetCount(); }
    virtual CSearcher* GetSearcher(unsigned int index) const;
    virtual CSearcher* GetSearcher(unsigned int index);
    virtual CSession* CreateSession(unsigned int a, unsigned int b);
    virtual unsigned int GetSessionCount() { return m_sessions.GetCount(); }
    virtual CSession* GetSession(unsigned int index) const;
    virtual CSession* GetSession(unsigned int index);

    virtual void OnEvent(unsigned int unused, unsigned short code, void* arg3, int result);
    virtual void OnData(unsigned int unused, void* key, unsigned short channel, const void* data);
    virtual void OnStatus(unsigned int unused, void* key, const void* data, unsigned short kind, const void* extra);
    virtual void OnPacket(unsigned int unused, void* key, const void* data, unsigned short kind, unsigned int size);

    void RemoveSession(CSession* session);
    void RemoveSearcher(CSearcher* searcher);
    static void CreateInstance();
    static int IsExist();
    static void DeleteInstance();
    static CManager* s_instance;

private:
    void Shutdown();          // sub_140758f80
    void StateInit(int arg);  // sub_140758900
    void StateNext(int arg);  // GUESS name; proc pointer at0x140758990
    void SetResult(unsigned int phase, int error) {
        m_phase = phase;
        m_error = error;
    }

public:
    int m_unk78;                          // 0x78
    int m_unk7c;                          // 0x7c
    unsigned short m_unk80;               // 0x80
    int m_unk84;                          // 0x84
    int m_connected;                      // 0x88
    int m_closed;                         // 0x8c
    int m_unk90;                          // 0x90
    int m_unk94;                          // 0x94
    void* m_unk98;                        // 0x98, freed by Shutdown
    CPointerTable<CSession> m_sessions;   // 0xa0
    CPointerTable<CSearcher> m_searchers; // 0xb8
    NetworkServer m_server;               // 0xd0
    NetworkWorld m_world;                 // 0x148
    unsigned int m_phase;                 // 0x200
    int m_error;                          // 0x204
    int m_unk208;                         // 0x208
};
// GUESS: backend argument names; these declarations describe observed call ABIs.
extern "C" void sub_1407660c0(NetworkWorld* world);
extern "C" void sub_140765ce0(NetworkServer* server);
extern "C" void sub_1409726b0(unsigned short id);
extern "C" void sub_140972850(unsigned short id);
// ICF zero-return entry0x14001f590 has both argument-less and id call sites.
// Its existing CharaStateNull::vf03 name describes another folded owner.
extern "C" int sub_14001f590(...);

void CManager::StateInit(int) {
    if (GetState() == 0) return;
    if (GetState() == 1) {
        SetProc(&CManager::StateNext);
    } else {
        SetState(0);
        m_phase = 0;
        m_error = 0;
    }
}

void CManager::Shutdown() {
    int state = Afx::IFramework::GetInstance()->DoGetState();
    int exiting = state == 4 || state == 5;
    sub_1407660c0(&m_world);
    sub_140765ce0(&m_server);
    if (exiting) {
        m_unk84 = 0;
        m_connected = 0;
        m_closed = 1;
        m_unk90 = 0;
        m_unk78 = 0;
        return;
    }
    if (m_unk90) {
        sub_14001f590();
        ::operator delete(m_unk98);
        m_unk98 = nullptr;
        m_unk90 = 0;
    }
    if (m_unk84) {
        if (!m_connected) sub_14001f590(m_unk80);
        sub_1409726b0(m_unk80);
        m_unk84 = 0;
    }
    m_connected = 0;
    m_closed = 1;
    if (m_unk7c) {
        sub_140972850(m_unk80);
        m_unk80 = 0;
        m_unk7c = 0;
    }
    if (m_unk78) m_unk78 = 0;
}

int CManager::IsReady() { return GetState() == 2; }
int CManager::IsSearching() { return GetState() == 1; }
int CManager::IsIdle() { return GetState() == 0; }
int CManager::IsCancelling() { return GetState() == 3; }
int CManager::IsActive() { return (unsigned int)GetState() < 4; }
void CManager::CreateInstance() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = XG_NEW CManager();
}
int CManager::IsExist() { return s_instance != nullptr; }
void CManager::DeleteInstance() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
}
void CManager::RemoveSession(CSession* session) { m_sessions.Remove(session); }
void CManager::RemoveSearcher(CSearcher* searcher) { m_searchers.Remove(searcher); }
int CManager::IsBelowPhase3() { return GetPhase() < 3; }
void CManager::SetFinished() {
    m_phase = 4;
    m_error = 0;
}
void CManager::Cancel() {
    if (GetState() && GetState() != 3) SetState(3);
}
void CManager::Start() {
    if (GetState()) {
        m_phase = 0;
        m_error = 0;
        Cancel();
    } else {
        SetState(1);
    }
}
CSearcher* CManager::CreateSearcher() {
    CSearcher* searcher = XG_NEW CSearcher(this);
    m_searchers.Add(searcher);
    return searcher;
}
CSession* CManager::CreateSession(unsigned int a, unsigned int b) {
    CSession* session = XG_NEW CSession(this, a, b);
    m_sessions.Add(session);
    return session;
}
CSearcher* CManager::GetSearcher(unsigned int index) const { return m_searchers.Get(index); }
CSearcher* CManager::GetSearcher(unsigned int index) { return m_searchers.Get(index); }
CSession* CManager::GetSession(unsigned int index) const { return m_sessions.Get(index); }
CSession* CManager::GetSession(unsigned int index) { return m_sessions.Get(index); }
void CManager::Begin() {
    if (CInternet::GetInstance()->IsBusy()) {
        m_phase = 2;
        m_error = 0;
        Cancel();
    }
    Exec(0);
}
void CManager::UpdateSessions() {
    if (CInternet::GetInstance()->IsBusy()) return;
    if (IsBelowPhase3()) return;
    if (GetState() == 2 || GetState() == 3) {
        for (unsigned int i = 0; i < m_sessions.m_count; i++) m_sessions.m_data[i]->Update();
    }
}
void CManager::Initialize() {
    Terminate();
    unsigned __int64 info;
    if (sub_140972ae0(&info) < 0) {
        return;
    }
    m_sessions.Initialize(8);
    m_searchers.Initialize(8);
    SetState(0);
    SetProc(&CManager::StateInit);
}
void CManager::Terminate() {
    Shutdown();
    while (GetSearcherCount()) {
        GetSearcher(0)->Release();
    }
    while (GetSessionCount()) {
        GetSession(0)->Release();
    }
    m_searchers.Clear();
    m_sessions.Clear();
    sub_140973db0();
    m_unk208 = 0;
    SetState(5);
    SetFinished();
    SetProc(nullptr);
}
void CManager::OnEvent(unsigned int, unsigned short code, void*, int result) {
    switch (code) {
    case 0x17:
        m_closed = 1;
        SetResult(1, result);
        break;
    case 0x18:
        if (result >= 0) {
            m_connected = 1;
        } else {
            m_closed = 1;
            SetResult(1, result);
        }
        break;
    case 0x19:
        m_connected = 0;
        m_closed = 1;
        break;
    }
}
void CManager::OnData(unsigned int, void* key, unsigned short channel, const void* data) {
    for (unsigned int i = 0; i < m_sessions.m_count; i++) {
        if (m_sessions.Get(i)->IsConnected() && m_sessions.Get(i)->GetKey() == key) {
            m_sessions.m_data[i]->OnData(channel, data);
            return;
        }
    }
}
void CManager::OnStatus(unsigned int, void* key, const void* data, unsigned short kind, const void* extra) {
    for (unsigned int i = 0; i < m_sessions.m_count; i++) {
        if (m_sessions.Get(i)->IsConnected() && m_sessions.Get(i)->GetKey() == key) {
            m_sessions.m_data[i]->OnStatus(data, kind, extra);
            return;
        }
    }
}
void CManager::OnPacket(unsigned int, void* key, const void* data, unsigned short kind, unsigned int size) {
    for (unsigned int i = 0; i < m_sessions.m_count; i++) {
        if (m_sessions.Get(i)->IsConnected() && m_sessions.Get(i)->GetKey() == key) {
            m_sessions.m_data[i]->OnPacket(data, kind, size);
            return;
        }
    }
}
}  // namespace Match
}  // namespace Corn
}  // namespace Game
}  // namespace XG
