#include "Game/MatchingLobby/NetworkManager.h"
#include "Game/Common/JobManager.h"
#include "Game/MatchingLobby/INetworkEvent.h"
#include "Job/Functor.h"

namespace XG {
namespace Job {
// Retail expands the helper's destructor here, as in LightContainer.
inline Helper::~Helper() {
    Clear();
}
}  // namespace Job

// GUESS: names. View of the object returned by CNetLite's slot 41.
struct NetLiteSessions {
    struct Session {
        int GetValue() const;                // ICF 0x140043140
    };
    int GetHost() const;                     // ICF 0x1400433e0
    int GetOwn() const;                      // ICF 0x140092950
    int GetUnknown38() const;                // ICF 0x140047790
    Session* GetSession(int session) const;  // 0x140771ea0
};

// RTTI: XG::CNetLite. Only the slots used here are known; names are GUESS.
class CNetLite {
public:
    static int IsCreated();         // 0x14076b3f0
    static void Create(int value);  // 0x1407692e0
    static CNetLite* GetInstance(); // 0x14076ac50
    static void Destroy();          // 0x14076a920

    virtual ~CNetLite();
    virtual void Initialize(int a, int b, int c);
    virtual void vf02(); virtual void vf03(); virtual void vf04(); virtual void vf05();
    virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10(); virtual void vf11(); virtual void vf12(); virtual void vf13();
    virtual void vf14(); virtual void vf15(); virtual void vf16(); virtual void vf17();
    virtual void vf18(); virtual void vf19(); virtual void vf20(); virtual void vf21();
    virtual void vf22(); virtual void vf23(); virtual void vf24(); virtual void vf25();
    virtual void vf26(); virtual void vf27(); virtual void vf28(); virtual void vf29();
    virtual void vf30(); virtual void vf31(); virtual void vf32(); virtual void vf33();
    virtual void vf34(); virtual void vf35(); virtual void vf36(); virtual void vf37();
    virtual void vf38();
    virtual int vf39();
    virtual void vf40();
    virtual NetLiteSessions* GetSessions();  // slot 41
    virtual void vf42(); virtual void vf43(); virtual void vf44(); virtual void vf45();
    virtual void vf46(); virtual void vf47(); virtual void vf48(); virtual void vf49();
    virtual void vf50(); virtual void vf51(); virtual void vf52(); virtual void vf53();
    virtual void vf54(); virtual void vf55(); virtual void vf56();
    virtual void vf57(int value);
};

namespace Game {
namespace MatchingLobby {

namespace {
const int kEventJobSection = 0x12;
}

NetworkManager::NetworkManager()
    : m_monitor20(0),
      m_ownsNet48(0),
      m_active4c(0),
      m_session50(0),
      m_host54(0),
      m_hostSession58(0),
      m_value5c(0),
      m_unknown60(0),
      m_unknown64(0),
      m_unknown320(nullptr) {
    if (!CNetLite::IsCreated()) {
        CNetLite::Create(1);
        CNetLite::GetInstance()->Initialize(0, 1, 5);
        m_ownsNet48 = 1;
    }
    Func46BB10();
    if (CNetLite::IsCreated()) {
        NetLiteSessions* sessions = CNetLite::GetInstance()->GetSessions();
        m_hostSession58 = sessions->GetHost();
        m_session50 = sessions->GetOwn();
        if (m_hostSession58 == m_session50) {
            m_host54 = 1;
        }
        if (CNetLite::GetInstance()->vf39()) {
            CNetLite::GetInstance()->vf57(3);
            CNetLite::GetInstance()->vf57(4);
        }
    } else {
        m_host54 = 1;
    }
}

void NetworkManager::Finalize() {
    Clear();
    m_active4c = 0;
    m_events290.Clear();
    m_jobs2d8.Clear();
    m_members68.Clear();
}

NetworkManager::~NetworkManager() {
    Finalize();
    if (m_ownsNet48) {
        CNetLite::Destroy();
    }
}

int NetworkManager::GetHostSession() {
    if (CNetLite::IsCreated()) {
        return CNetLite::GetInstance()->GetSessions()->GetUnknown38();
    }
    return 0;
}

int NetworkManager::GetSessionValue(int session) {
    return CNetLite::GetInstance()->GetSessions()->GetSession(session)->GetValue();
}

int NetworkManager::IsConnected() {
    return s_instance != nullptr ? CNetLite::IsCreated() : 0;
}

// Adds an event; its job starts at once when start is 1.
INetworkEvent* NetworkManager::AddEvent(INetworkEvent* event, int start) {
    if (event == nullptr) {
        return nullptr;
    }
    MonitorLock lock(m_monitor20);
    m_events290.PushValue(event);
    if (start == 1) {
        unsigned int index = m_events290.GetCount() - 1;
        m_jobs2d8.Entry(index) = StartJob(index);
    }
    return event;
}

void NetworkManager::Send(INetPacket* packet, int flag, int target) {
    Func46C1D0(packet, flag, -1, target);
}

// Queues a valid packet while the manager runs.
void NetworkManager::Queue(INetPacket* packet, int flag, int target) {
    if (!m_active4c || !CNetLite::IsCreated() || !packet->vf01()) {
        return;
    }
    MonitorLock lock(m_monitor20);
    int size = packet->GetSize();
    Func46C020(flag, packet->GetData(), size, target, 0);
}

// Restarts the job of every event.
void NetworkManager::Start(int value) {
    Clear();
    m_active4c = 0;
    Func46BB10();
    m_value5c = value;
    for (unsigned int i = 0; i < m_events290.GetCount(); ++i) {
        Job::HandlePrefix* job = StartJob(i);
        if (job != nullptr) {
            m_jobs2d8.At(i) = job;
        }
    }
    m_active4c = 1;
}

void NetworkManager::UpdateSession() {
    m_session50 = CNetLite::GetInstance()->GetSessions()->GetOwn();
}

// Registers the per-frame job of one event; events with slot 8 set only run
// where +0x54 is set.
Job::HandlePrefix* NetworkManager::StartJob(unsigned int index) {
    INetworkEvent* event = m_events290.At(index);
    if (event->vf08() && !m_host54) {
        return nullptr;
    }
    if (!event->vf10(m_value5c)) {
        return nullptr;
    }
    return RegisterJobImpl(
        reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(kEventJobSection)),
        event, &INetworkEvent::vf03, nullptr);
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
