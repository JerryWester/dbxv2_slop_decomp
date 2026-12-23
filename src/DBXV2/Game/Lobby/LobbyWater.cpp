// What the water does around a lobby character.
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/Chara.h"
#include "Game/Lobby/ILobbyChara.h"
#include "Game/Vfx/Manager.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {

enum {
    EFFECT_RING = 900,
    EFFECT_RING_MOVING = 905
};

inline float Abs(float value) {
    *reinterpret_cast<int*>(&value) &= 0x7fffffff;
    return value;
}

inline float Dot3(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// The parts of a copy.
inline float PartX(Eva::EmVector v) { return v.x; }
inline float PartZ(Eva::EmVector v) { return v.z; }

// The position without a homogeneous coordinate.
inline Eva::EmVector TransformPoint(const Eva::EmVector& point, const Eva::EmMatrix& matrix) {
    const __m128 v = point.v;
    Eva::EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.m128_f32[0]), matrix.Row(0).v),
                                                _mm_mul_ps(_mm_set1_ps(v.m128_f32[1]), matrix.Row(1).v)),
                                     _mm_mul_ps(_mm_set1_ps(v.m128_f32[2]), matrix.Row(2).v)),
                          matrix.Row(3).v);
    return result;
}

}  // namespace

int LobbyWater::s_interval08 = 20 << 16;
int LobbyWater::s_interval0c = 20 << 16;
int LobbyWater::s_interval10 = 2 << 16;

float LobbyWater::sub_1404a6160() {
    return m_height;
}

int LobbyWater::sub_1404a6170(int arg) {
    return (m_flags & arg) != 0;
}

void LobbyWater::SetHeight(float height) {
    m_height = height;
}

void LobbyCharaUnk988::Update(ILobbyChara* chara, const Common::Fixed16& step) {
    if (!chara || !m_active) return;
    m_count += step.m_raw;
    if (m_count > (m_interval << 16)) {
        m_count = 0;
        Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
        chara->m_unk5a8->vf72(matrix, 2);

        MobVfxParam param;
        param.m_pos10 = TransformPoint(Eva::EmMathConst::vW, matrix);
        param.m_effectId00 = m_effect;
        param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(chara->m_vfxOwner5c8);
        Vfx::Manager::GetInstancePtr()->Play(&param, 1, -1, 0, -1, -1);
    }
}

void LobbyWater::Update(ILobbyChara* chara, const Common::Fixed16& step) {
    const float surface = m_height;
    if (chara->m_position7f0.y <= surface && (m_flags & IN_WATER) == 0) m_flags |= IN_WATER;
    if (chara->m_position7f0.y > surface && (m_flags & IN_WATER) != 0) m_flags &= ~IN_WATER;

    if (m_count08 < s_interval08) m_count08 += step.m_raw;
    if (m_count0c < s_interval0c) m_count0c += step.m_raw;
    if (m_count10 < s_interval10) m_count10 += step.m_raw;

    if ((m_flags & IN_WATER) == 0) {
        if (chara->IsInWater()) {
            if (Abs(chara->GetPosition().y - chara->GetWaterHeight()) < 0.5f) PlayRing(chara);
        }
    } else if ((m_flags & TOP_BELOW) == 0) {
        PlayRing(chara);
    }

    if ((m_flags & IN_WATER) != 0) {
        float lean = Abs(Dot3(Eva::EmMathConst::vY, chara->GetForward()));
        float height = chara->GetPosition().y;
        float center = lean * chara->sub_140487df0().y;
        if (height > chara->GetWaterHeight() && height < center) m_flags &= ~IN_WATER;

        const float margin = 0.25f;
        float middle = chara->sub_140487df0().y;
        float radius = chara->sub_140487dd0() - margin;
        float top = radius + middle;
        float bottom = middle - radius;
        float above = m_height + margin;
        float below = m_height - margin;
        if (middle > above) {
            m_flags &= ~CENTER_BELOW;
        } else if (middle < below) {
            m_flags |= CENTER_BELOW;
        }
        if (top > above) {
            m_flags &= ~TOP_BELOW;
        } else if (top < below) {
            m_flags |= TOP_BELOW;
        }
        if (bottom > above) {
            m_flags &= ~BOTTOM_BELOW;
        } else if (bottom < below) {
            m_flags |= BOTTOM_BELOW;
        }
    } else {
        m_flags &= ~(TOP_BELOW | BOTTOM_BELOW | CENTER_BELOW);
    }
}

void LobbyWater::PlayRing(ILobbyChara* chara) {
    int effect = EFFECT_RING;
    const Eva::EmVector& velocity = chara->GetVelocity();
    const float x = velocity.x, y = velocity.y, z = velocity.z;
    if (y * y + x * x + z * z > 0.1f * 0.1f) {
        effect = EFFECT_RING_MOVING;
        if (m_count10 < s_interval10) return;
    } else {
        if (m_count0c < s_interval0c) return;
    }
    m_count0c = 0;
    m_count10 = 0;

    MobVfxParam param;
    param.m_effectId00 = effect;
    param.m_pos10 = Eva::EmVector(PartX(chara->m_position7f0), chara->m_water974.m_height,
                                  PartZ(chara->m_position7f0), 1.0f);
    Vfx::Manager::GetInstancePtr()->Play(&param, 1, -1, 0, -1, -1);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
