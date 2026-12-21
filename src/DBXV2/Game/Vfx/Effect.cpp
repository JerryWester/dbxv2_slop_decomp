#include <cmath>
#include "XG/Heap.h"
#include "Game/Vfx/Effect.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Battle/FpfMath.h"
#include "Eva/EmCamera.h"

namespace XG {
namespace Game {
namespace Vfx {

static_assert(sizeof(Effect) == 0x190, "Effect size");

struct EffectPause1415681E0 {
    int IsStopped();  // sub_1403795a0
    int IsForcedVisible();  // ICF-shared ?GetPadIndex@CAccount@ao@XG@@UEBAHXZ (0x1400431a0)
};

struct EffectBattleSub27760 {
    int IsReady();  // sub_140880850
};

struct EffectBattle4A58 {
    unsigned char m_pad0[0x27760];
    EffectBattleSub27760 m_sub27760;  // +0x27760
};

struct EffectBattle1415681C0 {
    int Func156120(int value);  // caller-only battle pause query, 0x140156120
    int IsActive();   // sub_140156310
    int GetFlagC0();  // XG::Game::Network::CLeaderboard::vf04 (0x140156190)

    unsigned char m_pad0[0x4a58];
    EffectBattle4A58* m_obj4a58;            // +0x4a58
    unsigned char m_pad4a60[0x6f28 - 0x4a60];
    int m_mode6f28;                         // +0x6f28
};

struct EffectVfxManager141568368 {
    const Eva::EmCamera* GetCamera();  // sub_140963d40
};

// GUESS: the effect owner interface; slot 18 reports whether the owner is visible.
struct EffectOwner {
    virtual void v00();
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual int IsValid();  // [4] +0x20, existing owner caller ABI
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual EffectSfix32 GetMotionStep();  // [13] +0x68, hidden 4-byte result
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual int IsVisible();  // [18] +0x90
};

// Existing VFX caller view; borrowed lobby pointer, no provider layout.
struct GlobalLobby1415886C8 { int GetFlag20(); };
extern GlobalLobby1415886C8* dat_1415886c8;

extern EffectPause1415681E0* dat_1415681e0;
extern EffectBattle1415681C0* dat_1415681c0;
extern void* dat_141585208;
extern EffectVfxManager141568368* dat_141568368;

struct EffectBattleScale1415681C0 {
    int IsBattleScaleEnabled();  // sub_140156360
};

// Caller-only math boundaries; names are GUESS and provider bodies stay external.
Eva::EmQuat* EffectQuatMultiply(Eva::EmQuat* value, const Eva::EmQuat* other);  // 0x140098350
void EffectQuatToMatrix(Eva::EmMatrix* out, const Eva::EmQuat* value);  // 0x140096e50

// Builds a rotation quaternion from euler angles.
void EffectQuatFromEuler(Eva::EmQuat* out, float x, float y, float z);  // sub_140252400

// GUESS: resolves a bone of the owner by name into three indices; returns
// nonzero when the bone was found.
int FindOwnerBone(void* owner, const char* name, int* a, int* b, int* c);  // sub_140969b10

Effect::Effect()
    : m_owner(nullptr),
      m_speed(0x20000),
      m_flags(0),
      m_queue(nullptr),
      m_draw_queue(nullptr),
      m_callback(nullptr),
      m_id88(0),
      m_entry(nullptr),
      m_bone98(-1),
      m_bone9c(-1),
      m_boneA0(-1),
      m_flagsA4(0),
      m_unkA8(0.0f),
      m_unkAC(0),
      m_vecB0(Eva::EmMathConst::vW),
      m_rotC0(Eva::EmMathConst::qIdentity),
      m_scaleD0(Eva::EmMathConst::vOne),
      m_posE0(Eva::EmMathConst::vW),
      m_rotF0(Eva::EmMathConst::qIdentity),
      m_scale100(Eva::EmMathConst::vOne),
      m_pos110(Eva::EmMathConst::vW),
      m_rot120(Eva::EmMathConst::qIdentity),
      m_scale130(Eva::EmMathConst::vOne),
      m_flags150(0),
      m_flags152(0),
      m_unk154(-1),
      m_timer158(0),
      m_depth15c(0.0f),
      m_unk170(0),
      m_flags174(0),
      m_fade_timer(-1.0f),
      m_fade_duration(-1.0f),
      m_override() {
    m_bone_name.q[0] = 0;
    m_bone_name.q[1] = 0;
}

Effect::~Effect() {}

void Effect::InitFromDesc(const LightDesc* desc) {
    m_flags150 |= 1;
    m_id88 = desc->m_unk00;
    m_entry = desc->m_entry;
    m_owner = desc->m_unk10;
    const char* bone = desc->m_entry->m_bone_name_offset == 0
                           ? nullptr
                           : reinterpret_cast<const char*>(desc->m_entry) + desc->m_entry->m_bone_name_offset;
    if (desc->m_unk10 != nullptr && bone != nullptr) {
        if (FindOwnerBone(desc->m_unk10, bone, &m_bone98, &m_bone9c, &m_boneA0) != 0) {
            m_flags150 |= 0x20;
        }
        m_bone_name = *reinterpret_cast<const EffectBoneName*>(bone);
    }
    m_speed = 0;
    m_flagsA4 = desc->m_entry->m_flags20;
    m_flags = desc->m_entry->m_flags24;
    m_unkA8 = desc->m_unk18;
    m_unkAC = 0;
    m_vecB0 = desc->m_position;
    m_rotC0 = Eva::EmMathConst::qIdentity;
    m_scaleD0 = desc->m_vec50;
    m_pos110.Set(m_entry->m_scale28, m_entry->m_scale2c, m_entry->m_scale30, 0.0f);
    EffectQuatFromEuler(&m_rot120, desc->m_vec40.x, desc->m_vec40.y, desc->m_vec40.z);
    m_scale130 = Eva::EmMathConst::vOne;
    m_timer158 = desc->m_entry->m_timer << 16;
    m_vec140 = desc->m_vec30;
    m_vec140.w = 0.0f;
    unsigned short flags = desc->m_flags;
    m_flags152 = flags;
    m_unk154 = desc->m_unk68;
    if ((flags & 8) != 0) {
        m_flags150 |= 0x40;
    }
    m_callback = static_cast<EffectUpdateCallback*>(desc->m_unk70);
    UpdateChild1();
    UpdateChild2();
    UpdateMotion();
    UpdateTransform();
    EffectBattleScale1415681C0* battle = reinterpret_cast<EffectBattleScale1415681C0*>(dat_1415681c0);
    if (battle != nullptr && battle->IsBattleScaleEnabled() == 1) {
        vf26();
    }
    SetMotion(desc->m_entry->m_motion_id, EffectSfix32(0));
}

void Effect::vf04(void* owner, int id, int mode) {
    if (m_owner == owner && (id == -1 || m_id88 == id)) {
        int kind = 0;
        if (mode >= 0) {
            kind = mode;
        } else if (m_entry != nullptr) {
            kind = m_entry->m_release_mode;
        }
        switch (kind) {
        case 1:
            Release();
            m_owner = nullptr;
            break;
        case 2:
            vf25();
            m_owner = nullptr;
            break;
        default:
            if (kind != 0) {
                m_owner = nullptr;
            }
            break;
        }
    }
}

void Effect::vf09(int flags, short frames, int id) {
    if (id < 0 || m_id88 == id) {
        m_override.timer = frames << 16;
        m_override.flags = flags;
    }
}

void Effect::vf10() {
    if ((m_override.flags & 4) != 0) {
        m_override.flags = 0;
        m_override.timer = 0;
    }
}

EffectSfix32 Effect::GetLoopEnd() const {
    if (m_entry != nullptr) {
        return EffectSfix32(m_entry->m_loop_end << 16);
    }
    return EffectSfix32(0);
}

EffectSfix32 Effect::GetLoopStart() const {
    if (m_entry != nullptr) {
        return EffectSfix32(m_entry->m_loop_start << 16);
    }
    return EffectSfix32(0);
}

void Effect::vf08(int id) {
    if (id < 0 || m_id88 == id) {
        m_flags150 |= 4;
    }
}

void Effect::vf00() {
    m_id88 = -1;
    m_entry = nullptr;
    m_owner = nullptr;
    m_flagsA4 = 0;
    m_unkA8 = 0.0f;
    m_unkAC = 0;
    m_flags150 = 0;
    m_timer158 = 0;
    m_depth15c = 0.0f;
    m_unk170 = 0;
    m_override.flags = 0;
    m_override.timer = 0;
    m_speed = 0x20000;
    m_flags = 0;
    m_bone98 = -1;
    m_bone9c = -1;
    m_boneA0 = -1;
    m_fade_timer = -1.0f;
    m_fade_duration = -1.0f;
    m_bone_name.q[0] = 0;
    m_bone_name.q[1] = 0;
}

void Effect::vf25() {
    m_flagsA4 &= ~3u;
    m_flags &= ~1u;
}

int Effect::IsDoubleRate() const {
    if ((m_flags150 & 0x40) != 0 && Common::IsDoubleRateEnabled() != 0) {
        return 1;
    }
    return 0;
}

int Effect::IsPaused() const {
    return m_timer158 > 0;
}

void Effect::vf05(int id) {
    if (id < 0 || m_id88 == id) {
        m_flags150 &= ~8;
    }
}

void Effect::vf21(const Eva::EmMatrix& matrix, int flag) {
    m_matrix = matrix;
}

void Effect::vf20(void* a, void* b) {
    m_queue = static_cast<Job::QueuePrefix*>(a);
    m_draw_queue = static_cast<Job::QueuePrefix*>(b);
}

void Effect::vf07(int id) {
    if (id < 0 || m_id88 == id) {
        m_flags150 &= ~4;
    }
}

void Effect::vf06(int id) {
    if (id < 0 || m_id88 == id) {
        m_flags150 |= 8;
    }
}

void Effect::Update() {
    if (m_entry == nullptr || dat_1415681e0->IsStopped() != 0) {
        return;
    }
    EffectBattle1415681C0* battle = dat_1415681c0;
    if (battle != nullptr && battle->IsActive() != 0 && battle->GetFlagC0() == 0) {
        return;
    }
    if (dat_141585208 != nullptr && m_owner != nullptr) {
        if ((m_flags150 & 0x20) != 0 || m_bone98 >= 0) {
            FindOwnerBone(m_owner, m_bone_name.name, &m_bone98, &m_bone9c, &m_boneA0);
        }
    }
    UpdateFrame();
    if (m_timer158 > 0) {
        m_timer158 -= m_speed;
    }
    if (m_override.timer > 0) {
        m_override.timer -= m_speed;
    } else {
        m_override = EffectOverride();
    }
    if ((m_override.flags & 1) == 0 && (m_flagsA4 & 1) != 0) {
        UpdateChild1();
    }
    if ((m_override.flags & 2) == 0 && (m_flagsA4 & 2) != 0) {
        UpdateChild2();
    }
    UpdateMotion();
    UpdateTransform();
    vf21(m_matrix, (m_flagsA4 >> 2) & 1);
    vf26();
    m_flags150 &= ~1;
}

void Effect::vf26() {
    unsigned short flags = m_flags150;
    if ((flags & 8) != 0) {
        m_flags150 = flags | 2;
        return;
    }
    if ((flags & 4) != 0) {
        m_flags150 = flags | 2;
        return;
    }
    if (m_timer158 > 0) {
        m_flags150 = flags | 2;
        return;
    }
    if (m_owner != nullptr && static_cast<EffectOwner*>(m_owner)->IsVisible() == 0) {
        m_flags150 |= 2;
        return;
    }
    if (dat_1415681e0->IsForcedVisible() != 0) {
        m_flags150 &= ~2;
        return;
    }
    EffectBattle1415681C0* battle = dat_1415681c0;
    if (battle != nullptr) {
        EffectBattle4A58* obj = battle->m_obj4a58;
        if ((obj != nullptr && obj->m_sub27760.IsReady() == 0) ||
            ((m_flags152 & 1) == 0 && battle->m_mode6f28 != 0)) {
            m_flags150 |= 2;
            return;
        }
    }
    if (dat_141568368 != nullptr) {
        const Eva::EmCamera* camera = dat_141568368->GetCamera();
        if (camera != nullptr) {
            m_flags150 &= ~2;
            Eva::EmVector d;
            d.v = _mm_sub_ps(m_matrix.r[3], camera->GetPosition().v);
            float dist = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
            float near_dist = m_entry->m_fade_near;
            float far_dist = m_entry->m_fade_far;
            float alpha = 1.0f;
            if (!(near_dist >= far_dist)) {
                if ((m_flags & 0x10000) != 0) {
                    if (dist > far_dist) {
                        float a = far_dist + 20.0f - dist;
                        float b = a > 0.0f ? a : 0.0f;
                        alpha = b > 20.0f ? 0.0f : b * 0.05f;
                    } else if (dist >= near_dist + 2.0f) {
                        // Fully visible: alpha stays 1.
                    } else {
                        alpha = dist > near_dist ? (dist - near_dist) * 0.5f : 0.0f;
                    }
                } else {
                    float t = (dist - 1.0f) * 0.5f;
                    alpha = t < 1.0f ? t : 1.0f;
                }
                if (alpha > 0.0f) {
                    vf27(alpha);
                } else {
                    m_flags150 |= 2;
                }
            }
            if (m_fade_timer <= 0.0f || m_fade_duration <= 0.0f) {
                return;
            }
            m_fade_timer -= Common::GetFrameDelta();
            if (!(m_fade_timer > 0.0f)) {
                m_fade_timer = -1.0f;
                m_fade_duration = -1.0f;
                vf00();
                return;
            }
            vf27(m_fade_timer / m_fade_duration);
        }
    }
}

void Effect::UpdateTransform() {
    if ((m_flags150 & 0x10) != 0) {
        Eva::EmQuat rotation = m_rotC0;
        rotation = *EffectQuatMultiply(&rotation, &m_rot120);
        EffectQuatToMatrix(&m_matrix, &rotation);
        Eva::EmVector scale = m_scaleD0 * m_scale130;
        m_matrix.r[0] = _mm_mul_ps(_mm_set1_ps(scale.x), m_matrix.r[0]);
        m_matrix.r[1] = _mm_mul_ps(_mm_set1_ps(scale.y), m_matrix.r[1]);
        m_matrix.r[2] = _mm_mul_ps(_mm_set1_ps(scale.z), m_matrix.r[2]);
        m_flags150 &= ~0x10;
    }
    m_matrix.Row(3) = m_pos110 + m_vecB0;
    if (dat_141568368 == nullptr) return;
    const Eva::EmCamera* camera = dat_141568368->GetCamera();
    if (camera == nullptr) return;
    Eva::EmVector difference = camera->GetPosition() - m_matrix.Row(3);
    Eva::EmVector direction;
    direction.x = difference.x;
    direction.y = difference.y;
    direction.z = difference.z;
    direction.w = 0.0f;
    float length = std::sqrt((difference.y * difference.y + difference.x * difference.x) +
                             difference.z * difference.z);
    if (length != 0.0f) direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(1.0f / length));
    direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(m_entry->m_offset_scale));
    m_matrix.Row(3) = m_matrix.Row(3) + direction;
    const Eva::EmMatrix& view = camera->GetViewMatrix();
    Eva::EmMatrix matrix = m_matrix;
    Eva::EmMatrix transformed = *Battle::PostMultiplyMatrix(&matrix, &view);
    m_depth15c = transformed.m[3][2];
}

void Effect::UpdateFrame() {
    if ((m_flags150 & 1) != 0) {
        m_speed = 0;
        return;
    }
    float delta = Common::GetFrameDelta();
    if ((m_flagsA4 & 0x80) == 0) {
        EffectBattle1415681C0* battle = dat_1415681c0;
        if (battle != nullptr && battle->Func156120(0) != 0 && battle->m_mode6f28 == 0)
            delta = 0.0f;
    }
    if (dat_1415681e0->IsStopped() != 0) delta = 0.0f;
    if (dat_1415681c0 != nullptr && dat_1415681c0->IsActive() != 0) delta = 0.0f;
    if (dat_1415886c8 != nullptr && dat_1415886c8->GetFlag20() != 0) delta = 0.0f;
    float rate = ((m_flags150 & 0x40) != 0 && Common::IsDoubleRateEnabled() != 0)
                     ? 120.0f * 65536.0f : 60.0f * 65536.0f;
    m_speed = static_cast<int>(rate * delta);
    if ((m_flagsA4 & 0x10) != 0 && m_owner != nullptr) {
        if (static_cast<EffectOwner*>(m_owner)->IsValid() == 0) {
            if (m_entry->m_release_mode != 1) vf25();
            else Release();
            m_owner = nullptr;
            return;
        }
        m_speed = static_cast<EffectOwner*>(m_owner)->GetMotionStep().value;
        float step = static_cast<float>(static_cast<unsigned short>(m_speed)) * (1.0f / 65536.0f) +
                     static_cast<float>(m_speed >> 16);
        if (IsDoubleRate() != 0) step += step;
        m_speed = static_cast<int>((Common::GetFrameDeltaScale() * step) * 65536.0f);
    }
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
