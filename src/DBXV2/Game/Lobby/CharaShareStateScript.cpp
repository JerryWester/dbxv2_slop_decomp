#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
namespace Lobby {

// A lobby object that is not identified; its getter is folded with other classes.
struct LobbyUnk588678 {
    int sub_1401fd680();  // 0x1401fd680
};
extern LobbyUnk588678* dat_141588678;

namespace {

enum ScriptAction {
    ACTION_BOOST_DASH_END = 0xc,
    // Waiting, as in CharaShareStateNone.
    ACTION_WAIT_START = 0x5a,
    ACTION_WAIT_MOTION = 0x5b,
    ACTION_WAIT_END = 0x5d,
    ACTION_AIR_WAIT_START = 0x5e,
    ACTION_AIR_WAIT_MOTION = 0x5f,
    ACTION_AIR_WAIT_END = 0x61
};

}  // namespace

void CharaShareStateScript::vf01() {
    CharaStateShareBase::vf01();
    m_unknown38 = 0;
    m_unknown3c = -1;
    m_chara->sub_14048f820(0.0f);
    m_chara->m_unk940 = vf05();
    m_chara->m_flags3b4 &= ~LOBBY_CHARA_OWN_VELOCITY;
    m_chara->SetVelocity(Eva::EmMathConst::vZero);
    m_chara->SetAccel(Eva::EmMathConst::vZero);
    if (m_chara->sub_1404890f0() == 0) {
        m_chara->m_flags3b4 |= LOBBY_CHARA_SCRIPT;
        m_chara->m_flags3c8 |= LOBBY_CHARA_TELEPORT;
    }
}

void CharaShareStateScript::vf02() {
    if (m_chara->sub_1404890f0() == 0) {
        m_chara->m_flags3b4 &= ~LOBBY_CHARA_SCRIPT;
        m_chara->m_flags3c8 &= ~LOBBY_CHARA_TELEPORT;
    }
    m_chara->sub_14048b260();
    m_chara->sub_14048bf00(0);
}

int CharaShareStateScript::vf03(float elapsed) {
    if ((GetAction()->m_id == ACTION_BOOST_DASH_END || sub_1404a5ba0(GetAction()->m_id) != 0) && GetAction()->sub_140491590() != 0) {
        m_chara->sub_1404871e0(1);
    }
    if (m_chara->m_unk39c == 0 && dat_141588678 != nullptr) {
        if (dat_141588678->sub_1401fd680() != 0) {
            int id = m_chara->m_action630.m_id;
            if (id >= ACTION_WAIT_START && id < ACTION_WAIT_END) {
                m_chara->PlayAction(ACTION_WAIT_END, 1, 0);
            } else if (id >= ACTION_AIR_WAIT_START && id < ACTION_AIR_WAIT_END) {
                m_chara->PlayAction(ACTION_AIR_WAIT_END, 1, 0);
            }
        } else {
            int id = m_chara->m_action630.m_id;
            if (id >= ACTION_WAIT_START && id <= ACTION_AIR_WAIT_END) {
                if (id == ACTION_WAIT_START || id == ACTION_AIR_WAIT_START) {
                    int motion = m_chara->m_random3e0.GetInt() & 1;
                    if (m_chara->m_action630.sub_140491590() != 0) {
                        if (m_chara->IsAirborne()) {
                            m_chara->PlayAction(motion + ACTION_AIR_WAIT_MOTION, 1, 0);
                        } else {
                            m_chara->PlayAction(motion + ACTION_WAIT_MOTION, 1, 0);
                        }
                    }
                }
            } else if (m_chara->IsAirborne()) {
                m_chara->PlayAction(ACTION_AIR_WAIT_START, 1, 0);
            } else {
                m_chara->PlayAction(ACTION_WAIT_START, 1, 0);
            }
        }
    }
    const Eva::EmVector& velocity = m_chara->sub_1404aaad0();
    Eva::EmVector v = velocity;
    if (v.x == 0.0f && v.y == 0.0f && v.z == 0.0f) {
        m_chara->SetVelocity(Eva::EmMathConst::vZero);
    } else {
        m_chara->SetVelocity(velocity);
    }
    m_chara->sub_1404aae80();
    return LOBBY_STATE_NONE;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
