#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/Command.h"

namespace XG {
namespace Game {
namespace Lobby {

extern const float dat_14109f2b0;  // 1.0, height above the ground

namespace {

const int ACTION_RISE = 0xd;
const int CUE_RISE_LOOP = 0x57;
const int CUE_RISE_END = 0x5b;
const float HEIGHT_RANGE = 0.25f;

inline float GetHeightAboveGround(ILobbyChara* chara) {
    Eva::EmVector position = chara->GetPosition();
    return position.y - chara->GetGroundHeight();
}

}  // namespace

void CharaShareStateRise::vf02() {
    LobbyCharaSound* sound = m_chara->m_unk5c0;
    if (sound != nullptr) {
        sound->sub_1404a1d70(0, CUE_RISE_LOOP, 500);
        sound->sub_1404a1870(0, CUE_RISE_END, 0);
    }
}

void CharaShareStateRise::vf01() {
    CharaStateShareBase::vf01();
    m_chara->sub_14048f820(0.0f);
    m_chara->sub_14048c4a0();
    m_started38 = 0;
    MarkRideMoving(m_chara);
}

float CharaShareStateRise::vf05() { return 0.125f; }

int CharaShareStateRise::vf03(float) {
    MarkRideMoving(m_chara);
    int next = checkInterrupt();
    if (next != 0) {
        return next;
    }
    if ((m_chara->m_flags3c8 & LOBBY_CHARA_NO_AIR) != 0 && m_chara->IsAirborne()) {
        return LOBBY_STATE_FREE_FALL;
    }
    if (CanFall() != 0) {
        return LOBBY_STATE_FALL;
    }
    if (m_chara->sub_140489080() != 0 || m_chara->m_follow608 != nullptr) {
        ILobbyChara* chara = m_chara;
        Command* command = chara->m_command628;
        float height = GetHeightAboveGround(chara);
        if (!(height >= dat_14109f2b0 - HEIGHT_RANGE && height < dat_14109f2b0 + HEIGHT_RANGE)) {
            if (command != nullptr && command->IsRiseHeld() == 0) {
                return CheckMovementOrIdle(0, 0);
            }
        }
        if (IsStickTiltedRun() != 0) {
            return LOBBY_STATE_RUN;
        }
        if (IsStickTiltedWalk() != 0) {
            return LOBBY_STATE_WALK;
        }
    }
    if (m_started38 == 0) {
        m_chara->PlayAction(ACTION_RISE, 0, 0);
        m_started38 = 1;
        if (m_chara->m_unk5c0 != nullptr) {
            m_chara->m_unk5c0->sub_1404a1870(0, CUE_RISE_LOOP, 2);
        }
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
