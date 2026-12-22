#include "XG/Heap.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/CharaShareStates.h"
#include "Game/Lobby/CharaStateUtil.h"

namespace XG {
namespace Game {
namespace Lobby {

// What an effect is started with; the same block as in the battle states.
struct RideCrashVfxParam {
    RideCrashVfxParam() {
        m_effectId00 = 0;
        m_owner08 = nullptr;
        m_pos10 = Eva::EmMathConst::vW;
        m_dir20 = Eva::EmMathConst::vY;
        m_rot30 = Eva::EmMathConst::vW;
        m_scale40 = Eva::EmMathConst::vOne;
        m_value54 = 0.0f;
        m_value50 = 0;
        m_value58 = 0;
        m_value5c = 0;
        m_value60 = 0;
        m_value64 = -1;
        m_value68 = 0;
        Eva::EmVector zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        zero.w = 0.0f;
        m_value70 = zero;
    }

    int m_effectId00;
    int m_pad04;
    void* m_owner08;
    Eva::EmVector m_pos10;
    Eva::EmVector m_dir20;
    Eva::EmVector m_rot30;
    Eva::EmVector m_scale40;
    int m_value50;
    float m_value54;
    unsigned short m_value58;
    unsigned short m_pad5a;
    int m_value5c;
    int m_value60;
    int m_value64;
    int m_value68;
    int m_pad6c;
    Eva::EmVector m_value70;
};
static_assert(sizeof(RideCrashVfxParam) == 0x80, "RideCrashVfxParam size");

struct RideCrashVfxManager {
    void Play(const RideCrashVfxParam* param, int arg3, int arg4, int stop, int arg6, int arg7);  // 0x140965080
};
extern RideCrashVfxManager* dat_141568368;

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
        RideCrashVfxParam param;
        param.m_effectId00 = EFFECT_CRASH;
        param.m_pos10 = position;
        param.m_owner08 = m_chara->m_vfxOwner5e0;
        dat_141568368->Play(&param, 0, 3, 0, -1, -1);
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
