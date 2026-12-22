#include "XG/Heap.h"
#include "Game/Menu/FlowBase.h"

namespace XG {
namespace Game {
namespace Menu {
// GUESS: only the size, the constructor and the result are known here.
class RecordMain : public OggyBaseSe {
public:
    RecordMain(int type, unsigned __int64 target_id, int target_type, int value4, int value5, int value6,
               int value7, int value8);  // 0x1405ba790
    ~RecordMain() override;
    int GetResult();                     // 0x140554da0
private:
    unsigned char m_unknown[0x3f0 - sizeof(OggyBaseSe)];
};
static_assert(sizeof(RecordMain) == 0x3f0, "record screen allocation");

// GUESS: names. Listeners of the finished searches.
class SearchListenerList {
public:
    void sub_1406b70c0(Agent::Client::ISearchListener* listener);
};

// View of the network session; only its search listeners are used here.
struct SearchSession {
    unsigned char unknown0000[0x7ca8];
    SearchListenerList listeners7ca8;
};
extern SearchSession* g_14158d110;

int sub_14066d5c0(OggyBase* menu);
void sub_1406a3b90();
void sub_1406a3f20();
int sub_140731050(SearchSession* session);
void sub_140732ae0(SearchSession* session);

namespace {
// Scoped session lock.
struct SessionLock {
    SessionLock() { sub_1406a3b90(); }
    ~SessionLock() { sub_1406a3f20(); }
};
}

FlowBase::FlowBase()
    : FlowOggyBase(0, 0), m_state1e8(nullptr), m_target_id1f8(0), m_target_type200(3), m_result204(5),
      m_record208(nullptr), m_value210(2) {
    SetMenuFlagMask(8, 1);
    SetState(&FlowBase::Start);
}

FlowBase::~FlowBase() {
    StopSearch();
    SetState(nullptr);
    if (m_record208) {
        delete m_record208;
        m_record208 = nullptr;
    }
}

void FlowBase::vf11(Eva::EmDrawContext* ctx) {
    if (m_record208) m_record208->vf11(ctx);
}

int FlowBase::GetResult() { return m_result204; }

unsigned __int64 FlowBase::GetTargetId() { return m_target_id1f8; }

void FlowBase::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (m_state1e8) (this->*m_state1e8)();
    if (m_record208) {
        m_record208->vf09(elapsed);
        SetMenuFlagMask(0x10, sub_14066d5c0(m_record208));
    }
}

int FlowBase::IsAvailable() {
    SessionLock lock;
    return sub_140731050(g_14158d110);
}

void FlowBase::StopSearch() {
    SessionLock lock;
    RemoveListener();
    sub_140732ae0(g_14158d110);
}

void FlowBase::RemoveListener() {
    SessionLock lock;
    g_14158d110->listeners7ca8.sub_1406b70c0(this);
}

void FlowBase::SetState(const State& state) { m_state1e8 = state; }

void FlowBase::Finish() {
    SetMenuFlagMask(4, 0);
    SetMenuFlagMask(1, 1);
    SetState(nullptr);
}

void FlowBase::Cancel() {
    SetMenuFlagMask(4, 1);
    SetMenuFlagMask(1, 1);
    SetState(nullptr);
}

void FlowBase::UpdateRecord() {
    if (!m_record208->IsSuspended()) return;
    if (m_record208->GetMenuFlag2()) {
        m_result204 = m_record208->GetResult();
        SetState(&FlowBase::Cancel);
    } else {
        m_target_id1f8 = 0;
        m_target_type200 = 3;
        m_result204 = 5;
        SetState(&FlowBase::CloseRecord);
    }
    if (m_record208) {
        delete m_record208;
        m_record208 = nullptr;
    }
    SetMenuFlagMask(8, 1);
    SetMenuFlagMask(0x10, 0);
}

void FlowBase::OpenRecord() {
    if (m_record208) {
        delete m_record208;
        m_record208 = nullptr;
    }
    m_record208 = new (nullptr, -1, nullptr)
        RecordMain(0, m_target_id1f8, m_target_type200, 0, 0, 0, 0, -1);
    SetMenuFlagMask(8, 0);
    SetState(&FlowBase::UpdateRecord);
}
}
}
}
