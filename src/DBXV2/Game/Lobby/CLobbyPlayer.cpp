#include "Game/Lobby/CLobbyPlayer.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

struct LobbyPlayerPause {
    unsigned char m_pad00[0x3c];
    int m_unk3c;
};
extern LobbyPlayerPause* dat_1415886c8;  // no camera while +0x3c is set

int sub_14001f590();    // 0x14001f590 (folded: 0)
float sub_14004b940();  // 0x14004b940 (folded) the seconds since the last frame

CLobbyPlayer::CLobbyPlayer() : m_camerabe8(nullptr), m_unkbf0(0) {}

CameraLocal* CLobbyPlayer::GetCamera() {
    return m_camerabe8;
}

void CLobbyPlayer::sub_1404b0630() {
    if (m_camerabe8 != nullptr) {
        m_camerabe8->sub_1403b84f0(this);
    }
}

int CLobbyPlayer::sub_1404b08a0() {
    return (m_flags3c8 & 0x40000) != 0;
}

int CLobbyPlayer::sub_1404b08b0() {
    return sub_1404882f0()->sub_1403c2120();
}

int CLobbyPlayer::sub_1404b08d0() {
    return sub_1404882f0()->sub_1403c2140();
}

int CLobbyPlayer::sub_1404b08f0() {
    return sub_1404882f0()->sub_1403c2180();
}

int CLobbyPlayer::sub_1404b0910() {
    return sub_1404882f0()->sub_1403c21c0();
}

int CLobbyPlayer::sub_1404b0970() {
    return sub_1404882f0()->sub_1403c2200();
}

int CLobbyPlayer::sub_1404b0990() {
    return sub_1404882f0()->sub_1403c2240();
}

int CLobbyPlayer::sub_1404b09b0() {
    return sub_1404882f0()->sub_1403c2270();
}

int CLobbyPlayer::sub_1404b09d0() {
    return sub_1404882f0()->sub_1403c22a0();
}

int CLobbyPlayer::sub_1404b09f0() {
    return (m_flags3b4 & 0x80000) != 0;
}

int CLobbyPlayer::CanAct() {
    if ((m_flags3c8 & 0x1000) != 0 && IsAirborne() && (m_flags3b4 & LOBBY_CHARA_ON_RIDE) == 0) {
        return 0;
    }
    if (m_state_id720 == LOBBY_STATE_TELEPORT || m_state_id720 == LOBBY_STATE_SCRIPT) {
        return 0;
    }
    return 1;
}

int CLobbyPlayer::sub_1404b0a40() {
    return sub_1404882f0()->sub_1403c2370();
}

int CLobbyPlayer::sub_1404b0a60() {
    return sub_1404882f0()->sub_1403c23c0();
}

int CLobbyPlayer::CanActOnFoot() {
    if ((m_flags3c8 & 0x1000) != 0 && IsAirborne() && (m_flags3b4 & LOBBY_CHARA_ON_RIDE) == 0) {
        return 0;
    }
    if (m_state_id720 == LOBBY_STATE_TELEPORT || m_state_id720 == LOBBY_STATE_SCRIPT) {
        return 0;
    }
    if ((m_flags3b4 & LOBBY_CHARA_ON_RIDE) != 0) {
        return 0;
    }
    return 1;
}

void CLobbyPlayer::sub_1404b0ad0() {
    m_flags3c8 &= ~0x40000;
}

void CLobbyPlayer::StopInput() {
    if (m_state_id720 >= LOBBY_STATE_RIDE_START && m_state_id720 <= LOBBY_STATE_RIDE_CRASH) {
        sub_140487330(LOBBY_STATE_RIDE_END);
    }
    sub_14048c2c0(0);
}

void CLobbyPlayer::sub_1404b0b10() {
    if (m_camerabe8 != nullptr) {
        m_camerabe8->sub_1403b87b0();
    }
}

void CLobbyPlayer::CameraJob(Job::HandlePrefix* job) {
    if (sub_14001f590() != 0) return;
    if (dat_1415886c8 != nullptr && dat_1415886c8->m_unk3c != 0) return;
    CLobbyPlayer* player = static_cast<CLobbyPlayer*>(job->GetTarget());
    if (player == nullptr) return;
    float elapsed = sub_14004b940();
    if (player->m_camerabe8 == nullptr) return;
    player->m_camerabe8->sub_1403b8af0(elapsed, player->m_command628);
    CameraManager* manager = CameraManager::GetInstance();
    CameraLocal* camera = player->m_camerabe8;
    manager->sub_1403b96d0(camera->vf19(), camera->vf21(), 1);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
