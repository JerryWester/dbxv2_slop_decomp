#include "Game/Lobby/LobbyTVManager.h"

#include "Game/Menu/TvHud.h"

#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Job/Functor.h"

namespace XG {
namespace Job {
inline void Helper::Remove(HandlePrefix* handle) {
    handle->Detach();
    m_jobs.remove(handle);
}
}  // namespace Job

namespace Game {
namespace ContontoTV {
// Only what the lobby uses.
class MainSystem {
public:
    void sub_1402c83d0(int value);  // 0x1402c83d0 (folded) sets the word at +0x70
};
}  // namespace ContontoTV
extern ContontoTV::MainSystem* g_1415681e8;

namespace Lobby {

// The box in front of the television, from its place in the map.
static const Eva::EmVector kBoxSize(90.5f, 48.0f, 135.0f, 0.0f);
static const Eva::EmVector kBoxOffset(5.0f, -9.0f, -67.55f, 0.0f);
static const Eva::EmVector kBoxMargin(1.0f, 1.0f, 1.0f, 0.0f);

LobbyTVManager::LobbyTVManager() : m_hud60(nullptr), m_unk68(0), m_unk6c(0), m_unk70(0), m_jobs78() {
    m_jobs78[0] = RegisterJobImpl(
        reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x13)), this,
        &LobbyTVManager::UpdateJob, this);
    SetProc(&LobbyTVManager::ProcPrepare);
}

inline LobbyTVManager::~LobbyTVManager() { Release(); }

void LobbyTVManager::Draw(Eva::EmDrawContext* context) {
    if (m_hud60 != nullptr) {
        m_hud60->vf11(context);
    }
}

void LobbyTVManager::Release() {
    for (int i = 0; i < 1; ++i) {
        if (m_jobs78[i] != nullptr) {
            Remove(m_jobs78[i]);
            m_jobs78[i] = nullptr;
        }
    }
    if (m_hud60 != nullptr) {
        delete m_hud60;
        m_hud60 = nullptr;
    }
}

int LobbyTVManager::sub_140446d50() const {
    return m_unk6c && m_hud60->GetShownMode() == 1;
}

void LobbyTVManager::sub_140446d70(int value) {
    if (g_1415681e8 != nullptr) {
        g_1415681e8->sub_1402c83d0(value);
    }
}

void LobbyTVManager::UpdateJob(Job::HandlePrefix*) {
    sub_1404115d0();
    const float elapsed = Common::GetFrameDelta();
    if (m_hud60 != nullptr) {
        m_hud60->vf09(elapsed);
    }
}

void LobbyTVManager::ProcPrepare() {
    if (GetCount() == 0) {
        m_hud60 = XG_NEW Menu::TvHud();
    }
    if (!m_hud60->IsReady()) {
        return;
    }
    CMapAdaptor* map = CMapAdaptor::GetInstance();
    if (map->sub_1403b2c30() == nullptr || map->sub_1403b2b70() != 1) {
        return;
    }
    if (!map->GetPlace(map->sub_1403b2b70(), "POINT_ZOOM", &m_place80, &m_angle90, 1)) {
        return;
    }
    m_positionA0.v = Eva::EmVector(m_place80.x, m_place80.y, m_place80.z, 0.0f).v;
    m_boxB0.m_min.v = (m_positionA0 + kBoxOffset).v;
    m_boxB0.m_max.v = (m_positionA0 + kBoxSize + kBoxOffset).v;
    m_outerBoxD0.m_min.v = (m_positionA0 + kBoxOffset - kBoxMargin).v;
    m_outerBoxD0.m_max.v = (m_positionA0 + kBoxSize + kBoxOffset + kBoxMargin).v;
    SetProc(&LobbyTVManager::sub_140447160);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
