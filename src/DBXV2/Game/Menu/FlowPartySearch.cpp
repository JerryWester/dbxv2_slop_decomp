#include "XG/Heap.h"
#include "Game/Menu/FlowPartySearch.h"

namespace XG {
namespace Game {
namespace Menu {
// GUESS: names. Record of a finished party search; only its size is used.
struct SearchSource22d0 {
    unsigned char unknown[0xe0];
};

// GUESS: names. Listeners of the finished searches.
class SearchListenerList {
public:
    void sub_1406b52f0(Agent::Client::ISearchListener* listener);  // adds it
    void sub_1406b70c0(Agent::Client::ISearchListener* listener);  // removes it
};

// View of the network session; only its party search is used here.
struct SearchSession {
    int sub_140730d10();
    int sub_140730e80();
    int sub_140732af0(const PartySearchParam* param);  // starts the search
    unsigned char unknown0000[0x7ca8];
    SearchListenerList listeners7ca8;
};
extern SearchSession* g_14158d110;

void sub_1406a3b90();
void sub_1406a3f20();

namespace {
// Scoped session lock.
struct SessionLock {
    SessionLock() { sub_1406a3b90(); }
    ~SessionLock() { sub_1406a3f20(); }
};
}

FlowPartySearch::FlowPartySearch() : m_setting220(nullptr), m_list228(nullptr) {
    m_param230.kind = 1;
    m_param230.members = 2;
    m_param230.rule = 2;
    m_param230.map = 0;
}

FlowPartySearch::~FlowPartySearch() {
    if (m_setting220) {
        delete m_setting220;
        m_setting220 = nullptr;
    }
    if (m_list228) {
        delete m_list228;
        m_list228 = nullptr;
    }
}

void FlowPartySearch::vf11(Eva::EmDrawContext* ctx) {
    FlowBase::vf11(ctx);
    if (m_setting220) m_setting220->vf11(ctx);
    if (m_list228) m_list228->vf11(ctx);
}

void FlowPartySearch::vf03(const std::vector<SearchSource22d0>& found) {
    if (m_list228 == nullptr || m_list228->IsSuspended()) return;
    for (std::vector<SearchSource22d0>::const_iterator it = found.begin(); it != found.end(); ++it) {
        m_list228->Add(&*it);
    }
    m_list228->Clear();
    RemoveListener();
}

void FlowPartySearch::vf09(float elapsed) {
    FlowBase::vf09(elapsed);
    if (m_setting220) m_setting220->vf09(elapsed);
    if (m_list228) m_list228->vf09(elapsed);
}

int FlowPartySearch::IsAvailable() {
    SessionLock lock;
    return g_14158d110->sub_140730d10() && g_14158d110->sub_140730e80();
}

void FlowPartySearch::UpdateList() {
    if (!m_list228->IsSuspended()) return;
    if (m_list228->GetMenuFlag2()) {
        m_target_id1f8 = m_list228->GetSelectedId();
        m_target_type200 = m_list228->GetSelectedValue68();
        SetState(static_cast<State>(&FlowPartySearch::OpenRecord));
        return;
    }
    StopSearch();
    SetState(static_cast<State>(&FlowPartySearch::OpenSetting));
    if (m_list228) {
        delete m_list228;
        m_list228 = nullptr;
    }
}

void FlowPartySearch::ResumeList() {
    m_list228->Close(0);
    SetState(static_cast<State>(&FlowPartySearch::UpdateList));
}

void FlowPartySearch::OpenList() {
    m_param230 = m_setting220->GetPartyParam();
    if (m_setting220) {
        delete m_setting220;
        m_setting220 = nullptr;
    }
    m_list228 = new (nullptr, -1, nullptr) SearchList(2, 0, 1, 0x32);
    SetState(static_cast<State>(&FlowPartySearch::StartSearch));
}

// Registers the listener and starts the search; the listener is removed again
// when the search cannot start.
inline int FlowPartySearch::BeginSearch() {
    SessionLock lock;
    g_14158d110->listeners7ca8.sub_1406b52f0(this);
    if (!g_14158d110->sub_140732af0(&m_param230)) {
        g_14158d110->listeners7ca8.sub_1406b70c0(this);
        return 0;
    }
    return 1;
}

void FlowPartySearch::StartSearch() {
    if (!m_list228->vf07()) return;
    if (!BeginSearch()) {
        if (m_list228) {
            delete m_list228;
            m_list228 = nullptr;
        }
        SetState(static_cast<State>(&FlowPartySearch::OpenSetting));
        return;
    }
    SetState(static_cast<State>(&FlowPartySearch::UpdateList));
}

void FlowPartySearch::CloseRecord() {
    SetState(static_cast<State>(&FlowPartySearch::ResumeList));
}

void FlowPartySearch::UpdateSetting() {
    if (!m_setting220->IsSuspended()) return;
    if (m_setting220->GetMenuFlag2()) {
        SetState(static_cast<State>(&FlowPartySearch::OpenList));
    } else {
        SetState(static_cast<State>(&FlowPartySearch::Finish));
    }
}

void FlowPartySearch::OpenSetting() {
    if (m_setting220) {
        delete m_setting220;
        m_setting220 = nullptr;
    }
    if (!IsAvailable()) {
        SetState(static_cast<State>(&FlowPartySearch::Finish));
        return;
    }
    m_setting220 = new (nullptr, -1, nullptr) SearchSetting(SearchSetting::kModeParty);
    SetState(static_cast<State>(&FlowPartySearch::UpdateSetting));
}

void FlowPartySearch::Start() {
    SetState(static_cast<State>(&FlowPartySearch::OpenSetting));
}
}
}
}
