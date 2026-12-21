#include "Game/Battle/CameraBase.h"
#include "Afx/IFramework.h"

namespace XG { namespace Game { namespace Battle {

// Partial views of other classes; names are GUESSES.
struct CameraClipSettings {
    unsigned char unk00[0x80];
    float nearClip80;
    float farClip84;
    float fovY88;
};
struct CameraSettingsOwner {
    CameraClipSettings* GetClip();  // sub_1402b4d20
};
struct CameraLocalPlayer {
    int GetIndex();  // nt_training_qol_140092050
};
struct CameraBattleSystem {
    unsigned char unk0000[0x7c];
    CameraLocalPlayer m_player7c;
    unsigned char unk0080[0x3954 - 0x80];
    float m_nearClip3954;
    float m_farClip3958;
    float m_fovY395c;
    unsigned char unk3960[0x3a58 - 0x3960];
    Mob* m_mobs3a58[14];

    Mob* GetMob(int index) {
        if ((unsigned int)index >= 14) return nullptr;
        return m_mobs3a58[index];
    }
};
struct CameraMobView {
    unsigned char unk00[0x44];
    int m_index44;
};
struct CameraMobManager {
    CameraMobView* GetMob();  // sub_1400b9210
};
// Slot 0 of an EmCamera, called without arguments.
struct CameraInstance {
    virtual void Uninstantiate();
};

extern CameraBattleSystem* g_1415681c0;
extern CameraMobManager* g_14157f168;
extern CameraSettingsOwner* g_14157f588;

// Ray test against the stage.
int sub_1401441c0(const Eva::EmVector* from, const Eva::EmVector* to, int mask,
                  Eva::EmVector* hit, void* out);

static inline void Release(Eva::EmCamera*& camera) {
    if (camera) {
        reinterpret_cast<CameraInstance*>(camera)->Uninstantiate();
        camera = nullptr;
    }
}

static inline float Clamp01(float v) {
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

static inline Eva::EmVector Lerp(const Eva::EmVector& a, const Eva::EmVector& b, float t) {
    Eva::EmVector r;
    r.v = _mm_add_ps(a.v, _mm_mul_ps(_mm_set1_ps(t), _mm_sub_ps(b.v, a.v)));
    return r;
}

CameraBase::CameraBase() {
    m_vector280 = Eva::EmMathConst::vZero;
    m_vector290 = Eva::EmMathConst::vZero;
    m_vector2a0 = Eva::EmMathConst::vZero;
    m_word2d0 = 0;
    m_word2d8 = -1;
    m_word2e0 = 0;
    m_word2e8 = -1;
    m_camera008 = Eva::EmCamera::Instantiate(nullptr, -1, nullptr, nullptr);
    m_prevCamera010 = Eva::EmCamera::Instantiate(nullptr, -1, nullptr, nullptr);
    CameraBase::vf01();
}

CameraBase::~CameraBase() {
    Release(m_camera008);
    Release(m_prevCamera010);
}

inline void CameraBase::ResetTracks() {
    m_blendInElapsed050 = 0.0f;
    m_blendInDuration054 = 0.0f;
    m_blendOutElapsed058 = 0.0f;
    m_blendOutDuration05c = 0.0f;
    for (int i = 0; i < 9; i++) {
        m_tracks060[i].value = 0.0f;
        m_tracks060[i].elapsed = 0.0f;
        m_tracks060[i].duration = 0.0f;
    }
    m_tracksEnabled0cc = 0;
    m_word2fc = 0;
}

void CameraBase::vf01() {
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    Eva::EmVector position(-5.0f, 2.0f, -5.0f, 1.0f);
    Eva::EmVector interest(0.0f, 1.0f, 0.0f, 1.0f);
    m_camera008->SetPosition(position);
    m_camera008->SetInterest(interest);
    m_camera008->SetFovY(0.7853981852531433f);
    m_camera008->SetRoll(0.0f);
    const Afx::ScreenInfo* screen = framework->DoGetScreenInfo(0);
    m_camera008->SetAspect((float)screen->screen_width / (float)screen->screen_height);
    float nearClip = 0.0f;
    float farClip = 0.0f;
    float fovY = 0.0f;
    if (g_1415681c0) {
        nearClip = g_1415681c0->m_nearClip3954;
        farClip = g_1415681c0->m_farClip3958;
        fovY = g_1415681c0->m_fovY395c;
    } else if (g_14157f588) {
        CameraClipSettings* clip = g_14157f588->GetClip();
        nearClip = clip->nearClip80;
        farClip = clip->farClip84;
        fovY = clip->fovY88;
    }
    m_camera008->SetNearClip(nearClip);
    m_camera008->SetFarClip(farClip);
    m_camera008->SetFovY(fovY);
    CopyCamera(m_prevCamera010, m_camera008);
    ResetTracks();
    m_vector030 = Eva::EmMathConst::vW;
    m_positionRate040 = 0.15f;
    m_interestRate044 = 0.05f;
    m_fovY048 = m_camera008->GetFovY();
    m_word04c = 1;
    m_positionBoost0d0 = 0.0f;
    m_positionBoostTime0d4 = 0.0f;
    m_interestBoost0d8 = 0.0f;
    m_interestBoostTime0dc = 0.0f;
    m_word0e0 = 0;
    m_effectFlags0e4 = 0;
    m_shakeTime0e8 = 0.0f;
    m_word0ec = 0;
    m_word0f0 = 0;
    m_vector100 = Eva::EmMathConst::vW;
    m_vector110 = Eva::EmMathConst::vW;
    m_word120 = 0;
    m_vector130 = Eva::EmMathConst::vW;
    m_vector140 = Eva::EmMathConst::vW;
    m_vector150 = Eva::EmMathConst::vW;
    m_word160 = 0;
    m_word168 = 0;
    m_word170 = 0;
    m_vector180 = Eva::EmMathConst::vW;
    m_word190 = 0;
    m_word198 = 0;
    m_vector1a0 = Eva::EmMathConst::vW;
    m_vector1b0 = Eva::EmMathConst::vW;
    m_word1c0 = 0;
    m_word1c8 = 0;
    m_word200 = 0;
    m_vector210 = Eva::EmMathConst::vZero;
    m_vector220 = Eva::EmMathConst::vZero;
    m_vector230 = Eva::EmMathConst::vZero;
    m_word240 = 0;
    m_vector250 = Eva::EmMathConst::vZero;
    m_vector260 = Eva::EmMathConst::vZero;
    m_vector270 = Eva::EmMathConst::vZero;
    m_group1d0.Reset();
    m_word2f0 = 0;
    m_word2f8 = 0;
    m_word2fc = 0;
    m_word2f4 = -1;
    m_vector300 = Eva::EmMathConst::vZero;
    m_word310 = 0;
    m_followManagerMob314 = 0;
    m_word318 = 0;
    m_word320 = 0;
    m_word328 = 0;
    m_vector330 = Eva::EmMathConst::vZero;
    m_vector340 = Eva::EmMathConst::vZero;
    m_vector350 = Eva::EmMathConst::vZero;
    m_word360 = 0;
    m_word364 = 0;
    m_vector370 = Eva::EmMathConst::vZero;
    m_vector380 = Eva::EmMathConst::vZero;
    m_vector390 = Eva::EmMathConst::vZero;
}

void CameraBase::vf02(float dt, unsigned __int64, unsigned int) {
    m_camera008->SetRoll(m_vector030.z);
    m_camera008->SetFovY(m_fovY048);
    vf30();
    CopyCamera(m_prevCamera010, m_camera008);
    vf37(dt);
    m_positionBoostTime0d4 = Clamp01(dt + m_positionBoostTime0d4);
    m_interestBoostTime0dc = Clamp01(dt + m_interestBoostTime0dc);
}

// Updates once with both follow rates at 1, so the camera jumps to its target.
void CameraBase::vf03(unsigned __int64 arg) {
    const float positionRate = m_positionRate040;
    const float interestRate = m_interestRate044;
    m_positionRate040 = 1.0f;
    m_interestRate044 = 1.0f;
    vf02(0.0f, arg, 0);
    m_positionRate040 = positionRate;
    m_interestRate044 = interestRate;
}

void CameraBase::vf05(int resetTracks) {
    m_word2f4 = -1;
    m_effectFlags0e4 = 0;
    m_word2f0 = 0;
    if (resetTracks) {
        ResetTracks();
    }
}

void CameraBase::vf06(unsigned int frames) {
    m_blendInElapsed050 = 0.0f;
    m_blendInDuration054 = frames ? frames * (1.0f / 60.0f) : 0.0f;
}

void CameraBase::vf07(unsigned int frames) {
    m_blendOutElapsed058 = 0.0f;
    m_blendOutDuration05c = frames ? frames * (1.0f / 60.0f) : 0.0f;
}

static const float kDegToRad = 0.01745329238474369f;

void CameraBase::vf08(float value, int frames) { m_tracks060[0].Start(value, frames); }
void CameraBase::vf09(float value, int frames) { m_tracks060[1].Start(value * kDegToRad, frames); }
void CameraBase::vf10(float value, int frames) { m_tracks060[2].Start(value * kDegToRad, frames); }
void CameraBase::vf11(float value, int frames) { m_tracks060[3].Start(value * kDegToRad, frames); }
void CameraBase::vf12(float value, int frames) { m_tracks060[4].Start(value * kDegToRad, frames); }
void CameraBase::vf13(float value, int frames) { m_tracks060[5].Start(value, frames); }
void CameraBase::vf14(float value, int frames) { m_tracks060[6].Start(value, frames); }
void CameraBase::vf15(float value, int frames) { m_tracks060[7].Start(value * kDegToRad, frames); }
void CameraBase::vf16(float value, int frames) { m_tracks060[8].Start(value * kDegToRad, frames); }

void CameraBase::vf17(int enable) { m_tracksEnabled0cc = enable; }

void CameraBase::vf18(const CameraActionEntry* entry, unsigned int frames) {
    if (entry->flags4a & 0x80) {
        vf06(frames);
        vf07(entry->blendFrames12);
        vf08(entry->values14[0], entry->frames38[0]);
        vf09(entry->values14[1], entry->frames38[1]);
        vf10(entry->values14[2], entry->frames38[2]);
        vf11(entry->values14[3], entry->frames38[3]);
        vf12(entry->values14[4], entry->frames38[4]);
        vf13(entry->values14[5], entry->frames38[5]);
        vf14(entry->values14[6], entry->frames38[6]);
        vf15(entry->values14[7], entry->frames38[7]);
        vf16(entry->values14[8], entry->frames38[8]);
        vf17(1);
    }
}

void CameraBase::vf19() { ResetTracks(); }

void CameraBase::vf22(const Eva::EmVector* position, const Eva::EmVector* interest) {
    m_camera008->SetPosition(*position);
    m_camera008->SetInterest(*interest);
}

void CameraBase::vf26(int value) { m_word2f8 = value; }
int CameraBase::vf27() { return m_word2f8; }
int CameraBase::vf28() { return m_word364; }

void CameraBase::vf30() {
    vf31();
    vf32();
    vf33();
    vf34();
}

void CameraBase::vf31() {
    Eva::EmVector current = m_camera008->GetPosition();
    const Eva::EmVector& previous = m_prevCamera010->GetPosition();
    const float rate = (1.0f - m_positionBoostTime0d4) * m_positionBoost0d0 + m_positionRate040;
    current = Lerp(current, previous, 1.0f - rate);
    m_camera008->SetPosition(current);
}

void CameraBase::vf32() {
    Eva::EmVector current = m_camera008->GetInterest();
    const Eva::EmVector& previous = m_prevCamera010->GetInterest();
    const float rate = (1.0f - m_interestBoostTime0dc) * m_interestBoost0d8 + m_interestRate044;
    current = Lerp(current, previous, 1.0f - rate);
    m_camera008->SetInterest(current);
}

void CameraBase::vf33() {
    const float current = m_camera008->GetRoll();
    const float previous = m_prevCamera010->GetRoll();
    m_camera008->SetRoll((previous - current) * 0.9f + current);
}

void CameraBase::vf34() {
    const float current = m_camera008->GetFovY();
    const float previous = m_prevCamera010->GetFovY();
    m_camera008->SetFovY((previous - current) * 0.9f + current);
}

// The mob this camera belongs to: the camera manager's, or the local player's.
Mob* CameraBase::vf35() {
    CameraBattleSystem* battle = g_1415681c0;
    if (!battle) return nullptr;
    if (m_followManagerMob314) {
        if (!g_14157f168) return nullptr;
        CameraMobView* mob = g_14157f168->GetMob();
        if (!mob) return nullptr;
        return battle->GetMob(mob->m_index44);
    }
    return battle->GetMob(battle->m_player7c.GetIndex());
}

void CameraBase::vf36(float dt) {
    CopyCamera(m_prevCamera010, m_camera008);
    vf37(dt);
}

// Shakes the camera by a random offset: the interest point by all of it, the
// position by a quarter of it unless the stage is in the way.
__forceinline void CameraBase::Shake(float dt, float scale, unsigned int flag) {
    Eva::EmVector offset;
    offset.x = (m_random018.GetFlt() - 0.5f) * scale;
    offset.y = (m_random018.GetFlt() - 0.5f) * scale;
    offset.z = (m_random018.GetFlt() - 0.5f) * scale;
    offset.w = 0.0f;
    const Eva::EmVector& position = m_camera008->GetPosition();
    Eva::EmVector from = position;
    Eva::EmVector moved;
    moved.x = offset.x;
    moved.y = offset.y;
    moved.z = offset.z;
    moved.w = 0.0f;
    const __m128 step = _mm_mul_ps(_mm_set1_ps(0.25f), moved.v);
    Eva::EmVector to;
    to.v = _mm_add_ps(_mm_loadu_ps(&position.x), step);
    if (!sub_1401441c0(&from, &to, 0x16, nullptr, nullptr)) {
        m_camera008->SetPosition(to);
    }
    moved.v = _mm_add_ps(_mm_loadu_ps(&m_camera008->GetInterest().x), offset.v);
    m_camera008->SetInterest(moved);
    m_shakeTime0e8 -= dt;
    if (m_shakeTime0e8 <= 0.0f) {
        m_effectFlags0e4 &= ~flag;
    }
}

void CameraBase::vf38(float dt) { Shake(dt, 0.05f, 0x4000); }
void CameraBase::vf39(float dt) { Shake(dt, 0.1f, 1); }
void CameraBase::vf40(float dt) { Shake(dt, 0.25f, 2); }
void CameraBase::vf41(float dt) { Shake(dt, 0.5f, 4); }
void CameraBase::vf42(float dt) { Shake(dt, 0.95f, 0x8000); }

void CameraBase::vf64() {
    m_word364 = 0;
    m_vector370 = Eva::EmMathConst::vZero;
    m_vector380 = Eva::EmMathConst::vZero;
    m_vector390 = Eva::EmMathConst::vZero;
}

void CameraBase::CopyCamera(Eva::EmCamera* dst, const Eva::EmCamera* src) {
    dst->SetPosition(src->GetPosition());
    dst->SetInterest(src->GetInterest());
    dst->SetRoll(src->GetRoll());
    dst->SetFovY(src->GetFovY());
    dst->SetAspect(src->GetAspect());
    const float farClip = src->GetFarClip();
    dst->SetClip(src->GetNearClip(), farClip);
}
}}}
