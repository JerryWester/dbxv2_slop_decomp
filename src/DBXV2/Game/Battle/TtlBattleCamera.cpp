#include "Game/Battle/TtlBattleCamera.h"

namespace XG { namespace Game { namespace Battle {
// Opaque external caller boundaries; no provider body or original API is recovered.
Eva::EmVector* sub_1400c8550(TtlCameraVectorProvider* provider, Eva::EmVector* out);
void sub_14009c630(TtlBattleCamera* self, Eva::EmVector* vector, float offset);
void sub_14009b350(TtlBattleCamera* self, float elapsed);

TtlBattleCamera::~TtlBattleCamera() {}

void TtlBattleCamera::vf01() {
    CameraBase::vf19();
    m_flags3c0 = 0;
    m_position3d0 = Eva::EmMathConst::vW;
    m_interest3e0 = Eva::EmMathConst::vW;
    m_axisMasks3f0 = 0;
    m_word3f8 = 0;
}

void TtlBattleCamera::vf02(float elapsed, unsigned __int64 word, unsigned int arg3) {
    Eva::EmVector queried;
    Eva::EmVector vector = m_provider3a0
        ? *sub_1400c8550(m_provider3a0, &queried)
        : m_fallback3b0;
    vector.y += m_height3ac;
    vector.w = 1.0f;
    if ((m_flags3c0 & 8) && (m_flags3c0 & 0x10)) {
        if (!(m_interestMask3f4 & 1)) vector.x = m_interest3e0.x;
        if (!(m_interestMask3f4 & 2)) vector.y = m_interest3e0.y;
        if (!(m_interestMask3f4 & 4)) vector.z = m_interest3e0.z;
        if (!(m_interestMask3f4 & 8)) vector.w = m_interest3e0.w;
    }
    // The setter takes a separate snapshot; its getter branch keeps the working vector.
    {
        const Eva::EmVector interest = (m_flags3c0 & 8) && !(m_flags3c0 & 0x10)
            ? m_camera008->GetInterest() : vector;
        m_camera008->SetInterest(interest);
    }
    sub_14009c630(this, &vector, m_offset3a8);
    if ((m_flags3c0 & 2) && (m_flags3c0 & 4)) {
        if (!(m_positionMask3f0 & 1)) vector.x = m_position3d0.x;
        if (!(m_positionMask3f0 & 2)) vector.y = m_position3d0.y;
        if (!(m_positionMask3f0 & 4)) vector.z = m_position3d0.z;
        if (!(m_positionMask3f0 & 8)) vector.w = m_position3d0.w;
    }
    {
        const Eva::EmVector position = (m_flags3c0 & 2) && !(m_flags3c0 & 4)
            ? m_camera008->GetPosition() : vector;
        m_camera008->SetPosition(position);
    }
    CameraBase::vf02(elapsed, word, arg3);
    if (!(m_flags3c0 & 1)) sub_14009b350(this, elapsed);
}
}}}
