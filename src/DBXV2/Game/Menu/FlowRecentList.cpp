#include "XG/Heap.h"
#include "Game/Menu/FlowRecentList.h"
#include "Game/Menu/SearchSession.h"

namespace XG {
namespace Game {
namespace Menu {
int sub_14066d5c0(OggyBase* menu);

FlowRecentList::FlowRecentList()
    : OggyBaseSe(0, 0), m_list1f0(nullptr), m_result1f8(5), m_record200(nullptr), m_target_id208(0),
      m_target_type210(3) {
    m_list1f0 = new (nullptr, -1, nullptr) SearchList(6, 0, 1, 0x32);
    SessionLock lock;
    std::vector<SearchSourceDea40> players;
    g_14158d110->sub_140730520(&players);
    for (std::vector<SearchSourceDea40>::const_iterator it = players.begin(); players.end() != it; ++it) {
        m_list1f0->sub_1405dea40(&*it);
    }
    m_list1f0->Clear();
}

FlowRecentList::~FlowRecentList() {
    if (m_list1f0) {
        delete m_list1f0;
        m_list1f0 = nullptr;
    }
    if (m_record200) {
        delete m_record200;
        m_record200 = nullptr;
    }
}

void FlowRecentList::vf11(Eva::EmDrawContext* ctx) {
    OggyBaseSe::vf11(ctx);
    if (m_list1f0) m_list1f0->vf11(ctx);
    if (m_record200) m_record200->vf11(ctx);
}

void FlowRecentList::vf09(float elapsed) {
    OggyBaseSe::vf09(elapsed);
    if (!m_list1f0) return;
    m_list1f0->vf09(elapsed);
    if (m_record200) {
        m_record200->vf09(elapsed);
        SetMenuFlagMask(0x10, sub_14066d5c0(m_record200));
    }
    if (!m_record200) {
        if (!m_list1f0->IsSuspended()) return;
        if (m_list1f0->GetMenuFlag2()) {
            m_target_id208 = m_list1f0->GetSelectedId();
            SessionLock lock;
            m_target_type210 = 3;
            if (g_14158d110->sub_140730f00()) {
                m_target_type210 = g_14158d110->sub_140730ec0(m_target_id208) ? 2 : 0;
            }
            if (m_record200) {
                delete m_record200;
                m_record200 = nullptr;
            }
            m_record200 = new (nullptr, -1, nullptr)
                RecordMain(0, m_target_id208, m_target_type210, 0, 0, 0, 0, -1);
        } else {
            vf12();
        }
    } else if (m_record200->IsSuspended()) {
        if (m_record200->GetMenuFlag2()) {
            m_result1f8 = m_record200->GetResult();
            SetMenuFlagMask(4, 1);
            SetMenuFlagMask(1, 1);
        } else {
            m_target_id208 = 0;
            m_target_type210 = 3;
            m_result1f8 = 5;
        }
        m_list1f0->Close(0);
        if (m_record200) {
            delete m_record200;
            m_record200 = nullptr;
        }
        SetMenuFlagMask(0x10, 0);
    }
}
}
}
}
