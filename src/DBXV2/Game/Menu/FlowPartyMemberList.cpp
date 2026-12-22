#include "XG/Heap.h"
#include "Game/Menu/FlowPartyMemberList.h"
#include "Game/Menu/RecordMain.h"
#include "Game/Menu/SearchSession.h"

namespace XG {
namespace Game {
namespace Menu {
FlowPartyMemberList::FlowPartyMemberList() : m_list220(nullptr), m_own_id4f8(0) {}

FlowPartyMemberList::~FlowPartyMemberList() {
    if (m_list220) {
        delete m_list220;
        m_list220 = nullptr;
    }
}

void FlowPartyMemberList::vf11(Eva::EmDrawContext* ctx) {
    FlowBase::vf11(ctx);
    if (m_list220) m_list220->vf11(ctx);
}

void FlowPartyMemberList::vf09(float elapsed) {
    FlowBase::vf09(elapsed);
    if (m_list220) m_list220->vf09(elapsed);
}

void FlowPartyMemberList::UpdateList() {
    if (!m_list220->IsSuspended()) return;
    if (m_list220->GetMenuFlag2()) {
        int result = m_list220->sub_14029ae80();
        if (result == 0) {
            m_target_id1f8 = m_list220->GetSelectedId();
            m_target_type200 = m_list220->GetSelectedValue68();
            SetState(static_cast<State>(&FlowPartyMemberList::OpenRecord));
        } else if (result == 1) {
            m_value210 = 0;
            StopSearch();
            SetState(static_cast<State>(&FlowPartyMemberList::Cancel));
            if (m_list220) {
                delete m_list220;
                m_list220 = nullptr;
            }
        } else if (result == 2) {
            m_value210 = 1;
            StopSearch();
            SetState(static_cast<State>(&FlowPartyMemberList::Cancel));
            if (m_list220) {
                delete m_list220;
                m_list220 = nullptr;
            }
        }
    } else {
        StopSearch();
        SetState(static_cast<State>(&FlowPartyMemberList::Finish));
        if (m_list220) {
            delete m_list220;
            m_list220 = nullptr;
        }
    }
}

void FlowPartyMemberList::ResumeList() {
    m_list220->Close(0);
    SetState(static_cast<State>(&FlowPartyMemberList::UpdateList));
}

void FlowPartyMemberList::OpenList() {
    if (!IsAvailable()) {
        SetState(static_cast<State>(&FlowPartyMemberList::Finish));
        return;
    }
    SessionLock lock;
    m_party228.sub_140721040(g_14158d110->sub_1407301b0());
    m_own_id4f8 = g_14158d110->own_id6530;
    // The party leader gets another list title than the other members.
    int mode = m_party228.leader_id2b8 != m_own_id4f8 ? 12 : 11;
    m_list220 = new (nullptr, -1, nullptr) SearchList(5, mode, 1, 0x32);
    SetState(static_cast<State>(&FlowPartyMemberList::FillList));
}

void FlowPartyMemberList::FillList() {
    if (!m_list220->vf07()) return;
    if (m_list220 && !m_list220->IsSuspended()) {
        const PartyInfo& party = m_party228;
        for (const SearchSource1ee0* it = party.members010.begin(); it != party.members010.end(); ++it) {
            m_list220->Add(it, party.leader_id2b8);
        }
        m_list220->Clear();
        RemoveListener();
    }
    SetState(static_cast<State>(&FlowPartyMemberList::UpdateList));
}

void FlowPartyMemberList::CloseRecord() {
    SetState(static_cast<State>(&FlowPartyMemberList::ResumeList));
}

void FlowPartyMemberList::OpenRecord() {
    if (m_record208) {
        delete m_record208;
        m_record208 = nullptr;
    }
    SessionLock lock;
    int value = g_14158d110->sub_140730f00();
    m_record208 = new (nullptr, -1, nullptr)
        RecordMain(0, m_target_id1f8, m_target_type200, 0, 0, value, 0, -1);
    SetMenuFlagMask(8, 0);
    SetState(static_cast<State>(&FlowPartyMemberList::UpdateRecord));
}

void FlowPartyMemberList::Start() {
    SetState(static_cast<State>(&FlowPartyMemberList::OpenList));
}
}
}
}
