#include "XG/Heap.h"
#include "Game/Menu/FlowAvatarSearch.h"

namespace XG {
namespace Game {
namespace Menu {
// GUESS: names. Records of a finished avatar search; only their size is used.
struct SearchSource2130 {
    unsigned char unknown[0xd0];
};
struct SearchSource2200 {
    unsigned char unknown[0xe0];
};

// GUESS: names. Listeners of the finished searches.
class SearchListenerList {
public:
    void sub_1406b52f0(Agent::Client::ISearchListener* listener);  // adds it
    void sub_1406b70c0(Agent::Client::ISearchListener* listener);  // removes it
};

// View of the network session; only its avatar searches are used here.
struct SearchSession {
    int sub_140732a80();                                // search without conditions
    int sub_140732a90(const AvatarSearchParam* param);  // search with conditions
    unsigned char unknown0000[0x7ca8];
    SearchListenerList listeners7ca8;
};
extern SearchSession* g_14158d110;

int sub_14061b6d0();  // the avatar search conditions exist only while this is nonzero
void sub_1406a3b90();
void sub_1406a3f20();

namespace {
// Scoped session lock.
struct SessionLock {
    SessionLock() { sub_1406a3b90(); }
    ~SessionLock() { sub_1406a3f20(); }
};
}

FlowAvatarSearch::FlowAvatarSearch() : m_setting220(nullptr), m_list228(nullptr) {
    m_param230.scope = 1;
    m_param230.category = 3;
    m_param230.level = 9;
    m_param230.kind = 2;
    m_param230.unknown = 2;
}

FlowAvatarSearch::~FlowAvatarSearch() {
    if (m_setting220) {
        delete m_setting220;
        m_setting220 = nullptr;
    }
    if (m_list228) {
        delete m_list228;
        m_list228 = nullptr;
    }
}

void FlowAvatarSearch::vf11(Eva::EmDrawContext* ctx) {
    FlowBase::vf11(ctx);
    if (m_setting220) m_setting220->vf11(ctx);
    if (m_list228) m_list228->vf11(ctx);
}

void FlowAvatarSearch::vf01(const std::vector<SearchSource2130>& found) {
    if (m_list228 == nullptr || m_list228->IsSuspended()) return;
    for (std::vector<SearchSource2130>::const_iterator it = found.begin(); it != found.end(); ++it) {
        m_list228->Add(&*it);
    }
    m_list228->Clear();
    RemoveListener();
}

void FlowAvatarSearch::vf02(const std::vector<SearchSource2200>& found) {
    if (m_list228 == nullptr || m_list228->IsSuspended()) return;
    for (std::vector<SearchSource2200>::const_iterator it = found.begin(); it != found.end(); ++it) {
        m_list228->Add(&*it);
    }
    m_list228->Clear();
    RemoveListener();
}

void FlowAvatarSearch::vf09(float elapsed) {
    FlowBase::vf09(elapsed);
    if (m_setting220) m_setting220->vf09(elapsed);
    if (m_list228) m_list228->vf09(elapsed);
}

void FlowAvatarSearch::UpdateList() {
    if (!m_list228->IsSuspended()) return;
    if (m_list228->GetMenuFlag2()) {
        m_target_id1f8 = m_list228->GetSelectedId();
        m_target_type200 = m_list228->GetSelectedValue68();
        SetState(static_cast<State>(&FlowAvatarSearch::OpenRecord));
        return;
    }
    StopSearch();
    if (sub_14061b6d0()) {
        SetState(static_cast<State>(&FlowAvatarSearch::OpenSetting));
    } else {
        SetState(static_cast<State>(&FlowAvatarSearch::Finish));
    }
    if (m_list228) {
        delete m_list228;
        m_list228 = nullptr;
    }
}

void FlowAvatarSearch::ResumeList() {
    m_list228->Close(0);
    SetState(static_cast<State>(&FlowAvatarSearch::UpdateList));
}

void FlowAvatarSearch::OpenList() {
    m_param230 = m_setting220->GetAvatarParam();
    if (m_setting220) {
        delete m_setting220;
        m_setting220 = nullptr;
    }
    if (sub_14061b6d0()) {
        m_list228 = new (nullptr, -1, nullptr) SearchList(1, 6, 1, 0x32);
    } else {
        m_list228 = new (nullptr, -1, nullptr) SearchList(1, 7, 1, 0x32);
    }
    SetState(static_cast<State>(&FlowAvatarSearch::StartSearch));
}

// Registers the listener and starts the search; the listener is removed again
// when the search cannot start.
inline int FlowAvatarSearch::BeginSearch() {
    SessionLock lock;
    g_14158d110->listeners7ca8.sub_1406b52f0(this);
    int is_started;
    if (sub_14061b6d0()) {
        is_started = g_14158d110->sub_140732a90(&m_param230);
    } else {
        is_started = g_14158d110->sub_140732a80();
    }
    if (!is_started) {
        g_14158d110->listeners7ca8.sub_1406b70c0(this);
        return 0;
    }
    return 1;
}

void FlowAvatarSearch::StartSearch() {
    if (!m_list228->vf07()) return;
    if (!BeginSearch()) {
        if (m_list228) {
            delete m_list228;
            m_list228 = nullptr;
        }
        SetState(static_cast<State>(&FlowAvatarSearch::OpenSetting));
        return;
    }
    SetState(static_cast<State>(&FlowAvatarSearch::UpdateList));
}

void FlowAvatarSearch::CloseRecord() {
    SetState(static_cast<State>(&FlowAvatarSearch::ResumeList));
}

void FlowAvatarSearch::UpdateSetting() {
    if (!m_setting220->IsSuspended()) return;
    if (m_setting220->GetMenuFlag2()) {
        SetState(static_cast<State>(&FlowAvatarSearch::OpenList));
    } else {
        SetState(static_cast<State>(&FlowAvatarSearch::Finish));
    }
}

void FlowAvatarSearch::OpenSetting() {
    if (m_setting220) {
        delete m_setting220;
        m_setting220 = nullptr;
    }
    if (!IsAvailable()) {
        SetState(static_cast<State>(&FlowAvatarSearch::Finish));
        return;
    }
    m_setting220 = new (nullptr, -1, nullptr) SearchSetting(SearchSetting::kModeAvatar);
    if (sub_14061b6d0()) {
        SetState(static_cast<State>(&FlowAvatarSearch::UpdateSetting));
    } else {
        m_setting220->Cancel();
        SetState(static_cast<State>(&FlowAvatarSearch::OpenList));
    }
}

void FlowAvatarSearch::Start() {
    SetState(static_cast<State>(&FlowAvatarSearch::OpenSetting));
}
}
}
}
