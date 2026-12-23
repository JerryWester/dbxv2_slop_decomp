#include <cmath>
#include "XG/Heap.h"
#include "Game/Vfx/Effect.h"
#include "Game/Vfx/IVfxOwner.h"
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

// 0x140096fa0, the turn from one direction to another
void EffectQuatFromTwoVectors(Eva::EmQuat* out, const Eva::EmVector* from, const Eva::EmVector* to);
void EffectNormalize(Eva::EmVector* v);                                      // 0x140077b10
void EffectInvertMatrix(Eva::EmMatrix* out, const Eva::EmMatrix* matrix);    // 0x140096320
void EffectRotateVector(Eva::EmVector* v, const Eva::EmQuat* rotation);      // 0x140420cf0

void PlaceBeforeCamera(Eva::EmVector* position);  // 0x140969d90, GUESS: name
// 0x140969e70, GUESS: name; the place of one bone, or of the middle of two.
void GetOwnerBonePosition(Eva::EmVector* position, void* owner, int bone, int bone_a, int bone_b, int between);

// What a ray meets; see Battle/PhysChar.
struct EffectRayBody {
    EffectRayBody() : m_unk18(nullptr) { Reset(); }
    void Reset() {
        m_body00 = 0xffffff;
        m_unk04 = 0xffff;
        m_unk08 = 0xffffffff;
        m_surface0c = 0;
        m_unk18 = nullptr;
        m_unk10 = -1;
    }

    unsigned int m_body00;
    unsigned short m_unk04;
    unsigned int m_unk08;
    int m_surface0c;
    int m_unk10;
    void* m_unk18;
};
struct EffectRayHit {
    EffectRayHit() : m_unk68(nullptr) { Reset(); }
    void Reset() {
        m_pos00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
        m_bodies28[0].Reset();
        m_bodies28[1].Reset();
    }

    Eva::EmVector m_pos00;
    Eva::EmVector m_normal10;
    float m_fraction20;
    EffectRayBody m_bodies28[2];
    void* m_unk68;
};
int EffectCastRay(const Eva::EmVector* from, const Eva::EmVector* to, int layers, Eva::EmVector* position,
                  Eva::EmVector* normal, EffectRayHit* hit);  // 0x1401441f0

namespace {

// Where the effect sits (SpawnEntry::m_attach_type).
enum { kAttachBone = 2, kAttachCamera = 3 };

// Which way it looks (SpawnEntry::m_pad04).
enum { kTurnDirection = 1, kTurnBone = 2, kTurnCamera = 3, kTurnMovement = 4 };

// SpawnEntry::m_flags20, copied to Effect::m_flagsA4.
enum { kFollowPosition = 1, kFollowRotation = 2, kOnGround = 8, kUseOffset = 0x20 };

// SpawnEntry::m_flags24, copied to Effect::m_flags.
enum {
    kOwnerRotation = 0x400000,
    kOwnerScalesBone = 0x8000000,
    kOwnerScale = 0x10000000,
    kBoneScale = 0x20000000,
    kLowerByBone = 0x40000000,
    // the sign bit: turn the effect upright in the owner's frame
};

inline Eva::EmVector Rotate(const Eva::EmMatrix& m, const Eva::EmVector& v) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}
inline Eva::EmVector Transform(const Eva::EmMatrix& m, const Eva::EmVector& v) {
    Eva::EmVector r;
    r.v = _mm_add_ps(Rotate(m, v).v, m.r[3]);
    return r;
}
inline Eva::EmVector Times(const Eva::EmVector& v, float f) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(f), v.v);
    return r;
}
inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float Abs(float value) {
    int bits = *reinterpret_cast<int*>(&value) & 0x7fffffff;
    return *reinterpret_cast<float*>(&bits);
}
inline bool IsSame(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}
inline Eva::EmQuat Multiply(Eva::EmQuat a, const Eva::EmQuat& b) { return *EffectQuatMultiply(&a, &b); }

}  // namespace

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
      m_ground_height(0.0f),
      m_ground_moved(0),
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
    m_ground_height = desc->m_unk18;
    m_ground_moved = 0.0f;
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
    m_ground_height = 0.0f;
    m_ground_moved = 0.0f;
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

// The offset from the place that the effect follows, and the owner's scale.
void Effect::UpdateMotion() {
    if ((m_flagsA4 & kUseOffset) && ((m_flags150 & 1) || (m_flagsA4 & kFollowPosition))) {
        m_pos110.Set(m_entry->m_scale28, m_entry->m_scale2c, m_entry->m_scale30, 0.0f);
        switch (m_entry->m_attach_type) {
        case kAttachBone:
            if (m_owner && static_cast<IVfxOwner*>(m_owner)->vf04()) {
                Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
                if (m_bone98 < 0) {
                    static_cast<IVfxOwner*>(m_owner)->GetMatrix(matrix);
                } else {
                    static_cast<IVfxOwner*>(m_owner)->vf02(&matrix, m_bone98);
                }
                m_pos110 = Rotate(matrix, m_pos110);
            }
            break;
        case kAttachCamera:
            if (dat_141568368) {
                const Eva::EmCamera* camera = dat_141568368->GetCamera();
                if (camera) {
                    Eva::EmMatrix matrix = camera->GetViewMatrix();
                    EffectInvertMatrix(&matrix, &matrix);
                    m_pos110 = Rotate(matrix, m_pos110);
                }
            }
            break;
        default:
            EffectRotateVector(&m_pos110, &m_rotC0);
            break;
        }
        if ((m_flags & kOwnerScalesBone) && m_owner && static_cast<IVfxOwner*>(m_owner)->vf04()) {
            Eva::EmVector local;
            static_cast<IVfxOwner*>(m_owner)->GetNodeLocalPosition(local, m_bone98);
            Eva::EmVector scale;
            static_cast<IVfxOwner*>(m_owner)->vf15(scale);
            Eva::EmMatrix matrix;
            if (m_bone98 < 0) {
                if (m_flags150 & 0x20) {
                    // A bug of the game: it fills these two and then turns by
                    // the matrix, which nothing has set on this path. The calls
                    // at 0x140962817 and 0x14096283e write a (rsp+0x30) and b
                    // (rbp-0x40); 0x140962892 to 0x1409628ac read the matrix
                    // (rbp-0x80).
                    Eva::EmMatrix a = Eva::EmMathConst::mIdentity;
                    Eva::EmMatrix b = Eva::EmMathConst::mIdentity;
                    static_cast<IVfxOwner*>(m_owner)->vf02(&a, m_bone9c);
                    static_cast<IVfxOwner*>(m_owner)->vf02(&b, m_boneA0);
                } else {
                    static_cast<IVfxOwner*>(m_owner)->GetMatrix(matrix);
                }
            } else {
                static_cast<IVfxOwner*>(m_owner)->vf02(&matrix, m_bone98);
            }
            local = local * Eva::EmVector(scale.x - 1.0f, scale.y - 1.0f, scale.z - 1.0f, 0.0f);
            local = Rotate(matrix, local);
            local.w = 0.0f;
            m_pos110 = m_pos110 + local;
        }
        if ((m_flags & kLowerByBone) && (m_flagsA4 & kFollowPosition)) {
            if (m_entry->m_attach_type == kAttachBone && m_owner) {
                if (!static_cast<IVfxOwner*>(m_owner)->vf04()) {
                    // The owner is gone.
                    if (m_entry->m_release_mode != 1) {
                        vf25();
                        m_owner = nullptr;
                    } else {
                        Release();
                        m_owner = nullptr;
                    }
                    return;
                }
                Eva::EmMatrix matrix;
                static_cast<IVfxOwner*>(m_owner)->vf02(&matrix, m_bone98);
                Eva::EmVector local;
                Eva::EmVector down(-matrix.m[1][0], -matrix.m[1][1], -matrix.m[1][2], 0.0f);
                static_cast<IVfxOwner*>(m_owner)->GetNodeLocalPosition(local, m_bone98);
                m_pos110 = m_pos110 + Times(down, local.y);
            }
            m_flags150 |= 0x10;
        }
    }
    if (m_flags & kOwnerScale) {
        if (m_owner) {
            if (!static_cast<IVfxOwner*>(m_owner)->vf04()) {
                // The owner is gone.
                if (m_entry->m_release_mode != 1) {
                    vf25();
                    m_owner = nullptr;
                } else {
                    Release();
                    m_owner = nullptr;
                }
                return;
            }
            static_cast<IVfxOwner*>(m_owner)->vf15(m_scale130);
        }
        m_flags150 |= 0x10;
    }
    if (m_flags & kBoneScale) {
        if (m_owner) {
            if (!static_cast<IVfxOwner*>(m_owner)->vf04()) {
                // The owner is gone.
                if (m_entry->m_release_mode != 1) {
                    vf25();
                    m_owner = nullptr;
                } else {
                    Release();
                    m_owner = nullptr;
                }
                return;
            }
            if (m_entry->m_attach_type == kAttachBone) {
                if (m_bone98 > 0) {
                    if (!(m_flags & kOwnerScale)) m_scale130 = Eva::EmMathConst::vOne;
                    static_cast<IVfxOwner*>(m_owner)->vf16(m_scale130, m_bone98);
                }
            } else {
                static_cast<IVfxOwner*>(m_owner)->vf16(m_scale130, 0);
            }
        }
        m_flags150 |= 0x10;
    }
}

// The place of the effect: before the camera, at the owner's bone or on the
// ground below it.
void Effect::UpdateChild1() {
    m_posE0 = m_vecB0;
    switch (m_entry->m_attach_type) {
    case kAttachBone:
        if (m_owner) {
            if (!static_cast<IVfxOwner*>(m_owner)->vf04()) {
                // The owner is gone.
                if (m_entry->m_release_mode != 1) {
                    vf25();
                    m_owner = nullptr;
                } else {
                    Release();
                    m_owner = nullptr;
                }
            } else {
                GetOwnerBonePosition(&m_vecB0, m_owner, m_bone98, m_bone9c, m_boneA0, (m_flags150 >> 5) & 1);
            }
        }
        break;
    case kAttachCamera:
        PlaceBeforeCamera(&m_vecB0);
        break;
    }
    m_vecB0.w = 1.0f;
    if (m_flagsA4 & kOnGround) {
        if (m_flagsA4 & kFollowPosition) {
            // Looks for the ground again after every five metres.
            m_ground_moved += Abs(m_vecB0.x - m_posE0.x) + Abs(m_vecB0.z - m_posE0.z);
            if (m_ground_moved > 5.0f) {
                EffectRayHit hit;
                const Eva::EmVector reach(2.0f, 2.0f, 2.0f, 2.0f);
                Eva::EmVector to = m_vecB0 - reach * Eva::EmMathConst::vY;
                Eva::EmVector from = m_vecB0 + reach * Eva::EmMathConst::vY;
                Eva::EmVector position;
                Eva::EmVector normal;
                m_ground_height = EffectCastRay(&from, &to, 0x1e, &position, &normal, &hit) ? position.y : m_vecB0.y - 3.0f;
                m_ground_moved -= 5.0f;
            }
        }
        if (m_ground_height + 2.0f < m_vecB0.y) {
            // The owner is gone.
            if (m_entry->m_release_mode != 1) {
                vf25();
                m_owner = nullptr;
            } else {
                Release();
                m_owner = nullptr;
            }
            return;
        }
        m_vecB0.y = m_ground_height;
    }
    m_flags150 |= 0x10;
}

// The way the effect looks.
void Effect::UpdateChild2() {
    m_rotF0 = m_rotC0;
    switch (m_entry->m_pad04) {
    case kTurnDirection:
        if (m_flags & kOwnerRotation) {
            if (m_owner && static_cast<IVfxOwner*>(m_owner)->vf04()) {
                static_cast<IVfxOwner*>(m_owner)->vf12(reinterpret_cast<Eva::EmVector&>(m_rotC0));
            } else {
                Eva::EmVector up = Eva::EmMathConst::vY;
                Eva::EmVector forward = -Eva::EmMathConst::vZ;
                EffectQuatFromTwoVectors(&m_rotC0, &up, &forward);
            }
            break;
        }
        if ((m_flagsA4 & kFollowRotation) && m_owner && static_cast<IVfxOwner*>(m_owner)->vf04()) static_cast<IVfxOwner*>(m_owner)->vf10(m_vec140);
        if ((m_flagsA4 & kOnGround) && m_vec140.y > 0.0f) {
            m_vec140.y = 0.0f;
            EffectNormalize(&m_vec140);
        }
        if (!IsSame(m_vec140, Eva::EmMathConst::vZero)) {
            Eva::EmVector axis = Eva::EmMathConst::vY;
            Eva::EmQuat flip = Eva::EmMathConst::qIdentity;
            switch (m_entry->m_axis) {
            case 0:
                axis = Eva::EmMathConst::vX;
                if (axis.x * m_vec140.x < 0.0f) {
                    axis = -axis;
                    EffectQuatFromEuler(&flip, 0.0f, 3.1415927f, 0.0f);
                }
                break;
            case 1:
                axis = Eva::EmMathConst::vY;
                if (axis.y * m_vec140.y < 0.0f) {
                    axis = -axis;
                    EffectQuatFromEuler(&flip, 0.0f, 0.0f, 3.1415927f);
                }
                break;
            case 2:
                axis = -Eva::EmMathConst::vZ;
                if (axis.z * m_vec140.z < 0.0f) {
                    axis = -axis;
                    EffectQuatFromEuler(&flip, 0.0f, 3.1415927f, 0.0f);
                }
                break;
            }
            if (static_cast<int>(m_flags) < 0) {
                Eva::EmQuat turn;
                EffectQuatFromTwoVectors(&turn, &axis, &m_vec140);
                axis = Eva::EmMathConst::vY;
                Eva::EmVector up = axis;
                if (m_owner && static_cast<IVfxOwner*>(m_owner)->vf04()) static_cast<IVfxOwner*>(m_owner)->vf11(up);
                Eva::EmMatrix matrix;
                EffectQuatToMatrix(&matrix, &turn);
                axis = Transform(matrix, axis);
                Eva::EmQuat upright;
                EffectQuatFromTwoVectors(&upright, &axis, &up);
                turn = Multiply(upright, turn);
                m_rotC0 = *EffectQuatMultiply(&turn, &flip);
            } else {
                EffectQuatFromTwoVectors(&m_rotC0, &axis, &m_vec140);
                EffectQuatMultiply(&m_rotC0, &flip);
            }
        }
        break;
    case kTurnBone:
        if (m_owner) {
            if (!static_cast<IVfxOwner*>(m_owner)->vf04()) {
                // The owner is gone.
                if (m_entry->m_release_mode != 1) {
                    vf25();
                    m_owner = nullptr;
                } else {
                    Release();
                    m_owner = nullptr;
                }
            } else if (m_bone98 < 0) {
                if (m_flags150 & 0x20) {
                    Eva::EmMatrix a = Eva::EmMathConst::mIdentity;
                    Eva::EmMatrix b = Eva::EmMathConst::mIdentity;
                    static_cast<IVfxOwner*>(m_owner)->vf02(&a, m_bone9c);
                    static_cast<IVfxOwner*>(m_owner)->vf02(&b, m_boneA0);
                    Eva::EmVector rotation_a = reinterpret_cast<const Eva::EmVector&>(Eva::EmMathConst::qIdentity);
                    Eva::EmVector rotation_b = rotation_a;
                    Battle::SetRotationFromBasis(&rotation_a, &a);
                    Battle::SetRotationFromBasis(&rotation_b, &b);
                    m_rotC0.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(rotation_b.v, rotation_a.v), _mm_set1_ps(0.5f)),
                                           rotation_a.v);
                } else {
                    Eva::EmMatrix matrix;
                    static_cast<IVfxOwner*>(m_owner)->GetMatrix(matrix);
                    Battle::SetRotationFromBasis(reinterpret_cast<Eva::EmVector*>(&m_rotC0), &matrix);
                }
            } else {
                static_cast<IVfxOwner*>(m_owner)->vf08(&m_rotC0, m_bone98);
            }
        }
        break;
    case kTurnCamera:
        if (dat_141568368) {
            const Eva::EmCamera* camera = dat_141568368->GetCamera();
            if (camera) {
                Eva::EmMatrix matrix = camera->GetViewMatrix();
                EffectInvertMatrix(&matrix, &matrix);
                Battle::SetRotationFromBasis(reinterpret_cast<Eva::EmVector*>(&m_rotC0), &matrix);
            }
        }
        break;
    case kTurnMovement: {
        Eva::EmVector axis;
        axis.v = Eva::EmMathConst::vZero.v;
        switch (m_entry->m_axis) {
        case 0: axis.v = Eva::EmMathConst::vX.v; break;
        case 1: axis.v = Eva::EmMathConst::vY.v; break;
        case 2: axis = -Eva::EmMathConst::vZ; break;
        }
        Eva::EmVector way = m_posE0 - m_vecB0;
        Eva::EmVector move;
        move.x = way.x;
        move.y = 0.0f;
        move.z = way.z;
        move.w = way.w;
        // The slower it moves, the more it looks along its axis.
        float length = std::sqrt(move.x * move.x + move.z * move.z) * 2.0f;
        float rest = length < 1.0f ? 1.0f - length : 0.0f;
        if (dat_1415681e0->IsForcedVisible()) rest = 1.0f;
        move = move + Times(axis - move, rest);
        Eva::EmVector direction = move;
        length = std::sqrt(Dot(move, move));
        if (length != 0.0f) direction = Times(direction, 1.0f / length);
        float turn = 0.0f;
        if (Dot(direction, m_vec140) >= -0.133f) {
            if (Dot(direction, m_vec140) > 0.867f) {
                turn = 1.0f;
            } else {
                turn = Dot(direction, m_vec140) + 0.133f;
            }
        }
        m_vec140 = m_vec140 + Times(move, turn);
        EffectNormalize(&m_vec140);
        EffectQuatFromTwoVectors(&m_rotC0, &axis, &m_vec140);
        break;
    }
    }
    m_flags150 |= 0x10;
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
