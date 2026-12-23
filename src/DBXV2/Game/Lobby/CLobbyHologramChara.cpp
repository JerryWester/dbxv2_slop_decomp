#include "Game/Lobby/CLobbyHologramChara.h"

#include "Game/Common/Chara.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "Job/Functor.h"

namespace XG {
namespace Job {

// 0x1404a7110. In the game a pointer to a member of this class has 16 bytes,
// because Job::Helper is a second base (+0x360); ILobbyChara.h does not show
// that base yet, so here the pointer has 8 bytes and the body differs.
template HandlePrefix* Helper::RegisterJob<Game::Lobby::CLobbyHologramChara>(
    QueuePrefix* queue, Game::Lobby::CLobbyHologramChara* receiver,
    void (Game::Lobby::CLobbyHologramChara::*callback)(HandlePrefix*), void* owner);

}  // namespace Job

namespace Game {
namespace Lobby {

// The motions a hologram can stand in.
extern const int dat_1410a0a50[3];

CLobbyHologramChara::CLobbyHologramChara()
    : m_flagsbe0(0), m_scalebe4(1.0f), m_unkbe8(1.0f), m_unkbec() {}

void CLobbyHologramChara::vf35(Eva::EmDrawContext* context) {
    Common::IChara* model = m_unk5a8;
    if (model != nullptr && vf34(1) != 0) {
        model->vf09(context);
    }
}

void CLobbyHologramChara::vf20() {
    sub_14048f1f0();
    if (m_unk5a8 != nullptr) {
        int index = static_cast<int>(m_random3e0.GetInt() % (sizeof(dat_1410a0a50) / sizeof(dat_1410a0a50[0])));
        int motion = dat_1410a0a50[index];
        if ((m_flagsbe0 & 8) != 0) motion = 500;
        PlayAction(motion, 1, 0);
        m_action630.sub_1404914e0();
        sub_140487330(LOBBY_STATE_SCRIPT);
    }
    m_unkbe8 = 1.0f;
    LobbyCharaBounds* bounds = sub_1404aaa80();
    float scale = m_scalebe4;
    bounds->m_center = Eva::EmMathConst::vW;
    bounds->m_center.y += *sub_1404aaa70() * 0.5f * scale;
    bounds->m_center.w = *sub_140458c50() * scale;
    bounds->m_min = bounds->m_center;
    bounds->m_min.x -= *sub_140458c50() * scale;
    bounds->m_min.y -= *sub_1404aaa70() * 0.5f * scale;
    bounds->m_min.z -= *sub_140458c50() * scale;
    bounds->m_max = bounds->m_center;
    bounds->m_max.x += *sub_140458c50() * scale;
    bounds->m_max.y += *sub_1404aaa70() * 0.5f * scale;
    bounds->m_max.z += *sub_140458c50() * scale;
    m_flagsbe0 &= ~0x15u;
}

void CLobbyHologramChara::sub_1404a79a0() {
    if (m_unk5a8 != nullptr) {
        m_unk5a8->vf01(0.0f, 0);
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
