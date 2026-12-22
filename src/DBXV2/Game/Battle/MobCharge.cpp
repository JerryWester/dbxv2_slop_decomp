#include "Game/Battle/MobCharge.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/CharaAnimation.h"
#include <xmmintrin.h>

namespace XG {
namespace Game {
namespace Battle {

namespace {

const int kChargeEffect = 8;
const int kChargeEffectFrame = 6;  // frames into the charge

__forceinline float FixedToFloat(int value) {
    return static_cast<float>(static_cast<unsigned short>(value)) * (1.0f / 65536.0f) + static_cast<float>(value >> 16);
}
__forceinline int FixedDivide(int value, int by) {
    return static_cast<int>((static_cast<__int64>(value) << 16) / by);
}
__forceinline Eva::EmVector TransformPoint(const Eva::EmVector& pos, const Eva::EmMatrix& matrix) {
    const __m128* rows = matrix.r;
    Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(pos.x), rows[0]), _mm_mul_ps(_mm_set1_ps(pos.y), rows[1])),
                                  _mm_mul_ps(_mm_set1_ps(pos.z), rows[2])), rows[3]);
    return out;
}
__forceinline MobAction* ActionOf(Mob* mob) { return reinterpret_cast<MobAction*>(&mob->GetSub11d0()); }
__forceinline Common::CharaAnimation* AnimationOf(MobBody* body) {
    return reinterpret_cast<Common::CharaAnimation*>(body->vf104(-1));
}

}  // namespace

// 0x140105760
MobCancelCharge::MobCancelCharge(Mob* mob) : MobCharge(mob, 0) {
}

// 0x1401057a0
MobCharge::MobCharge(Mob* mob) : m_mob08(mob) {
    Clear();
}

// 0x140105820
void MobCharge::Reset() {
    Clear();
}

// 0x140105840: also ends outside of its frames, even if it never started.
void MobCancelCharge::Update(int ticks) {
    Command* command = m_mob08->GetCommand();
    if (command == nullptr) {
        return;
    }
    if (static_cast<unsigned int>(m_start18) >= static_cast<unsigned int>(m_end1c) || m_length20 == 0) {
        return;
    }
    int done = 0;
    int holds = command->vf32((m_flags10 & kAutomatic) == 0, m_start18, m_end1c, &done);
    if (holds != 0) {
        if (!HasFlag(kActive)) {
            Start();
        } else {
            if (Step(ticks) != 0) {
                done = 1;
            }
            if (done != 0) {
                holds = 0;
            }
        }
        m_flags10 |= kActive;
    }
    if (m_mob08->IsLocal() && holds == 0) {
        unsigned int frame = m_mob08->GetSub11d0().m_value0d0;
        int isInside = frame >= static_cast<unsigned int>(m_start18) && frame <= static_cast<unsigned int>(m_end1c);
        if ((m_flags10 & kActive) != 0 || isInside) {
            Finish(done);
        }
    }
    m_mob08->m_sendFlags27c0 |= 0x80;
}

// 0x140105950
void MobCharge::Update(int ticks) {
    Command* command = m_mob08->GetCommand();
    if (command == nullptr) {
        return;
    }
    if (static_cast<unsigned int>(m_start18) >= static_cast<unsigned int>(m_end1c) || m_length20 == 0) {
        return;
    }
    int done = 0;
    int holds = command->vf32((m_flags10 & kAutomatic) == 0, m_start18, m_end1c, &done);
    if (holds != 0) {
        if (!HasFlag(kActive)) {
            Start();
        } else {
            if (Step(ticks) != 0) {
                done = 1;
            }
            if (done != 0) {
                holds = 0;
            }
        }
        m_flags10 |= kActive;
    }
    if (m_mob08->IsLocal() && holds == 0 && (m_flags10 & kActive) != 0) {
        Finish(done);
    }
    m_mob08->m_sendFlags27c0 |= 0x80;
}

// 0x140105a40
int MobCharge::Step(int ticks) {
    m_time24 += ticks;
    m_share28 = FixedToFloat(FixedDivide(m_time24, m_length20));
    if (m_isEffectDue30 != 0 && m_mob08->GetSkillType() < 0 &&
        reinterpret_cast<const unsigned short*>(&m_time24)[1] >= kChargeEffectFrame) {
        int bone = m_bone2c;
        MobVfxSystem* vfx = g_mob_vfx_system;
        MobVfxParam param;
        param.m_effectId00 = kChargeEffect;
        param.m_owner08 = m_mob08->GetVfxOwner();
        if (bone >= 0) {
            Eva::EmMatrix matrix;
            m_mob08->GetBody()->vf72(matrix, bone);
            param.m_pos10 = TransformPoint(param.m_pos10, matrix);
        }
        vfx->Play(&param, 0, 0, 0, -1, -1);
        m_isEffectDue30 = 0;
    }
    return static_cast<unsigned int>(m_time24) >= static_cast<unsigned int>(m_length20);
}

// 0x140105bf0
void MobCancelCharge::Finish(int completed) {
    float rate = 1.0f;
    MobAction* action = ActionOf(m_mob08);
    int now = action->m_frameD0;
    MobBody* body = m_mob08->GetBody();
    int frame = action->GetFrameAfter(0x20000, now, &rate);
    body->vf83(rate);
    if (m_mob08->IsLocal()) {
        Common::CharaAnimation* animation = AnimationOf(body);
        if (animation != nullptr) {
            animation->SetFrame(FixedToFloat(frame));
            body->vf01(0.0f, 0);
        }
        ActionOf(m_mob08)->AdvanceFrame(0.0f);
    }
    m_flags10 &= ~kActive;
    if (completed != 0) {
        m_share28 = 1.0f;
    }
    short next = m_mob08->GetCommand()->m_bufferedResultEA0.m_resolvedEntry20.m_chargedBacId22;
    if (next > 0) {
        --next;
        int steps = next - m_mob08->GetSub11d0().m_bacId0b8;
        if (steps != 0 && m_mob08->GetCommand() != nullptr) {
            m_mob08->GetCommand()->SetForcedCommand(static_cast<int>(static_cast<float>(steps) * m_share28));
        }
    }
}

// 0x140105d30
void MobCharge::Finish(int completed) {
    float rate = 1.0f;
    MobAction* action = ActionOf(m_mob08);
    int now = action->m_frameD0;
    MobBody* body = m_mob08->GetBody();
    int frame = action->GetFrameAfter(0x20000, now, &rate);
    int end = ActionOf(m_mob08)->ComputeLocalAnimFrame(m_end1c);
    body->vf83(rate);
    if (m_mob08->IsLocal()) {
        Common::CharaAnimation* animation = AnimationOf(body);
        if (animation != nullptr) {
            animation->SetFrame(FixedToFloat(end) < FixedToFloat(frame) ? FixedToFloat(end) : FixedToFloat(frame));
            body->vf01(0.0f, 0);
        }
        ActionOf(m_mob08)->AdvanceFrame(0.0f);
    }
    m_flags10 &= ~kActive;
    if (completed != 0) {
        m_share28 = 1.0f;
    }
    short last = m_mob08->GetCommand()->m_bufferedResultEA0.m_resolvedEntry20.m_chargedBacId22;
    if (last > 0) {
        int bacId = m_mob08->GetSub11d0().m_bacId0b8;
        int steps = last - bacId;
        if (steps != 0) {
            steps = static_cast<int>(static_cast<float>(steps) * m_share28);
            if (steps != 0) {
                m_mob08->ReplaceAction(bacId + steps);
            }
        }
    }
}

// 0x140105eb0: back to the first frame, so slow that the frames last for the whole charge.
void MobCharge::Start() {
    MobBody* body = m_mob08->GetBody();
    m_time24 = 0;
    m_share28 = 0.0f;
    int rate = FixedDivide(m_end1c - m_start18, m_length20);
    Common::CharaAnimation* animation = AnimationOf(body);
    if (animation != nullptr) {
        animation->SetFrame(FixedToFloat(ActionOf(m_mob08)->ComputeLocalAnimFrame(m_start18)));
        if (!HasFlag(kAutomatic)) {
            body->vf83(FixedToFloat(rate) / ActionOf(m_mob08)->m_curAnimD8->m_speed18);
        }
    }
    if (m_mob08->IsLocal()) {
        body->vf01(0.0f, 0);
    }
    m_isEffectDue30 = 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
