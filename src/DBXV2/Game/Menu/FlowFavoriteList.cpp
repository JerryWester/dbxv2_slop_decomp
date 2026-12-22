#include "XG/Heap.h"
#include "Game/Menu/FlowFavoriteList.h"
#include "Game/Menu/RecordMain.h"
#include "Game/Menu/SearchSession.h"

namespace XG {
namespace Game {
namespace Menu {
// GUESS: names. Record of a favorite player; only its size is used.
struct SearchSource1ce0 {
    unsigned char unknown[0xd0];
};

FlowFavoriteList::FlowFavoriteList() : m_list220(nullptr), m_keep_list228(0) {}

FlowFavoriteList::~FlowFavoriteList() {
    if (m_list220) {
        delete m_list220;
        m_list220 = nullptr;
    }
}

void FlowFavoriteList::vf11(Eva::EmDrawContext* ctx) {
    FlowBase::vf11(ctx);
    if (m_list220) m_list220->vf11(ctx);
}

void FlowFavoriteList::vf05(const std::vector<SearchSource1ce0>& found) {
    if (m_list220 == nullptr || m_list220->IsSuspended()) return;
    for (std::vector<SearchSource1ce0>::const_iterator it = found.begin(); it != found.end(); ++it) {
        m_list220->Add(&*it);
    }
    m_list220->Clear();
    RemoveListener();
}

void FlowFavoriteList::vf09(float elapsed) {
    FlowBase::vf09(elapsed);
    if (m_list220) m_list220->vf09(elapsed);
}

// Registers the listener and requests the favorites; the listener is removed
// again when the request cannot start.
int FlowFavoriteList::BeginSearch() {
    SessionLock lock;
    g_14158d110->listeners7ca8.sub_1406b52f0(this);
    if (!g_14158d110->sub_140731a30()) {
        g_14158d110->listeners7ca8.sub_1406b70c0(this);
        return 0;
    }
    return 1;
}

void FlowFavoriteList::UpdateList() {
    if (!m_list220->IsSuspended()) return;
    if (m_list220->GetMenuFlag2()) {
        m_target_id1f8 = m_list220->GetSelectedId();
        SessionLock lock;
        m_target_type200 = 3;
        if (g_14158d110->sub_140730f00()) {
            m_target_type200 = g_14158d110->sub_140730ec0(m_target_id1f8) ? 2 : 0;
        }
        SetState(static_cast<State>(&FlowFavoriteList::OpenRecord));
        return;
    }
    StopSearch();
    SetState(static_cast<State>(&FlowFavoriteList::Finish));
    if (m_list220) {
        delete m_list220;
        m_list220 = nullptr;
    }
}

void FlowFavoriteList::ResumeList() {
    m_list220->Close(m_keep_list228 == 0);
    if (m_keep_list228 == 0) {
        m_list220->sub_1405deda0();
        if (!BeginSearch()) {
            if (m_list220) {
                delete m_list220;
                m_list220 = nullptr;
            }
            SetState(static_cast<State>(&FlowFavoriteList::Finish));
            return;
        }
    }
    SetState(static_cast<State>(&FlowFavoriteList::UpdateList));
}

void FlowFavoriteList::OpenList() {
    if (!IsAvailable()) {
        SetState(static_cast<State>(&FlowFavoriteList::Finish));
        return;
    }
    m_list220 = new (nullptr, -1, nullptr) SearchList(4, 0, 1, 0x32);
    SetState(static_cast<State>(&FlowFavoriteList::StartSearch));
}

void FlowFavoriteList::StartSearch() {
    if (!m_list220->vf07()) return;
    if (!BeginSearch()) {
        if (m_list220) {
            delete m_list220;
            m_list220 = nullptr;
        }
        SetState(static_cast<State>(&FlowFavoriteList::Finish));
        return;
    }
    SetState(static_cast<State>(&FlowFavoriteList::UpdateList));
}

void FlowFavoriteList::CloseRecord() {
    SetState(static_cast<State>(&FlowFavoriteList::ResumeList));
}

void FlowFavoriteList::UpdateRecord() {
    if (!m_record208->IsSuspended()) return;
    if (m_record208->GetMenuFlag2()) {
        m_result204 = m_record208->GetResult();
        SetState(static_cast<State>(&FlowFavoriteList::Cancel));
    } else {
        m_target_id1f8 = 0;
        m_target_type200 = 3;
        m_result204 = 5;
        SetState(static_cast<State>(&FlowFavoriteList::CloseRecord));
    }
    m_keep_list228 = m_record208->sub_14029c0d0();
    if (m_record208) {
        delete m_record208;
        m_record208 = nullptr;
    }
    SetMenuFlagMask(8, 1);
    SetMenuFlagMask(0x10, 0);
}

void FlowFavoriteList::Start() {
    SetState(static_cast<State>(&FlowFavoriteList::OpenList));
}
}
}
}
