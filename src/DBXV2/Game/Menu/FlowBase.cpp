#include "XG/Heap.h"
#include "Game/Menu/FlowBase.h"
#include "Game/Menu/RecordMain.h"
#include "Game/Menu/SearchSession.h"

namespace XG {
namespace Game {
namespace Menu {

int sub_14066d5c0(OggyBase* menu);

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
    return g_14158d110->sub_140731050();
}

void FlowBase::StopSearch() {
    SessionLock lock;
    RemoveListener();
    g_14158d110->sub_140732ae0();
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
