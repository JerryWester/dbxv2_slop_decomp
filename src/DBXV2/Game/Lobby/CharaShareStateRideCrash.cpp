#include "XG/Heap.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Vfx/Manager.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {

enum RideCrashAction {
    ACTION_CRASH = 0x27,
    ACTION_CRASH_RIDE3 = 0x30
};

const int EFFECT_CRASH = 0x138;

inline Eva::EmVector Add(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(a.v, b.v));
    return r;
}

}  // namespace

void CharaShareStateRideCrash::vf01() {
    CharaStateShareBase::vf01();
    m_chara->PlayAction(SelectRideAction(m_chara, ACTION_CRASH, ACTION_CRASH_RIDE3), 0, 0);
    m_chara->sub_14048c4a0();
    m_unknown28->vf02(0.0f);
    m_unknown28->vf05(1.0f / Common::GetRenderFrameRate());
    m_chara->SetVelocity(Eva::EmMathConst::vZero);
    m_chara->SetAccel(Eva::EmMathConst::vZero);

    if (m_chara->m_ride610 != nullptr) {
        m_chara->GetRide()->sub_14049fd60(0);
        m_chara->GetRide()->Start();
        m_chara->GetRide()->StopEffects();

        Eva::EmVector position = m_chara->GetRide()->GetUnk50();
        const Eva::EmVector& ridePosition = position;
        if (m_chara->m_unk39c == 0) {
            position = ridePosition;
        } else {
            // The others get a point in front of them.
            Eva::EmVector base = m_chara->GetPosition();
            position = Add(base, Scale(1.0f, m_chara->m_forward930));
        }
        MobVfxParam param;
        param.m_effectId00 = EFFECT_CRASH;
        param.m_pos10 = position;
        param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(m_chara->m_vfxOwner5e0);
        Vfx::Manager::GetInstancePtr()->Play(&param, 0, 3, 0, -1, -1);
    }
    MarkRideMoving(m_chara);
}

int CharaShareStateRideCrash::vf03(float) {
    MarkRideMoving(m_chara);
    if (IsActionDone(GetAction(), SelectRideAction(m_chara, ACTION_CRASH, ACTION_CRASH_RIDE3))) {
        return LOBBY_STATE_RIDE_FW;
    }
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
