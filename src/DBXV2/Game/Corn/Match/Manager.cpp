#include <cstring>

__declspec(dllimport) void* operator new(unsigned __int64 size, const char* name, int line, const char* file);
__declspec(dllimport) void operator delete(void* p, const char* name, int line, const char* file);
#define XG_NEW new (nullptr, -1, nullptr)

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
class CStateProc {  // GUESS: ao::CProc<T>, state holder at CManager+0x18
public:
    virtual void v0();
    int GetState();
    void SetState(int state);
    void Reset(int);
    T* m_owner;
    int m_state;  // 0x10
};
template <class T>
int CStateProc<T>::GetState() { return m_state; }
template <class T>
void CStateProc<T>::SetState(int state) { m_state = state; }
template <class T>
class CPointerTable {
public:
    virtual ~CPointerTable();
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
    unsigned int m_capacity;  // 0x08
    unsigned int m_count;     // 0x0c
    T** m_data;               // 0x10
};
namespace Match {
class CManager;
class CSearcher { public: CSearcher(CManager* owner); char pad[0x148]; };
class CSession { public: CSession(CManager* owner, unsigned int a, unsigned int b); void Update(); char pad[0x7d0]; };
class CManager {
public:
    virtual ~CManager(); virtual void v01(); virtual void v02(); virtual void v03(); virtual void v04(); virtual void v05();
    virtual int IsOnline(); virtual unsigned int GetPhase();  // [6] [7] GUESS
    virtual void v08(); virtual void v09(); virtual void v10(); virtual void v11();
    virtual void OnStart();  // [12]
    int IsReady();
    int IsBelowPhase3();
    void Cancel();
    void Start();
    CSearcher* CreateSearcher();
    CSession* CreateSession(unsigned int a, unsigned int b);
    void Begin();
    void UpdateSessions();
    int IsActive();     // GUESS: vf02, state < 4
    int IsSearching();  // GUESS: vf10, state == 1
    int IsCancelling(); // GUESS: vf13, state == 3
    int IsIdle();       // GUESS: vf14, state == 0
    void RemoveSession(CSession* session);
    void RemoveSearcher(CSearcher* searcher);
    static int IsExist();
    static void DeleteInstance();
    static CManager* s_instance;
    char pad08[0x10];
    CStateProc<CManager> m_proc;                    // 0x18
    char pad30[0x70];
    CPointerTable<CSession> m_sessions;   // 0xa0
    CPointerTable<CSearcher> m_searchers; // 0xb8
    char padd0[0x130];
    unsigned long long m_mode;            // 0x200
};
int CManager::IsReady() { return m_proc.GetState() == 2; }
int CManager::IsSearching() { return m_proc.GetState() == 1; }
int CManager::IsIdle() { return m_proc.GetState() == 0; }
int CManager::IsCancelling() { return m_proc.GetState() == 3; }
int CManager::IsActive() { return (unsigned int)m_proc.GetState() < 4; }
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
void CManager::Cancel() {
    if (m_proc.GetState() && m_proc.GetState() != 3) m_proc.SetState(3);
}
void CManager::Start() {
    if (m_proc.GetState()) {
        std::memset(&m_mode, 0, sizeof(m_mode));
        OnStart();
    } else {
        m_proc.SetState(1);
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
void CManager::Begin() {
    if (CInternet::GetInstance()->IsBusy()) {
        m_mode = 2;
        OnStart();
    }
    m_proc.Reset(0);
}
void CManager::UpdateSessions() {
    if (CInternet::GetInstance()->IsBusy()) return;
    if (IsOnline()) return;
    if (m_proc.GetState() == 2 || m_proc.GetState() == 3) {
        for (unsigned int i = 0; i < m_sessions.m_count; i++) m_sessions.m_data[i]->Update();
    }
}
}  // namespace Match
}  // namespace Corn
}  // namespace Game
}  // namespace XG
