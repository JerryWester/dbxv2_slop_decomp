#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
namespace Lobby {

extern const float dat_14109dbc8;  // 0.5, height above the ground

namespace {

// These emotions have no action that ends them.
enum EmotionAction {
    ACTION_NO_END_FIRST = 0x19a,
    ACTION_NO_END_LAST = 0x19d
};

}  // namespace

void CharaShareStateEmotion::vf01() {
    CharaStateShareBase::vf01();
    m_unknown38 = 0;
    m_unknown3c = -1;
    m_action40 = m_chara->m_action630.m_id;
    m_endAction44 = m_action40 + 1;
}

int CharaShareStateEmotion::vf03(float elapsed) {
    if (IsAction(GetAction(), m_action40)) {
        if (m_chara->IsTalking() != 0 && m_chara->sub_140488f80(dat_14109dbc8) != 0) {
            return LOBBY_STATE_FW;
        }
        int next = CheckMovementTransition(0, 0);
        if (GetAction()->sub_140491630(m_endAction44) != 0 && !(m_action40 >= ACTION_NO_END_FIRST && m_action40 <= ACTION_NO_END_LAST)) {
            if (next != 0 || GetAction()->sub_140491590() != 0) {
                m_chara->PlayAction(m_endAction44, 0, 0);
            }
        } else if (GetAction()->sub_140491590() != 0) {
            return LOBBY_STATE_FW;
        }
    } else if (IsAction(GetAction(), m_endAction44) && GetAction()->sub_140491590() != 0) {
        return LOBBY_STATE_FW;
    }
    return LOBBY_STATE_NONE;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
