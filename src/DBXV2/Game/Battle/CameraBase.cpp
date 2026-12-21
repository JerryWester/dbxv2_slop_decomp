#include "Game/Battle/CameraBase.h"
#include "Game/Battle/Mob.h"
#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include <math.h>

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
struct CameraMobBody {
    virtual void v00();
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual void v56();
    virtual void v57();
    virtual void v58();
    virtual void v59();
    virtual void v60();
    virtual void v61();
    virtual void v62();
    virtual void v63();
    virtual void v64();
    virtual void v65();
    virtual void GetBonePosition(Eva::EmVector* out, int bone);  // slot 66
    virtual void v67();
    virtual void v68();
    virtual void v69();
    virtual void v70();
    virtual void v71();
    virtual void GetBoneMatrix(Eva::EmMatrix* out, int bone);  // slot 72
    virtual void v73();
    virtual void v74();
    virtual void v75();
    virtual void v76();
    virtual void v77();
    virtual void v78();
    virtual void v79();
    virtual void v80();
    virtual void v81();
    virtual void v82();
    virtual void v83();
    virtual float GetSpeed();   // slot 84
    virtual void v85();
    virtual void v86();
    virtual void v87();
    virtual void v88();
    virtual void v89();
    virtual void v90();
    virtual void v91();
    virtual void v92();
    virtual void v93();
    virtual void v94();
    virtual void v95();
    virtual void v96();
    virtual void v97();
    virtual float GetHeight();  // slot 98
    virtual float GetScale();   // slot 99
};
struct CameraMobView {
    unsigned char unk0000[0x44];
    int m_index44;
    unsigned char unk0048[0x54 - 0x48];
    unsigned int m_flags54;            // 0x2000 stops the camera effects
    unsigned char unk0058[0xbc - 0x58];
    int m_charaId0bc;
    unsigned char unk00c0[8];
    int m_skillCamera0c8;              // GUESS: name
    unsigned char unk00cc[0x2fc - 0xcc];
    float m_centerHeight2fc;
    unsigned char unk0300[0x400 - 0x300];
    Eva::EmVector m_vector400;
    unsigned char unk0410[0x4d8 - 0x410];
    CameraMobBody* m_body4d8;
    unsigned char unk04e0[0x4e8 - 0x4e0];
    struct CameraCommand* m_command4e8;
    unsigned char unk04f0[0x9e0 - 0x4f0];
    Vfx::IVfxOwner* m_vfxOwner9e0;     // the object starts here; only its address is used
    unsigned char unk09e8[0x1288 - 0x9e8];
    int m_bacId1288;
    unsigned char unk128c[0x15c0 - 0x128c];
    int m_state15c0;
    unsigned char unk15c4[0x1a70 - 0x15c4];
    Eva::EmVector m_pos1a70;
    unsigned char unk1a80[0x1cb0 - 0x1a80];
    float m_yaw1cb0;
    float unk1cb4;
    float m_pitch1cb8;
    float unk1cbc;
    float m_roll1cc0;
    unsigned char unk1cc4[0x1cd0 - 0x1cc4];
    Eva::EmVector m_dir1cd0;
    unsigned char unk1ce0[0x1d60 - 0x1ce0];
    Eva::EmVector m_center1d60;
    Eva::EmVector m_vector1d70;
    unsigned char unk1d80[0x1e20 - 0x1d80];
    Mob* m_link1e20;
    unsigned char unk1e28[0x2020 - 0x1e28];
    CameraMobView* m_target2020;
    unsigned char unk2028[0x2134 - 0x2028];
    int m_targetMode2134;

    CameraMobView* GetTarget() const {
        CameraMobView* target;
        if (m_targetMode2134 >= 2) {
            target = nullptr;
        } else if (m_targetMode2134 < 0) {
            target = nullptr;
        } else {
            target = m_target2020;
        }
        return target;
    }
};
static inline CameraMobView* View(Mob* mob) { return reinterpret_cast<CameraMobView*>(mob); }

struct CameraPadAxis {
    virtual void v00(); virtual void v01(); virtual void v02();
    virtual void v03(); virtual void v04(); virtual void v05();
    virtual int IsActive();  // slot 6
};
struct CameraPad {
    unsigned char unk00[0xd8];
    CameraPadAxis* m_axisD8;
    CameraPadAxis* m_axisE0;
    CameraPadAxis* m_axisE8;
    CameraPadAxis* m_axisF0;

    int IsCameraMoved() {
        int moved = m_axisE0->IsActive() ? 1 : 0;
        moved = m_axisD8->IsActive() ? 1 : moved;
        moved = m_axisF0->IsActive() ? 1 : moved;
        moved = m_axisE8->IsActive() ? 1 : moved;
        return moved;
    }
};
CameraPad* MobGetPad(Mob* mob);         // 0x1400c8bc0
int IsMasterChara(int charaId);         // sub_1402900c0
int IsState120650(int state);           // 0x140120650
int GetWarpPosition(Mob* mob, Eva::EmVector* out);  // 0x1400c8a20 (GUESS: name)
Eva::EmVector ProjectToScreen(const Eva::EmVector& position, Eva::EmCamera* camera);  // 0x1400ba130 (GUESS: name)
// Moves a sphere from one point to the other; fraction is the way it gets.
int sub_14009cba0();  // whether the mob manager is active
int CastSphere(float radius, const Eva::EmVector* from, const Eva::EmVector* to, int mask,
               Eva::EmVector* hit, Eva::EmVector* normal, float* fraction);  // 0x140144b80
extern const Eva::EmVector g_throwOffset;  // dat_140f68e20 (0.83665, 4.80272, 0.19977, 1)
extern const Eva::EmVector g_backward;  // dat_140f62cb0 (0, 0, -1)

// One of the camera positions of a skill.
struct CameraSkillEntry {
    int bone00;
    float position04[4];
    float interest14[4];
};
struct CameraSkillData {
    unsigned char unk000[0x104];
    CameraSkillEntry m_common104;
    CameraSkillEntry m_steps128[3];
};

void RotateMatrixY(Eva::EmMatrix* out, const Eva::EmMatrix* matrix, float s, float c);  // sub_140077b90

// Shakes the pad (GUESS); index 0 to 2 by strength.
struct CameraCommand {
    void ShakeWeak(float time, int arg);    // 0x1401f6390
    void ShakeMiddle(float time, int arg);  // 0x1401f63a0
    void ShakeStrong(float time, int arg);  // 0x1401f6380
};
struct CameraSkillTable;
struct CameraSkillManager {
    CameraSkillTable* GetTable();  // sub_14086a920
};
extern CameraSkillManager* g_141568308;
const CameraSkillData* GetSkillCamera(int chara, CameraSkillTable* table);  // sub_14085c620
void StopSkillEffect(Mob* mob, int effect);  // sub_1400c3ac0 (GUESS: name)
void NormalizeVector(Eva::EmVector* v);      // sub_140077b10
int IsVectorNear(const Eva::EmVector* a, const Eva::EmVector* b, float limit);  // sub_140098d70

// Camera kept as it is, or the given one.
struct CameraFixedView {
    int GetKind() const;      // sub_1400ba720
    int IsRunning() const;    // sub_1400ba730
    int m_kind00;
    float m_time04;
    int m_word08[2];
    Eva::EmVector m_position10;
    Eva::EmVector m_interest20;
    Eva::EmVector m_up30;
    float m_roll40;
    float m_fovY44;
    float m_aspect48;
    float m_nearClip4c;
    float m_farClip50;
};
struct CameraActionParam {
    unsigned char unk00[8];
    int m_flags08;             // CameraActionFlag
    unsigned short m_bone0c;
    float m_offset10[3];
};

struct CameraVfxParam {
    CameraVfxParam() {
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
    unsigned int m_value5c;
    unsigned int m_value60;
    int m_value64;
    int m_value68;
    int m_pad6c;
    Eva::EmVector m_value70;
};
struct CameraVfxSystem {
    void Play(const CameraVfxParam* param, int arg3, int arg4, int stop, int arg6, int arg7);  // nt_effects_and_vfx_140965080
};
extern CameraVfxSystem* g_141568368;
int sub_1401441f0(const Eva::EmVector* from, const Eva::EmVector* to, int mask,
                  Eva::EmVector* hit, void* out, void* arg6);

int IsVectorEqual(const Eva::EmVector* a, const Eva::EmVector* b, float limit);

struct CameraSlot {
    virtual void v00();
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual Eva::EmCamera* GetCamera();  // slot 24
};
struct CameraMobManager {
    CameraMobView* GetMob();  // sub_1400b9210
    Eva::EmCamera* GetCamera();      // sub_1400b9180
    int IsActive();                  // sub_1400b9450
    Mob* GetOtherMob();              // sub_1400b91d0 (GUESS: name)
    CameraSlot* GetSlot(int index);  // sub_1400b9ec0
    Mob* GetOwnerMob(int index);     // sub_1400b91a0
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

static inline Eva::EmVector Add(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r = a;
    r.v = _mm_add_ps(r.v, b.v);
    return r;
}
static inline Eva::EmVector Sub(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r = a;
    r.v = _mm_sub_ps(r.v, b.v);
    return r;
}
static inline Eva::EmVector Mul(float t, const Eva::EmVector& a) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(t), a.v);
    return r;
}
static inline void Normalize(Eva::EmVector* v) {
    const float length = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (length != 0.0f) {
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(1.0f / length));
    }
}

static inline Eva::EmVector Transform(Eva::EmVector v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]),
                                           _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                                _mm_mul_ps(_mm_set1_ps(v.z), m.r[2])),
                     m.r[3]);
    return r;
}
static inline void SetIdentity(Eva::EmMatrix* m) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m->Row(0) = identity.Row(0);
    m->Row(1) = identity.Row(1);
    m->Row(2) = identity.Row(2);
    m->Row(3) = identity.Row(3);
}
static inline void SetRotationY(Eva::EmMatrix* m, float angle) {
    const float s = sinf(angle);
    const float c = cosf(angle);
    *m = Eva::EmMathConst::mIdentity;
    m->m[0][0] = c;
    m->m[0][2] = -s;
    m->m[2][0] = s;
    m->m[2][2] = c;
}
// Turns by roll, then pitch, then yaw.
static __forceinline void SetRotationFromAngles(Eva::EmMatrix* m, float pitch, float yaw, float roll) {
    SetIdentity(m);
    const float sp = sinf(pitch);
    const float cp = cosf(pitch);
    const float sy = sinf(yaw);
    const float cy = cosf(yaw);
    const float sr = sinf(roll);
    const float cr = cosf(roll);
    m->m[0][0] = sy * sp * sr + cr * cy;
    m->m[0][1] = sr * cp;
    m->m[0][2] = sr * sp * cy - cr * sy;
    m->m[1][0] = cr * sp * sy - sr * cy;
    m->m[1][1] = cr * cp;
    m->m[1][2] = cy * sp * cr + sr * sy;
    m->m[2][0] = sy * cp;
    m->m[2][1] = -sp;
    m->m[2][2] = cy * cp;
}
static inline Eva::EmVector Negate(const Eva::EmVector& v) { return Eva::EmVector(-v.x, -v.y, -v.z, -v.w); }
static inline Eva::EmVector Normalized(Eva::EmVector v) {
    const float length = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    return v;
}
static inline float LengthSquared(const Eva::EmVector& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }
static inline Eva::EmVector Cross(const Eva::EmVector& a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}
static inline float Abs(float value) {
    int bits = *reinterpret_cast<int*>(&value) & 0x7fffffff;
    return *reinterpret_cast<float*>(&bits);
}
static inline int IsNear(const Eva::EmVector& a, const Eva::EmVector& b, float limit) {
    const Eva::EmVector d = Sub(a, b);
    const float x = Abs(d.x);
    const float y = Abs(d.y);
    const float z = Abs(d.z);
    const float w = Abs(d.w);
    return ((w > limit) | (z > limit) | (y > limit) | (x > limit)) ^ 1;
}

// Bone 4 of the mob and the camera distance for its size.
static __forceinline float GetView(CameraMobView* mob, Eva::EmVector* position) {
    float distance = 2.0f;
    CameraMobBody* body = mob->m_body4d8;
    *position = mob->m_pos1a70;
    if (body) {
        body->GetBonePosition(position, 4);
        if (IsMasterChara(mob->m_charaId0bc)) {
            distance *= body->GetHeight();
            distance *= body->GetScale();
        }
    }
    return distance;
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
    m_skillPositionOffset280 = Eva::EmMathConst::vZero;
    m_skillInterestOffset290 = Eva::EmMathConst::vZero;
    m_skillCenter2a0 = Eva::EmMathConst::vZero;
    m_skillMob2d0 = nullptr;
    m_skillBone2d8 = -1;
    m_skillStep2dc = -1;
    m_skillData2e0 = nullptr;
    m_skillType2e8 = -1;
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
    m_flags0e0 = 0;
    m_effectFlags0e4 = 0;
    m_shakeTime0e8 = 0.0f;
    m_hitViewTime0ec = 0.0f;
    m_word0f0 = 0;
    m_hitValue0f4 = 0.0f;
    m_hitOffset100 = Eva::EmMathConst::vW;
    m_hitVelocity110 = Eva::EmMathConst::vW;
    m_fixedTime120 = 0.0f;
    m_fixedAll124 = 0;
    m_fixedPosition130 = Eva::EmMathConst::vW;
    m_fixedInterest140 = Eva::EmMathConst::vW;
    m_fixedUp150 = Eva::EmMathConst::vW;
    m_fixedRoll160 = 0.0f;
    m_fixedFovY164 = 0.0f;
    m_fixedAspect168 = 0.0f;
    m_fixedNearClip16c = 0.0f;
    m_fixedFarClip170 = 0.0f;
    m_throwTime174 = 0.0f;
    m_throwPosition180 = Eva::EmMathConst::vW;
    m_backViewTime190 = 0.0f;
    m_backViewTurn194 = 0;
    m_backViewBlend198 = 0.0f;
    m_backViewOffset1a0 = Eva::EmMathConst::vW;
    m_backViewVelocity1b0 = Eva::EmMathConst::vW;
    m_warpTime1c0 = 0.0f;
    m_frontTime1c4 = 0.0f;
    m_behindTime1c8 = 0.0f;
    m_behindTargetTime200 = 0.0f;
    m_sideTime204 = 0.0f;
    m_sideTo210 = Eva::EmMathConst::vZero;
    m_sideFrom220 = Eva::EmMathConst::vZero;
    m_sideInterest230 = Eva::EmMathConst::vZero;
    m_sway240.m_time00 = 0.0f;
    m_sway240.m_next10 = Eva::EmMathConst::vZero;
    m_sway240.m_previous20 = Eva::EmMathConst::vZero;
    m_sway240.m_current30 = Eva::EmMathConst::vZero;
    m_follow1d0.Reset();
    m_inputTime2f0 = 0.0f;
    m_word2f8 = 0;
    m_word2fc = 0;
    m_mobIndex2f4 = -1;
    m_targetOffset300 = Eva::EmMathConst::vZero;
    m_word310 = 0;
    m_followManagerMob314 = 0;
    m_actionStarted318 = 0;
    m_actionEndless31c = 0;
    m_actionTime320 = 0.0f;
    m_actionFlags324 = 0;
    m_actionBone328 = 0;
    m_actionOffset330 = Eva::EmMathConst::vZero;
    m_actionPosition340 = Eva::EmMathConst::vZero;
    m_actionInterest350 = Eva::EmMathConst::vZero;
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
    m_mobIndex2f4 = -1;
    m_effectFlags0e4 = 0;
    m_inputTime2f0 = 0.0f;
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

// Sets the direction from the target to the local player; without a target,
// the direction behind the player.
void CameraBase::vf20(int value) {
    m_word2fc = value;
    CameraBattleSystem* battle = g_1415681c0;
    if (!battle) return;
    CameraMobView* mob = View(battle->GetMob(battle->m_player7c.GetIndex()));
    if (!mob) return;
    CameraMobView* target = mob->GetTarget();
    Eva::EmVector offset;
    if (target) {
        offset = Sub(mob->m_pos1a70, target->m_pos1a70);
    } else {
        Eva::EmMatrix matrix;
        SetRotationY(&matrix, mob->m_yaw1cb0);
        offset = Transform(g_backward, matrix);
    }
    m_targetOffset300 = offset;
}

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

// Runs every effect whose flag is set.
void CameraBase::vf37(float dt) {
    Mob* mob = vf35();
    if (mob && (View(mob)->m_flags54 & 0x2000)) {
        dt = 0.0f;
    }
    if (m_flags0e0 & 0x20) {
        CameraBattleSystem* battle = g_1415681c0;
        Mob* player = battle->GetMob(battle->m_player7c.GetIndex());
        if (player) {
            CameraPad* pad = MobGetPad(player);
            if (pad) {
                if (pad->IsCameraMoved()) m_inputTime2f0 = 0.5f;
            }
        }
        m_inputTime2f0 -= dt;
        if (m_inputTime2f0 < 0.0f) {
            m_inputTime2f0 = 0.0f;
            return;
        }
    }
    if (m_effectFlags0e4 & 0x40000) vf55(dt, 0.02f);
    if (m_effectFlags0e4 & 0x100000) vf57(dt);
    if (m_effectFlags0e4 & 0x1000000) vf58(dt);
    if (m_effectFlags0e4 & 0x2000000) vf59(dt);
    if (m_effectFlags0e4 & 0x4000) vf38(dt);
    if (m_effectFlags0e4 & 0x1) vf39(dt);
    if (m_effectFlags0e4 & 0x2) vf40(dt);
    if (m_effectFlags0e4 & 0x4) vf41(dt);
    if (m_effectFlags0e4 & 0x8000) vf42(dt);
    if ((m_effectFlags0e4 & 0x200000) && vf43(dt, 0.25f, 0.1f)) m_effectFlags0e4 &= ~0x200000;
    if ((m_effectFlags0e4 & 0x400000) && vf43(dt, 0.5f, 0.1f)) m_effectFlags0e4 &= ~0x400000;
    if ((m_effectFlags0e4 & 0x800000) && vf43(dt, 1.0f, 0.1f)) m_effectFlags0e4 &= ~0x800000;
    if (m_effectFlags0e4 & 0x40) vf48(dt);
    if (m_effectFlags0e4 & 0x100) vf50(dt);
    if (m_effectFlags0e4 & 0x2000) vf51(dt);
    if (m_effectFlags0e4 & 0x400) vf52(dt);
    if (m_effectFlags0e4 & 0x1000) vf53(dt);
    if (m_effectFlags0e4 & 0x20000) vf54(dt);
    if (m_effectFlags0e4 & 0x80000) vf56(dt);
    if (m_effectFlags0e4 & 0x4000000) vf60(dt);
    if (m_effectFlags0e4 & 0x8000000) vf61(dt);
    if (m_effectFlags0e4 & 0x80) vf49(dt);
    if (m_effectFlags0e4 & 0x10000000) vf44(dt);
    if (m_effectFlags0e4 & 0x20000000) vf45(dt);
    if (m_effectFlags0e4 & 0x40000000) vf46(dt);
    if (m_effectFlags0e4 & 0x80000000) vf47(dt);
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

// Slow shake: a new random offset every period, blended in between. Returns 1
// when the shake is over.
int CameraBase::vf43(float dt, float strength, float period) {
    if (period == 0.0f) {
        m_sway240.Reset();
        return 1;
    }
    Eva::EmVector offset;
    if (m_sway240.m_time00 <= 0.0f) {
        m_sway240.m_previous20 = m_sway240.m_current30 = m_sway240.m_next10;
        const float x = (m_random018.GetFlt() - 0.5f) * strength;
        const float y = (m_random018.GetFlt() - 0.5f) * strength;
        const float z = (m_random018.GetFlt() - 0.5f) * strength;
        offset.x = x;
        offset.y = y;
        offset.z = z;
        offset.w = 0.0f;
        m_sway240.m_next10 = offset;
        m_sway240.m_time00 = period;
    }
    m_sway240.m_time00 -= dt;
    float t = 1.0f;
    if (m_sway240.m_time00 > 0.0f) t = 1.0f - m_sway240.m_time00 / period;
    m_sway240.m_current30 = Add(m_sway240.m_previous20, Mul(t, Sub(m_sway240.m_next10, m_sway240.m_previous20)));
    const Eva::EmVector& position = m_camera008->GetPosition();
    Eva::EmVector from = position;
    Eva::EmVector to = Add(position, Mul(0.25f, m_sway240.m_current30));
    if (!sub_1401441c0(&from, &to, 0x16, nullptr, nullptr)) {
        m_camera008->SetPosition(to);
    }
    offset = Add(m_camera008->GetInterest(), m_sway240.m_current30);
    m_camera008->SetInterest(offset);
    m_shakeTime0e8 -= dt;
    if (m_shakeTime0e8 <= 0.0f) {
        m_sway240.Reset();
        return 1;
    }
    return 0;
}

// Looks at the mob from 4 units in front of it, following only real turns.
void CameraBase::vf47(float) {
    Mob* mob = vf35();
    if (!mob) return;
    static Eva::EmVector s_dir = mob->GetDir();
    if (!IsVectorEqual(&s_dir, &mob->GetDir(), 1.1920929e-07f)) {
        s_dir = mob->GetDir();
    }
    Eva::EmVector position = View(mob)->m_pos1a70;
    Eva::EmVector interest;
    interest.x = position.x;
    interest.z = position.z;
    interest.w = position.w;
    interest.y = position.y + 1.0f;
    const Eva::EmVector front = Add(position, Mul(4.0f, s_dir));
    position.x = front.x;
    position.z = front.z;
    position.w = front.w;
    position.y = front.y + 1.0f;
    m_camera008->SetPosition(position);
    m_camera008->SetInterest(interest);
}

// Keeps the camera values given from outside until the time runs out.
void CameraBase::vf49(float dt) {
    m_camera008->SetPosition(m_fixedPosition130);
    m_camera008->SetInterest(m_fixedInterest140);
    if (m_fixedAll124 == 1) {
        m_camera008->SetUpVector(m_fixedUp150);
        m_camera008->SetRoll(m_fixedRoll160);
        m_camera008->SetFovY(m_fixedFovY164);
        m_camera008->SetAspect(m_fixedAspect168);
        m_camera008->SetNearClip(m_fixedNearClip16c);
        m_camera008->SetFarClip(m_fixedFarClip170);
    }
    Mob* mob = vf35();
    const float speed = mob ? View(mob)->m_body4d8->GetSpeed() : 1.0f;
    m_fixedTime120 -= speed * dt;
    if (m_fixedTime120 <= 0.0f) {
        m_effectFlags0e4 &= ~0x80;
    }
}

void CameraBase::vf50(float dt) {
    if (!UpdateThrowView(dt)) m_effectFlags0e4 &= ~0x100;
}

void CameraBase::vf51(float dt) {
    if (!UpdateThrowView(dt)) m_effectFlags0e4 &= ~0x2000;
}

// Close view of the mob from the front.
void CameraBase::vf54(float dt) {
    Mob* mob = vf35();
    float speed = 1.0f;
    if (mob) {
        speed = View(mob)->m_body4d8->GetSpeed();
        const Eva::EmVector front = mob->GetDir();
        Eva::EmVector dir = front;
        Normalize(&dir);
        Eva::EmVector position;
        const float distance = GetView(View(mob), &position);
        Eva::EmVector interest = position;
        position.v = _mm_add_ps(position.v, _mm_mul_ps(_mm_set1_ps(distance), dir.v));
        if (sub_1401441f0(&position, &interest, 0x16, nullptr, nullptr, nullptr)) {
            m_frontTime1c4 = 0.0f;
        } else {
            m_camera008->SetPosition(position);
            m_camera008->SetInterest(interest);
        }
    }
    m_frontTime1c4 -= speed * dt;
    if (m_frontTime1c4 <= 0.0f) {
        m_effectFlags0e4 &= ~0x20000;
        m_frontTime1c4 = 0.0f;
    }
}

// Close view from behind the mob that follows it at the given rate.
void CameraBase::vf55(float dt, float rate) {
    Mob* mob = vf35();
    float speed = 1.0f;
    if (mob) {
        speed = View(mob)->m_body4d8->GetSpeed();
        const Eva::EmVector front = mob->GetDir();
        Eva::EmVector dir(-front.x, -front.y, -front.z, -front.w);
        Normalize(&dir);
        Eva::EmVector position;
        const float distance = GetView(View(mob), &position);
        Eva::EmVector interest = position;
        position.v = _mm_add_ps(position.v, _mm_mul_ps(_mm_set1_ps(distance), dir.v));
        int visible = 0;
        if (sub_1401441f0(&position, &interest, 0x16, nullptr, nullptr, nullptr)) {
            m_behindTime1c8 = 0.0f;
        } else {
            visible = 1;
        }
        if (!m_follow1d0.m_started00) {
            m_follow1d0.m_position10 = position;
            m_follow1d0.m_interest20 = interest;
            m_follow1d0.m_started00 = 1;
        }
        if (visible) {
            Eva::EmVector newPosition = Add(m_follow1d0.m_position10, Mul(rate, Sub(position, m_follow1d0.m_position10)));
            Eva::EmVector newInterest = Add(m_follow1d0.m_interest20, Mul(rate, Sub(interest, m_follow1d0.m_interest20)));
            m_camera008->SetPosition(newPosition);
            m_camera008->SetInterest(newInterest);
            m_follow1d0.m_position10 = newPosition;
            m_follow1d0.m_interest20 = newInterest;
        }
    }
    m_behindTime1c8 -= speed * dt;
    if (m_behindTime1c8 <= 0.0f) {
        m_effectFlags0e4 &= ~0x40000;
        m_behindTime1c8 = 0.0f;
        m_follow1d0.Reset();
    }
}

// View from behind the mob towards the middle between it and its target.
void CameraBase::vf56(float dt) {
    Mob* mob = vf35();
    float speed = 1.0f;
    if (mob) {
        CameraMobView* view = View(mob);
        speed = view->m_body4d8->GetSpeed();
        const Eva::EmVector front = mob->GetDir();
        Eva::EmVector dir(-front.x, -front.y, -front.z, -front.w);
        Normalize(&dir);
        Eva::EmVector position;
        const float distance = GetView(view, &position);
        Eva::EmVector interest = position;
        position.v = _mm_add_ps(position.v, _mm_mul_ps(_mm_set1_ps(distance), dir.v));
        if ((unsigned int)view->m_targetMode2134 <= 1 && view->m_target2020) {
            interest = Add(view->m_pos1a70, Mul(0.5f, Sub(view->m_target2020->m_pos1a70, view->m_pos1a70)));
            position.y = interest.y;
        }
        if (sub_1401441f0(&position, &interest, 0x16, nullptr, nullptr, nullptr)) {
            m_behindTargetTime200 = 0.0f;
        } else {
            m_camera008->SetPosition(position);
            m_camera008->SetInterest(interest);
        }
    }
    m_behindTargetTime200 -= speed * dt;
    if (m_behindTargetTime200 <= 0.0f) {
        m_effectFlags0e4 &= ~0x80000;
        m_behindTargetTime200 = 0.0f;
        m_follow1d0.Reset();
    }
}

// Ends the effect once the mob it was started for is gone.
void CameraBase::vf60(float) {
    if (g_1415681c0) {
        if (m_mobIndex2f4 == -1 || !g_1415681c0->GetMob(m_mobIndex2f4)) {
            m_effectFlags0e4 &= ~0x4000000;
            m_mobIndex2f4 = -1;
        }
    }
}

void CameraBase::vf61(float) {
    Mob* mob = vf35();
    if (mob && !View(mob)->m_link1e20) {
        m_effectFlags0e4 &= ~0x8000000;
        m_mobIndex2f4 = -1;
    }
}

// Point to look at: the mob's position at the height of a bone, but not below
// a share of its body height.
static __forceinline void GetLookPosition(Eva::EmVector* out, Mob* mob, int bone, float heightRate) {
    if (!mob) return;
    CameraMobBody* body = View(mob)->m_body4d8;
    if (!body) return;
    Eva::EmVector bonePosition;
    body->GetBonePosition(&bonePosition, bone);
    const float height = body->GetHeight();
    *out = mob->GetPos();
    const float minimum = out->y + height * heightRate;
    out->y = minimum > bonePosition.y ? minimum : bonePosition.y;
    out->w = 1.0f;
}

void CameraBase::vf62(void* out, Mob* mob) { GetLookPosition(static_cast<Eva::EmVector*>(out), mob, 4, 1.2f); }
void CameraBase::vf63(Eva::EmVector* out, Mob* mob) { GetLookPosition(out, mob, 1, 2.2f); }

// 0x140098350: a = a * b.
Eva::EmQuat* MultiplyQuat(Eva::EmQuat* a, const Eva::EmQuat* b) {
    const float x = a->x * b->w + a->w * b->x + a->y * b->z - a->z * b->y;
    const float y = a->y * b->w + a->w * b->y + a->z * b->x - a->x * b->z;
    const float z = a->z * b->w + a->w * b->z + a->x * b->y - a->y * b->x;
    const float w = a->w * b->w - a->x * b->x - a->y * b->y - a->z * b->z;
    a->v = _mm_setr_ps(x, y, z, w);
    return a;
}

// 0x140098c80: compares x, y and z.
int IsVectorEqual(const Eva::EmVector* a, const Eva::EmVector* b, float limit) {
    const Eva::EmVector va = *a;
    Eva::EmVector first;
    first.x = va.x;
    first.y = va.y;
    first.z = va.z;
    first.w = 0.0f;
    Eva::EmVector second = *b;
    second.w = 0.0f;
    return IsNear(first, second, limit);
}

// Which of the skill's cameras an action uses: -1 for the common one.
static __forceinline int GetSkillStep(Mob* mob) {
    if (mob->GetSkillType() != -1) return 0;
    switch (View(mob)->m_bacId1288) {
    case 0x4a: case 0x4c: case 0x4e: case 0x51: case 0xa6: case 0xa7: case 0xc8: case 0xca:
        return 1;
    case 0x4b: case 0x4d: case 0x4f: case 0x52: case 0xa8: case 0xa9: case 0xc9: case 0xcb:
        return 2;
    case 0x50: case 0xaa: case 0xaf:
        return -1;
    }
    return 0;
}

// Picks the camera of the running skill and its step, and the bone it follows.
void CameraBase::LoadSkillCamera() {
    int target;
    if (m_skillType2e8 == 0x1c) {
        m_skillPositionOffset280.x = m_skillData2e0->m_common104.position04[0];
        m_skillPositionOffset280.y = m_skillData2e0->m_common104.position04[1];
        m_skillPositionOffset280.z = m_skillData2e0->m_common104.position04[2];
        m_skillPositionOffset280.w = m_skillData2e0->m_common104.position04[3];
        m_skillInterestOffset290.x = m_skillData2e0->m_common104.interest14[0];
        m_skillInterestOffset290.y = m_skillData2e0->m_common104.interest14[1];
        m_skillInterestOffset290.z = m_skillData2e0->m_common104.interest14[2];
        m_skillInterestOffset290.w = m_skillData2e0->m_common104.interest14[3];
        target = m_skillData2e0->m_common104.bone00;
    } else {
        m_skillStep2dc = GetSkillStep(m_skillMob2d0);
        if (m_skillStep2dc == 1) {
            m_skillPositionOffset280.x = m_skillData2e0->m_steps128[1].position04[0];
            m_skillPositionOffset280.y = m_skillData2e0->m_steps128[1].position04[1];
            m_skillPositionOffset280.z = m_skillData2e0->m_steps128[1].position04[2];
            m_skillPositionOffset280.w = m_skillData2e0->m_steps128[1].position04[3];
            m_skillInterestOffset290.x = m_skillData2e0->m_steps128[1].interest14[0];
            m_skillInterestOffset290.y = m_skillData2e0->m_steps128[1].interest14[1];
            m_skillInterestOffset290.z = m_skillData2e0->m_steps128[1].interest14[2];
            m_skillInterestOffset290.w = m_skillData2e0->m_steps128[1].interest14[3];
            target = m_skillData2e0->m_steps128[1].bone00;
        } else if (m_skillStep2dc == 2) {
            m_skillPositionOffset280.x = m_skillData2e0->m_steps128[2].position04[0];
            m_skillPositionOffset280.y = m_skillData2e0->m_steps128[2].position04[1];
            m_skillPositionOffset280.z = m_skillData2e0->m_steps128[2].position04[2];
            m_skillPositionOffset280.w = m_skillData2e0->m_steps128[2].position04[3];
            m_skillInterestOffset290.x = m_skillData2e0->m_steps128[2].interest14[0];
            m_skillInterestOffset290.y = m_skillData2e0->m_steps128[2].interest14[1];
            m_skillInterestOffset290.z = m_skillData2e0->m_steps128[2].interest14[2];
            m_skillInterestOffset290.w = m_skillData2e0->m_steps128[2].interest14[3];
            target = m_skillData2e0->m_steps128[2].bone00;
        } else if (m_skillStep2dc == 0) {
            m_skillPositionOffset280.x = m_skillData2e0->m_steps128[0].position04[0];
            m_skillPositionOffset280.y = m_skillData2e0->m_steps128[0].position04[1];
            m_skillPositionOffset280.z = m_skillData2e0->m_steps128[0].position04[2];
            m_skillPositionOffset280.w = m_skillData2e0->m_steps128[0].position04[3];
            m_skillInterestOffset290.x = m_skillData2e0->m_steps128[0].interest14[0];
            m_skillInterestOffset290.y = m_skillData2e0->m_steps128[0].interest14[1];
            m_skillInterestOffset290.z = m_skillData2e0->m_steps128[0].interest14[2];
            m_skillInterestOffset290.w = m_skillData2e0->m_steps128[0].interest14[3];
            target = m_skillData2e0->m_steps128[0].bone00;
        } else {
            m_skillPositionOffset280.x = m_skillData2e0->m_common104.position04[0];
            m_skillPositionOffset280.y = m_skillData2e0->m_common104.position04[1];
            m_skillPositionOffset280.z = m_skillData2e0->m_common104.position04[2];
            m_skillPositionOffset280.w = m_skillData2e0->m_common104.position04[3];
            m_skillInterestOffset290.x = m_skillData2e0->m_common104.interest14[0];
            m_skillInterestOffset290.y = m_skillData2e0->m_common104.interest14[1];
            m_skillInterestOffset290.z = m_skillData2e0->m_common104.interest14[2];
            m_skillInterestOffset290.w = m_skillData2e0->m_common104.interest14[3];
            target = m_skillData2e0->m_common104.bone00;
        }
    }
    if (target == -1) target = 1;
    m_skillCenter2a0 = m_skillMob2d0->GetPos();
    if (target == 2) {
        m_skillBone2d8 = 0x18;
    } else {
        int bone;
        switch (target) {
        case 0: bone = 2; break;
        case 1: bone = 4; break;
        default: bone = 2; break;
        }
        m_skillBone2d8 = bone;
        View(m_skillMob2d0)->m_body4d8->GetBonePosition(&m_skillCenter2a0, bone);
    }
}

// Ignores a change up to the limit and shortens a larger one by it.
void CameraBase::Approach(Eva::EmVector* value, const Eva::EmVector* previous, float limit) {
    if (IsVectorEqual(value, previous, limit)) {
        *value = *previous;
        return;
    }
    Eva::EmVector change = Sub(*value, *previous);
    float length = sqrtf(change.x * change.x + change.y * change.y + change.z * change.z);
    if (length != 0.0f) {
        change.v = _mm_mul_ps(change.v, _mm_set1_ps(1.0f / length));
    }
    length -= limit;
    if (length < 0.0f) length = 0.0f;
    *value = Add(*previous, Mul(length, change));
}

// Starts or ends effect 11 on the mob.
static __forceinline void StartMobVfx(Mob* mob, int effect) {
    CameraVfxSystem* vfx = g_141568368;
    if (vfx) {
        Eva::EmMatrix matrix;
        View(mob)->m_body4d8->GetBoneMatrix(&matrix, 1);
        CameraVfxParam param;
        param.m_owner08 = &View(mob)->m_vfxOwner9e0;
        param.m_effectId00 = effect;
        param.m_pos10 = Eva::EmMathConst::vW;
        param.m_dir20 = Eva::EmMathConst::vZ;
        param.m_pos10 = Transform(param.m_pos10, matrix);
        vfx->Play(&param, 0, 0, 0, -1, -1);
    }
}
static __forceinline void EndMobVfx(Mob* mob, int effect) {
    CameraVfxSystem* vfx = g_141568368;
    if (vfx) {
        CameraVfxParam param;
        param.m_effectId00 = effect;
        param.m_owner08 = mob ? &View(mob)->m_vfxOwner9e0 : nullptr;
        vfx->Play(&param, 0, 0, 1, -1, -1);
    }
}

// View of a mob that threw its target, from behind it. Returns 0 when done.
int CameraBase::UpdateThrowView(float dt) {
    Mob* mob = vf35();
    Mob* target = nullptr;
    float speed = 1.0f;
    if (mob) {
        target = reinterpret_cast<Mob*>(View(mob)->GetTarget());
        speed = View(mob)->m_body4d8->GetSpeed();
    }
    if (!mob || !target) {
        m_effectFlags0e4 &= ~0x100;
        return 0;
    }
    Eva::EmVector center = Eva::EmMathConst::vW;
    Eva::EmVector targetCenter = Eva::EmMathConst::vW;
    View(mob)->m_body4d8->GetBonePosition(&center, 4);
    View(target)->m_body4d8->GetBonePosition(&targetCenter, 4);
    Eva::EmVector dir = Sub(center, targetCenter);
    const float height = View(mob)->m_body4d8->GetHeight();
    float back = height * 2.8f;
    if (back < 2.5f) back = 2.5f;
    float up = height * 2.3f;
    if (up < 1.0f) up = 1.0f;
    Eva::EmMatrix matrix;
    SetIdentity(&matrix);
    matrix.m[0][0] = 0.8660254f;
    matrix.m[0][2] = -0.5f;
    matrix.m[2][0] = 0.5f;
    matrix.m[2][2] = 0.8660254f;
    const __m128 scale = _mm_setr_ps(back, up, back, 1.0f);
    matrix.r[0] = _mm_mul_ps(matrix.r[0], scale);
    matrix.r[1] = _mm_mul_ps(matrix.r[1], scale);
    matrix.r[2] = _mm_mul_ps(matrix.r[2], scale);
    matrix.r[3] = _mm_mul_ps(matrix.r[3], scale);
    Normalize(&dir);
    Eva::EmVector position = Add(Transform(dir, matrix), center);
    Eva::EmVector from = m_prevCamera010->GetPosition();
    if (!sub_1401441c0(&from, &position, 0x16, nullptr, nullptr)) {
        m_camera008->SetPosition(position);
        CopyCamera(m_prevCamera010, m_camera008);
    }
    Eva::EmVector interest = Eva::EmMathConst::vW;
    View(target)->m_body4d8->GetBonePosition(&interest, 4);
    m_camera008->SetInterest(interest);

    int stay = 0;
    if (Eva::EmMathConst::vZero.x != m_throwPosition180.x || Eva::EmMathConst::vZero.y != m_throwPosition180.y ||
        Eva::EmMathConst::vZero.z != m_throwPosition180.z || Eva::EmMathConst::vZero.w != m_throwPosition180.w) {
        Eva::EmVector lookAt = Eva::EmMathConst::vW;
        if (!(View(mob)->m_flags54 & 0x30)) {
            m_throwTime174 = 0.0f;
        }
        Eva::EmCamera* camera = g_14157f168->GetCamera();
        Eva::EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = 0;
        viewport.height = 0;
        viewport.min_z = 0.0f;
        viewport.max_z = 0.0f;
        Eva::EmDraw::GetInstance()->GetGeDeviceContext(0)->GetViewport(viewport);
        Eva::EmVector screen;
        View(mob)->m_body4d8->GetBonePosition(&screen, 1);
        screen = ProjectToScreen(View(mob)->m_vector400, camera);
        if (screen.x < 0.0f || screen.y < 0.0f || screen.x > (float)viewport.width || screen.y > (float)viewport.height ||
            screen.z < 0.0f) {
            m_throwTime174 = 0.0f;
        }
        stay = View(mob)->m_state15c0 == 0x12;
        Eva::EmVector fixed = m_throwPosition180;
        View(target)->m_body4d8->GetBonePosition(&lookAt, 1);
        from = m_prevCamera010->GetPosition();
        if (!sub_1401441c0(&from, &fixed, 0x16, nullptr, nullptr)) {
            m_camera008->SetPosition(fixed);
            CopyCamera(m_prevCamera010, m_camera008);
        }
        m_camera008->SetInterest(lookAt);
    }
    const Eva::EmVector current = m_camera008->GetPosition();
    if (LengthSquared(Sub(m_prevCamera010->GetPosition(), current)) < 9.0f) {
        vf30();
    }
    Eva::EmVector newPosition = m_camera008->GetPosition();
    Eva::EmVector newInterest = m_camera008->GetInterest();
    vf22(&newPosition, &newInterest);
    if (m_word04c) {
        m_word04c = 0;
        StartMobVfx(target, 10);
    }
    m_throwTime174 -= speed * dt;
    if (!stay && m_throwTime174 <= 0.0f) {
        EndMobVfx(target, 10);
        m_positionBoost0d0 = -m_positionRate040;
        m_positionBoostTime0d4 = 0.0f;
        m_interestBoost0d8 = -m_interestRate044;
        m_interestBoostTime0dc = 0.0f;
        return 0;
    }
    return 1;
}

static __forceinline void GetSkillFrame(CameraMobView* mob, Eva::EmMatrix* matrix, int withPitch) {
    if (withPitch) {
        SetRotationFromAngles(matrix, mob->m_pitch1cb8, mob->m_yaw1cb0, mob->m_roll1cc0);
    } else {
        SetRotationY(matrix, mob->m_yaw1cb0);
    }
}
static __forceinline Eva::EmVector GetCameraBack(Eva::EmCamera* const& camera) {
    const Eva::EmVector& interest = camera->GetInterest();
    Eva::EmVector back = Sub(camera->GetPosition(), interest);
    Normalize(&back);
    return back;
}

// Skill camera that only turns with the mob.
void CameraBase::vf44(float) {
    if (m_skillData2e0) LoadSkillCamera();
    if (!m_skillMob2d0) return;
    Eva::EmVector& bone = m_skillCenter2a0;
    bone = m_skillMob2d0->GetPos();
    if (m_skillBone2d8 != 0x18) {
        View(m_skillMob2d0)->m_body4d8->GetBonePosition(&bone, m_skillBone2d8);
    }
    Eva::EmMatrix matrix;
    GetSkillFrame(View(m_skillMob2d0), &matrix, 0);
    Eva::EmVector center = bone;
    Eva::EmVector position = Add(bone, Transform(m_skillPositionOffset280, matrix));
    Approach(&position, &m_skillPosition2b0, 0.2f);
    const Eva::EmVector back = GetCameraBack(m_camera008);
    Eva::EmVector hit;
    if (sub_1401441c0(&position, &center, 0x16, &hit, nullptr)) {
        position = Add(hit, Mul(1.2f, back));
    }
    m_camera008->SetPosition(position);
    Eva::EmVector interest = Add(bone, Transform(m_skillInterestOffset290, matrix));
    Approach(&interest, &m_skillInterest2c0, 0.2f);
    m_camera008->SetInterest(interest);
    const Eva::EmVector& newInterest = m_camera008->GetInterest();
    if (IsNear(m_camera008->GetPosition(), newInterest, 1.1920929e-07f)) {
        interest = Add(Add(m_skillInterestOffset290, bone), Mul(1.2f, back));
        m_camera008->SetInterest(interest);
    }
}

// How far a skill camera moves in one frame: at once when more than 1 away.
static inline float GetSkillRate(const Eva::EmVector& previous, const Eva::EmVector& next) {
    float rate = 0.05f;
    if (LengthSquared(Sub(previous, next)) > 1.0f) rate = 1.0f;
    return rate;
}

// Skill camera that turns with all angles of the mob, its up vector included.
void CameraBase::vf45(float) {
    if (m_skillData2e0) LoadSkillCamera();
    if (!m_skillMob2d0) return;
    Eva::EmVector& bone = m_skillCenter2a0;
    bone = m_skillMob2d0->GetPos();
    if (m_skillBone2d8 != 0x18) {
        View(m_skillMob2d0)->m_body4d8->GetBonePosition(&bone, m_skillBone2d8);
    }
    Eva::EmMatrix matrix;
    GetSkillFrame(View(m_skillMob2d0), &matrix, 1);
    Eva::EmVector center = bone;
    Eva::EmVector position = Add(bone, Transform(m_skillPositionOffset280, matrix));
    Approach(&position, &m_skillPosition2b0, 0.12f);
    const Eva::EmVector back = GetCameraBack(m_camera008);
    Eva::EmVector hit;
    if (sub_1401441c0(&position, &center, 0x16, &hit, nullptr)) {
        position = Add(hit, Mul(1.2f, back));
    }
    const float positionRate = GetSkillRate(m_skillPosition2b0, position);
    position = Add(m_skillPosition2b0, Mul(positionRate, Sub(position, m_skillPosition2b0)));
    m_camera008->SetPosition(position);
    Eva::EmVector interest = Add(bone, Transform(m_skillInterestOffset290, matrix));
    Approach(&interest, &m_skillInterest2c0, 0.12f);
    if (IsNear(m_camera008->GetPosition(), interest, 1.1920929e-07f)) {
        interest = Add(Add(m_skillInterestOffset290, bone), Mul(1.2f, back));
    }
    const float interestRate = GetSkillRate(m_skillInterest2c0, interest);
    interest = Add(m_skillInterest2c0, Mul(interestRate, Sub(interest, m_skillInterest2c0)));
    m_camera008->SetInterest(interest);
    m_skillPosition2b0 = position;
    m_skillInterest2c0 = interest;
    const Eva::EmVector up = Transform(Eva::EmMathConst::vY, matrix);
    m_camera008->SetUpVector(up);
}

// The same with the mob's yaw only.
void CameraBase::vf46(float) {
    if (m_skillData2e0) LoadSkillCamera();
    if (!m_skillMob2d0) return;
    Eva::EmVector& bone = m_skillCenter2a0;
    bone = m_skillMob2d0->GetPos();
    if (m_skillBone2d8 != 0x18) {
        View(m_skillMob2d0)->m_body4d8->GetBonePosition(&bone, m_skillBone2d8);
    }
    Eva::EmMatrix matrix;
    GetSkillFrame(View(m_skillMob2d0), &matrix, 0);
    Eva::EmVector center = bone;
    Eva::EmVector position = Add(bone, Transform(m_skillPositionOffset280, matrix));
    const Eva::EmVector back = GetCameraBack(m_camera008);
    Eva::EmVector hit;
    if (sub_1401441c0(&position, &center, 0x16, &hit, nullptr)) {
        position = Add(hit, Mul(1.2f, back));
    }
    Approach(&position, &m_skillPosition2b0, 0.12f);
    const float positionRate = GetSkillRate(m_skillPosition2b0, position);
    position = Add(m_skillPosition2b0, Mul(positionRate, Sub(position, m_skillPosition2b0)));
    m_camera008->SetPosition(position);
    Eva::EmVector interest = Add(bone, Transform(m_skillInterestOffset290, matrix));
    Approach(&interest, &m_skillInterest2c0, 0.12f);
    if (IsNear(m_camera008->GetPosition(), interest, 1.1920929e-07f)) {
        interest = Add(Add(m_skillInterestOffset290, bone), Mul(1.2f, back));
    }
    const float interestRate = GetSkillRate(m_skillInterest2c0, interest);
    interest = Add(m_skillInterest2c0, Mul(interestRate, Sub(interest, m_skillInterest2c0)));
    m_camera008->SetInterest(interest);
    m_skillPosition2b0 = position;
    m_skillInterest2c0 = interest;
}

// Follows two mobs while one of them is held or thrown, with a spring offset.
void CameraBase::vf48(float dt) {
    Mob* mob = vf35();
    Mob* target = mob ? reinterpret_cast<Mob*>(View(mob)->GetTarget()) : nullptr;
    Mob* other = nullptr;
    if (mob && target) {
        if (IsState120650(View(target)->m_state15c0)) {
            other = mob;
        } else if (IsState120650(View(mob)->m_state15c0)) {
            other = target;
            target = mob;
        }
        if (other && target) {
            float height = View(other)->m_body4d8->GetHeight();
            if (height < 0.0f) {
                height = 0.0f;
            } else if (height > 2.0f) {
                height = 2.0f;
            }
            const float spring = height * 2.5f;
            m_hitVelocity110.v = _mm_mul_ps(_mm_sub_ps(m_hitVelocity110.v, _mm_mul_ps(_mm_set1_ps(spring), m_hitOffset100.v)),
                                            _mm_set1_ps(0.56f));
            m_hitOffset100.v = _mm_add_ps(m_hitOffset100.v, m_hitVelocity110.v);
            if (m_word04c && m_hitValue0f4 >= 0.25f) {
                m_word04c = 0;
                StartMobVfx(other, 11);
            }
            Eva::EmVector first = Eva::EmMathConst::vW;
            Eva::EmVector second = Eva::EmMathConst::vW;
            View(other)->m_body4d8->GetBonePosition(&first, 1);
            View(target)->m_body4d8->GetBonePosition(&second, 1);
            Eva::EmVector middle;
            middle.v = _mm_div_ps(_mm_add_ps(first.v, second.v), _mm_set1_ps(2.0f));
            middle.v = _mm_div_ps(_mm_add_ps(middle.v, View(target)->m_center1d60.v), _mm_set1_ps(2.0f));
            const Eva::EmVector& interest = m_camera008->GetInterest();
            middle = Add(interest, Mul(0.3f, Sub(middle, interest)));
            Eva::EmVector shown = Add(middle, m_hitOffset100);
            m_camera008->SetInterest(shown);
            const Eva::EmVector& current = m_camera008->GetPosition();
            Eva::EmVector position = Add(current, Mul(0.3f, Sub(middle, current)));
            if (!sub_1401441c0(&position, &middle, 0x16, nullptr, nullptr)) {
                shown = Add(position, m_hitOffset100);
                m_camera008->SetPosition(shown);
                CopyCamera(m_prevCamera010, m_camera008);
            }
        }
    }
    m_hitViewTime0ec -= dt;
    if (m_hitViewTime0ec <= 0.0f) {
        m_effectFlags0e4 &= ~0x440;
        EndMobVfx(other, 11);
        m_positionBoost0d0 = m_positionRate040 * -0.5f;
        m_positionBoostTime0d4 = 0.0f;
        m_interestBoost0d8 = m_interestRate044 * -0.5f;
        m_interestBoostTime0dc = 0.0f;
    }
}

// View from behind and above the mob that swings from side to side.
void CameraBase::vf52(float dt) {
    Mob* mob = vf35();
    CameraMobView* target = mob ? View(mob)->GetTarget() : nullptr;
    Eva::EmVector interest = Eva::EmMathConst::vW;
    if (mob) {
        CameraMobView* view = View(mob);
        Eva::EmVector center = Eva::EmMathConst::vW;
        if (target) {
            const Eva::EmVector targetCenter = target->m_center1d60;
            view->m_body4d8->GetBonePosition(&center, 4);
            if (LengthSquared(Sub(targetCenter, center)) < 9.0f) {
                interest = Add(Mul(0.5f, Sub(center, targetCenter)), targetCenter);
            } else {
                interest = center;
            }
        } else {
            view->m_body4d8->GetBonePosition(&center, 4);
            interest = center;
        }
        center = Eva::EmMathConst::vW;
        view->m_body4d8->GetBonePosition(&center, 4);
        const float height = view->m_body4d8->GetHeight();
        const float t = Clamp01(m_backViewBlend198);
        m_backViewBlend198 = 0.5f;
        const float rest = 1.0f - t;
        const float size = (rest + 1.0f) * t * height + rest * rest * 0.38f;
        Eva::EmVector dir = view->m_dir1cd0;
        Eva::EmMatrix matrix;
        SetIdentity(&matrix);
        matrix.m[1][1] = 0.9848077f;    // 10 degrees up
        matrix.m[1][2] = -0.17364818f;
        matrix.m[2][1] = 0.17364818f;
        matrix.m[2][2] = 0.9848077f;
        const float angle = (float)m_backViewTurn194 * -0.7853982f;
        RotateMatrixY(&matrix, &matrix, sinf(angle), cosf(angle));
        const __m128 scale = _mm_setr_ps(size, size, size, 1.0f);
        matrix.r[0] = _mm_mul_ps(matrix.r[0], scale);
        matrix.r[1] = _mm_mul_ps(matrix.r[1], scale);
        matrix.r[2] = _mm_mul_ps(matrix.r[2], scale);
        matrix.r[3] = _mm_mul_ps(matrix.r[3], scale);
        Normalize(&dir);
        float distance = view->m_body4d8->GetHeight();
        if (distance < 1.0f) distance = 1.0f;
        if (distance > 1.25f) distance = 1.25f;
        distance += 1.8f;
        dir = Mul(distance, dir);
        Eva::EmVector position = Add(center, Transform(dir, matrix));
        Eva::EmVector from = m_prevCamera010->GetPosition();
        const float spring = view->m_body4d8->GetHeight() * 2.5f * view->m_body4d8->GetSpeed();
        m_backViewVelocity1b0.v = _mm_mul_ps(
            _mm_sub_ps(m_backViewVelocity1b0.v, _mm_mul_ps(_mm_set1_ps(spring), m_backViewOffset1a0.v)), _mm_set1_ps(0.56f));
        m_backViewOffset1a0.v = _mm_add_ps(m_backViewVelocity1b0.v, m_backViewOffset1a0.v);
        position = Add(position, m_backViewOffset1a0);
        interest = Add(interest, m_backViewOffset1a0);
        if (m_word04c && m_backViewBlend198 >= 0.25f) {
            m_word04c = 0;
            StartMobVfx(mob, 11);
        }
        position.y += 0.4f;
        interest.y += 0.4f;
        if (!sub_1401441c0(&from, &position, 0x16, nullptr, nullptr)) {
            m_camera008->SetPosition(position);
            CopyCamera(m_prevCamera010, m_camera008);
        }
        m_camera008->SetInterest(interest);
    }
    m_backViewTime190 -= dt;
    if (m_backViewTime190 <= 0.0f) {
        m_effectFlags0e4 &= ~0x440;
        EndMobVfx(mob, 11);
        vf03(0);
    }
}

// View from behind and above the mob; while its target warps, from the place
// it goes to.
void CameraBase::vf53(float dt) {
    Mob* mob = vf35();
    float speed = 1.0f;
    if (mob) {
        CameraMobView* view = View(mob);
        speed = view->m_body4d8->GetSpeed();
        const Eva::EmVector front = mob->GetDir();
        const Eva::EmVector up = mob->GetUp();
        Eva::EmVector dir = Add(Negate(front), up);
        Normalize(&dir);
        Eva::EmVector position;
        const float distance = GetView(view, &position);
        Eva::EmVector interest = position;
        position.v = _mm_add_ps(position.v, _mm_mul_ps(_mm_set1_ps(distance), dir.v));
        Eva::EmVector warp = Eva::EmMathConst::vW;
        if ((unsigned int)view->m_targetMode2134 <= 1 && view->m_target2020) {
            Mob* target = reinterpret_cast<Mob*>(view->m_target2020);
            if (GetWarpPosition(target, &warp)) {
                interest = warp;
                Eva::EmVector way = Sub(warp, target->GetCenterPos());
                Normalize(&way);
                const float length = sqrtf(LengthSquared(Sub(warp, view->m_pos1a70))) + 1.0f;
                position = Add(interest, Mul(length, Negate(way)));
            }
        }
        if (sub_1401441f0(&position, &interest, 0x16, nullptr, nullptr, nullptr)) {
            m_warpTime1c0 = 0.0f;
        } else {
            m_camera008->SetPosition(position);
            m_camera008->SetInterest(interest);
        }
    }
    m_warpTime1c0 -= speed * dt;
    if (m_warpTime1c0 <= 0.0f) {
        m_effectFlags0e4 &= ~0x1000;
        m_warpTime1c0 = 0.0f;
    }
}

// Looks across the line between two points from the side the given interest is
// on.
void CameraBase::vf57(float dt) {
    if (g_14157f168 && g_14157f168->IsActive()) {
        Mob* mob = nullptr;
        if (g_14157f168) mob = g_14157f168->GetOwnerMob(0);
        if (mob) {
            Eva::EmVector to = m_sideTo210;
            const Eva::EmVector from = m_sideFrom220;
            Eva::EmVector interest = m_sideInterest230;
            const float speed = View(mob)->m_body4d8->GetSpeed();
            Eva::EmVector dir = Sub(to, from);
            const float length = sqrtf(LengthSquared(dir));
            dir = Normalized(dir);
            const Eva::EmVector middle = Add(Mul(length * 0.5f, dir), from);
            Eva::EmVector side = Sub(middle, interest);
            const float sideLength = sqrtf(LengthSquared(side));
            if (sideLength != 0.0f) side.v = _mm_mul_ps(side.v, _mm_set1_ps(1.0f / sideLength));
            if (sideLength < 0.85f) {
                side = Cross(dir, Eva::EmMathConst::vUp);
                Normalize(&side);
            }
            Eva::EmVector position = Add(middle, Mul(length, side));
            if (sub_1401441f0(&position, &interest, 0x16, nullptr, nullptr, nullptr)) {
                m_sideTime204 = 0.0f;
            } else {
                m_camera008->SetPosition(position);
                m_camera008->SetInterest(interest);
            }
            m_sideTime204 -= speed * dt;
            if (m_sideTime204 > 0.0f) return;
        }
    }
    m_effectFlags0e4 &= ~0x100000;
    m_sideTime204 = 0.0f;
    m_sideInterest230 = Eva::EmMathConst::vZero;
    m_sideTo210 = Eva::EmMathConst::vZero;
    m_sideFrom220 = Eva::EmMathConst::vZero;
}

// The same, always from the left and at the middle of the line.
void CameraBase::vf58(float dt) {
    if (g_14157f168 && g_14157f168->IsActive()) {
        Mob* mob = nullptr;
        if (g_14157f168) mob = g_14157f168->GetOwnerMob(0);
        if (mob) {
            Eva::EmVector to = m_sideTo210;
            const Eva::EmVector from = m_sideFrom220;
            const float speed = View(mob)->m_body4d8->GetSpeed();
            Eva::EmVector dir = Sub(to, from);
            const float length = sqrtf(LengthSquared(dir));
            const Eva::EmVector unit = Normalized(dir);
            dir = unit;
            const Eva::EmVector middle = Add(Mul(length * 0.5f, dir), from);
            Eva::EmVector interest = middle;
            Eva::EmVector side = Cross(Negate(dir), Eva::EmMathConst::vUp);
            side = Normalized(side);
            Eva::EmVector position = Add(middle, Mul(length, side));
            if (sub_1401441f0(&position, &interest, 0x16, nullptr, nullptr, nullptr)) {
                m_sideTime204 = 0.0f;
            } else {
                m_camera008->SetPosition(position);
                m_camera008->SetInterest(interest);
            }
            m_sideTime204 -= speed * dt;
            if (m_sideTime204 > 0.0f) return;
        }
    }
    m_effectFlags0e4 &= ~0x1000000;
    m_sideTime204 = 0.0f;
    m_sideTo210 = Eva::EmMathConst::vZero;
    m_sideFrom220 = Eva::EmMathConst::vZero;
}

// m_actionFlags324
enum CameraActionFlag {
    kActionAtMob = 1,
    kActionAtTarget = 2,
    kActionAtMiddle = 4,
    kActionFacing = 0x10,       // along the direction of the mob or target above
    kActionToTarget = 0x20,
    kActionFromTarget = 0x40,
};

// Fixed camera started by an action: placed once, at an offset from a bone.
void CameraBase::vf59(float dt) {
    Mob* mob = vf35();
    Mob* target = nullptr;
    float speed = 1.0f;
    if (mob) {
        speed = View(mob)->m_body4d8->GetSpeed();
        target = reinterpret_cast<Mob*>(View(mob)->GetTarget());
    }
    if (!m_actionStarted318) {
        m_actionStarted318 = 1;
        Eva::EmVector center = Eva::EmMathConst::vZero;
        Eva::EmVector dir = Eva::EmMathConst::vZ;
        if (mob) {
            center = View(mob)->m_pos1a70;
            center.y += View(mob)->m_centerHeight2fc;
            dir = mob->GetDir();
        }
        if (m_actionFlags324 & kActionAtMob) {
            if (mob && View(mob)->m_body4d8) View(mob)->m_body4d8->GetBonePosition(&center, m_actionBone328);
        } else if (m_actionFlags324 & kActionAtTarget) {
            if (target && View(target)->m_body4d8) View(target)->m_body4d8->GetBonePosition(&center, m_actionBone328);
        } else if (m_actionFlags324 & kActionAtMiddle) {
            if (mob && target) {
                const Eva::EmVector middle = Add(View(mob)->m_pos1a70, Mul(0.5f, Sub(View(target)->m_pos1a70, View(mob)->m_pos1a70)));
                center.x = middle.x;
                center.z = middle.z;
                center.w = middle.w;
                center.y = middle.y + View(mob)->m_centerHeight2fc;
            }
        }
        if (m_actionFlags324 & kActionFacing) {
            if (m_actionFlags324 & kActionAtMob) {
                if (mob) dir = mob->GetDir();
            } else if (m_actionFlags324 & kActionAtTarget) {
                if (target) dir = target->GetDir();
            }
        } else if (m_actionFlags324 & (kActionToTarget | kActionFromTarget)) {
            if (mob && target) {
                if (m_actionFlags324 & kActionToTarget) {
                    dir = Sub(View(target)->m_pos1a70, View(mob)->m_pos1a70);
                } else if (m_actionFlags324 & kActionFromTarget) {
                    dir = Sub(View(mob)->m_pos1a70, View(target)->m_pos1a70);
                }
                Normalize(&dir);
            }
        }
        const Eva::EmVector& zero = Eva::EmMathConst::vZero;
        if (zero.x == m_actionOffset330.x && zero.y == m_actionOffset330.y && zero.z == m_actionOffset330.z &&
            zero.w == m_actionOffset330.w) {
            m_actionOffset330.z = 0.5f;
        }
        // The turn from +z to the direction, from the half vector.
        const Eva::EmVector& forward = Eva::EmMathConst::vZ;
        Eva::EmVector half = Add(forward, dir);
        Normalize(&half);
        Eva::EmQuat turn;
        turn.v = _mm_setr_ps(forward.y * half.z - forward.z * half.y, forward.z * half.x - forward.x * half.z,
                             forward.x * half.y - forward.y * half.x,
                             forward.x * half.x + forward.y * half.y + forward.z * half.z);
        Eva::EmQuat offset;
        offset.v = _mm_setr_ps(m_actionOffset330.x, m_actionOffset330.y, m_actionOffset330.z, 0.0f);
        Eva::EmQuat inverse;
        inverse.v = _mm_setr_ps(-turn.x, -turn.y, -turn.z, turn.w);
        offset = *MultiplyQuat(&turn, &offset);
        offset = *MultiplyQuat(&offset, &inverse);
        Eva::EmVector from = center;
        Eva::EmVector to;
        to.v = _mm_add_ps(center.v, offset.v);
        Eva::EmVector way = Sub(to, from);
        const float length = sqrtf(LengthSquared(way));
        if (length < 0.5f) {
            if (length != 0.0f) way.v = _mm_mul_ps(way.v, _mm_set1_ps(1.0f / length));
            to = Add(Mul(0.5f, way), from);
        }
        float fraction;
        if (CastSphere(0.2f, &from, &to, 0x16, nullptr, nullptr, &fraction)) {
            way = Sub(to, from);
            to = Add(Mul(fraction, way), from);
            Normalize(&way);
            to = Sub(to, Mul(0.2f, way));
        }
        m_actionPosition340 = to;
        m_actionInterest350 = from;
    }
    m_camera008->SetPosition(m_actionPosition340);
    m_camera008->SetInterest(m_actionInterest350);
    if (!m_actionEndless31c) {
        m_actionTime320 -= speed * dt;
        if (m_actionTime320 <= 0.0f) {
            m_effectFlags0e4 &= ~0x2000000;
            m_actionTime320 = 0.0f;
        }
    }
}

// The slot follows m_effectFlags0e4: the bit of an effect is 1 << effect.
enum CameraEffect {
    kEffectShakeWeak = 0,
    kEffectShakeMiddle = 1,
    kEffectShakeStrong = 2,
    kEffectHitView = 6,
    kEffectFixedView = 7,
    kEffectThrowView = 8,
    kEffectBackView = 10,
    kEffectEnd = 11,
    kEffectWarpView = 12,
    kEffectThrowViewBehind = 13,
    kEffectShakeWeak2 = 14,
    kEffectShakeStrong2 = 15,
    kEffectFrontView = 17,
    kEffectBehindView = 18,
    kEffectBehindTarget = 19,
    kEffectSideView = 20,
    kEffectSwayWeak = 21,
    kEffectSwayMiddle = 22,
    kEffectSwayStrong = 23,
    kEffectSideViewPair = 24,
    kEffectAction = 25,
    kEffectLinkedMob = 27,
    kEffectSkill = 28,
    kEffectSkillFull = 29,
    kEffectSkillSlow = 30,
};

static __forceinline int IsLeftOf(const CameraMobView* mob, Eva::EmCamera* camera) {
    const Eva::EmVector position = mob->m_pos1a70;
    const Eva::EmVector front = Add(position, mob->m_dir1cd0);
    const Eva::EmVector& eye = camera->GetPosition();
    return (eye.z - position.z) * (front.x - position.x) - (front.z - position.z) * (eye.x - position.x) < 0.0f;
}
static inline int IsManagerActive() { return g_14157f168 && g_14157f168->IsActive(); }

void CameraBase::vf04(int effect, float time, int flags, const CameraActionParam* action, const CameraFixedView* view) {
    if (!(time > 0.0f && g_1415681c0)) {
        m_mobIndex2f4 = -1;
        m_effectFlags0e4 &= ~(1 << effect);
        m_inputTime2f0 = 0.0f;
        return;
    }
    CameraMobManager* manager = g_14157f168;
    Mob* mob = vf35();
    switch (effect) {
    case kEffectShakeWeak:
    case kEffectShakeWeak2:
        m_shakeTime0e8 = time;
        if (mob) View(mob)->m_command4e8->ShakeWeak(time, 0);
        break;
    case kEffectShakeMiddle:
        m_shakeTime0e8 = time;
        if (mob) View(mob)->m_command4e8->ShakeMiddle(time, 0);
        break;
    case kEffectShakeStrong:
    case kEffectShakeStrong2:
        m_shakeTime0e8 = time;
        if (mob) View(mob)->m_command4e8->ShakeStrong(time, 0);
        break;
    case kEffectSwayWeak:
        m_shakeTime0e8 = time;
        m_sway240.Reset();
        if (mob) View(mob)->m_command4e8->ShakeWeak(time, 0);
        break;
    case kEffectSwayMiddle:
        m_shakeTime0e8 = time;
        m_sway240.Reset();
        if (mob) View(mob)->m_command4e8->ShakeMiddle(time, 0);
        break;
    case kEffectSwayStrong:
        m_shakeTime0e8 = time;
        m_sway240.Reset();
        if (mob) View(mob)->m_command4e8->ShakeStrong(time, 0);
        break;
    case kEffectSkill:
    case kEffectSkillFull:
    case kEffectSkillSlow: {
        if (!manager->GetMob()) {
            m_effectFlags0e4 &= ~(1 << effect);
            return;
        }
        Mob* shown = reinterpret_cast<Mob*>(manager->GetMob());
        if (mob) StopSkillEffect(mob, effect);
        m_skillMob2d0 = shown;
        m_skillData2e0 = GetSkillCamera(View(m_skillMob2d0)->m_skillCamera0c8, g_141568308->GetTable());
        m_skillType2e8 = effect;
        if (!m_skillData2e0 || !View(m_skillMob2d0)->m_body4d8) {
            m_effectFlags0e4 &= ~(1 << effect);
            return;
        }
        LoadSkillCamera();
        Eva::EmVector& bone = m_skillCenter2a0;
        bone = m_skillMob2d0->GetPos();
        if (m_skillBone2d8 != 0x18) {
            View(m_skillMob2d0)->m_body4d8->GetBonePosition(&bone, m_skillBone2d8);
        }
        Eva::EmMatrix matrix;
        SetRotationY(&matrix, View(m_skillMob2d0)->m_yaw1cb0);
        Eva::EmVector center = bone;
        Eva::EmVector position = Add(bone, Transform(m_skillPositionOffset280, matrix));
        Eva::EmVector hit;
        if (sub_1401441c0(&position, &center, 0x16, &hit, nullptr)) position = hit;
        m_skillPosition2b0 = position;
        m_camera008->SetPosition(m_skillPosition2b0);
        m_skillInterest2c0 = Add(bone, Transform(m_skillInterestOffset290, matrix));
        if (IsVectorNear(&m_camera008->GetPosition(), &m_skillInterest2c0, 1.1920929e-07f)) {
            m_skillInterest2c0 = Add(Eva::EmMathConst::vX, Add(m_skillInterestOffset290, bone));
        }
        m_camera008->SetInterest(m_skillInterest2c0);
        break;
    }
    case kEffectHitView:
        m_hitViewTime0ec = time;
        m_word0f0 = 1;
        m_hitValue0f4 = 0.0f;
        m_hitOffset100 = Eva::EmMathConst::vW;
        m_hitVelocity110 = Eva::EmMathConst::vW;
        if (mob) {
            if (IsLeftOf(View(mob), m_camera008)) m_word0f0 = -1;
            m_hitVelocity110.x = m_random018.GetFlt();
            m_hitVelocity110.y = m_random018.GetFlt();
            m_hitVelocity110.z = m_random018.GetFlt();
            NormalizeVector(&m_hitVelocity110);
            m_hitVelocity110.w = 1.0f;
        }
        break;
    case kEffectFixedView:
        if (!view) return;
        m_fixedTime120 = time;
        if (view->GetKind() == 1 && view->IsRunning() == 1) {
            m_fixedAll124 = 1;
            m_fixedPosition130 = view->m_position10;
            m_fixedInterest140 = view->m_interest20;
            m_fixedUp150 = view->m_up30;
            m_fixedRoll160 = view->m_roll40;
            m_fixedFovY164 = view->m_fovY44;
            m_fixedAspect168 = view->m_aspect48;
            m_fixedNearClip16c = view->m_nearClip4c;
            m_fixedFarClip170 = view->m_farClip50;
        } else {
            m_fixedAll124 = 0;
            m_fixedPosition130 = m_camera008->GetPosition();
            m_fixedInterest140 = m_camera008->GetInterest();
        }
        break;
    case kEffectThrowView:
        m_throwTime174 = time;
        if (mob) {
            m_throwPosition180 = Eva::EmMathConst::vZero;
            const CameraMobView* target = View(mob)->GetTarget();
            if (target && (View(mob)->m_flags54 & 0x30) && View(mob)->m_pos1a70.y > target->m_pos1a70.y) {
                const float height = View(mob)->m_body4d8->GetHeight();
                const Eva::EmVector offset = Mul(height, g_throwOffset);
                Eva::EmMatrix matrix;
                View(mob)->m_body4d8->GetBoneMatrix(&matrix, 0x18);
                m_throwPosition180 = Transform(offset, matrix);
            }
        }
        break;
    case kEffectThrowViewBehind:
        m_throwTime174 = time;
        m_throwPosition180 = Eva::EmMathConst::vZero;
        break;
    case kEffectBackView:
        m_backViewTime190 = time;
        m_backViewTurn194 = 1;
        m_backViewBlend198 = 0.0f;
        m_backViewOffset1a0 = Eva::EmMathConst::vW;
        m_backViewVelocity1b0 = Eva::EmMathConst::vW;
        if (mob) {
            if (IsLeftOf(View(mob), m_camera008)) m_backViewTurn194 = -1;
            Mob* shown = vf35();
            if (shown) {
                const CameraMobView* target = View(shown)->GetTarget();
                if (target) {
                    m_backViewVelocity1b0 = target->m_vector1d70;
                    NormalizeVector(&m_backViewVelocity1b0);
                } else {
                    m_backViewVelocity1b0 = View(shown)->m_dir1cd0;
                    NormalizeVector(&m_backViewVelocity1b0);
                }
            }
        }
        break;
    case kEffectWarpView:
        m_warpTime1c0 = time;
        break;
    case kEffectFrontView:
        m_frontTime1c4 = time;
        break;
    case kEffectBehindView:
        m_behindTime1c8 = time;
        m_follow1d0.Reset();
        break;
    case kEffectBehindTarget:
        m_behindTargetTime200 = time;
        break;
    case kEffectSideView: {
        if (!sub_14009cba0() || !g_14157f168) return;
        CameraMobManager* mobs = g_14157f168;
        Mob* first = mobs->GetOwnerMob(0);
        Mob* second = mobs->GetOwnerMob(1);
        Mob* other = mobs->GetOtherMob();
        if (!first || !second || !other) return;
        m_sideTo210 = first->GetCenterPos();
        m_sideFrom220 = second->GetCenterPos();
        m_sideInterest230 = other->GetCenterPos();
        m_sideTime204 = time;
        break;
    }
    case kEffectSideViewPair: {
        if (!IsManagerActive() || !g_14157f168) return;
        CameraMobManager* mobs = g_14157f168;
        Mob* first = mobs->GetOwnerMob(0);
        Mob* second = mobs->GetOwnerMob(1);
        if (!first || !second) return;
        m_sideTo210 = first->GetCenterPos();
        m_sideFrom220 = second->GetCenterPos();
        m_sideTime204 = time;
        break;
    }
    case kEffectAction:
        if (!action) return;
        m_actionStarted318 = 0;
        m_actionTime320 = time;
        m_actionFlags324 = action->m_flags08;
        m_actionBone328 = action->m_bone0c;
        m_actionOffset330.x = action->m_offset10[0];
        m_actionOffset330.y = action->m_offset10[1];
        m_actionOffset330.z = action->m_offset10[2];
        m_actionPosition340 = Eva::EmMathConst::vZero;
        m_actionInterest350 = Eva::EmMathConst::vZero;
        m_word360 = 0;
        m_actionEndless31c = (flags & 0x800) ? 1 : 0;
        if (flags & 0x80) m_word360 = 1;
        break;
    case kEffectLinkedMob: {
        Mob* shown = vf35();
        if (!shown || !View(shown)->m_link1e20) return;
        m_mobIndex2f4 = View(View(shown)->m_link1e20)->m_index44;
        break;
    }
    case kEffectEnd:
        return;
    }
    // Only one shake runs at a time.
    switch (effect) {
    case kEffectShakeWeak:
    case kEffectShakeMiddle:
    case kEffectShakeStrong:
    case kEffectShakeWeak2:
    case kEffectShakeStrong2:
    case kEffectSwayWeak:
    case kEffectSwayMiddle:
    case kEffectSwayStrong:
        m_effectFlags0e4 &= 0xff1f3ff8;
        break;
    }
    m_word04c = 1;
    m_flags0e0 = flags;
    m_effectFlags0e4 |= 1 << effect;
    m_inputTime2f0 = 0.0f;
}

// While the mob faces its target from the other side of the view, puts the
// camera beside the line given by m_targetOffset300, at the same distance.
void CameraBase::vf21() {
    if (!m_word2fc) return;
    Eva::EmVector position = m_camera008->GetPosition();
    const Eva::EmVector interest = m_camera008->GetInterest();
    const Eva::EmVector up = m_camera008->GetUpVector();
    Eva::EmVector dir = Eva::EmMathConst::vX;
    if (g_14157f168) {
        CameraSlot* slot = g_14157f168->GetSlot(0);
        if (slot) {
            Eva::EmCamera* camera = slot->GetCamera();
            if (camera) {
                const Eva::EmVector& shown = camera->GetInterest();
                dir = Sub(camera->GetPosition(), shown);
            }
        }
    }
    dir.y = 0.0f;
    Normalize(&dir);
    Eva::EmVector side = Cross(dir, up);
    Eva::EmVector way = Eva::EmMathConst::vX;
    CameraMobView* mob = View(vf35());
    if (!mob) return;
    const CameraMobView* target = mob->GetTarget();
    if (target) {
        way = Sub(mob->m_pos1a70, target->m_pos1a70);
    } else {
        Eva::EmMatrix matrix;
        SetRotationY(&matrix, mob->m_yaw1cb0);
        way = Transform(way, matrix);
    }
    way.y = 0.0f;
    Normalize(&way);
    if (way.x * side.x + way.y * side.y + way.z * side.z > 0.0f) return;

    Eva::EmVector back = Sub(position, interest);
    dir = back;
    dir.y = 0.0f;
    Normalize(&dir);
    side = Cross(dir, up);
    way = m_targetOffset300;
    way.y = 0.0f;
    Normalize(&way);
    const float distance = sqrtf(LengthSquared(back));
    float sign = 1.0f;
    float dot = way.x * side.x + way.y * side.y + way.z * side.z;
    if (Abs(dot) < 0.5f) {
        sign = -1.0f;
        dot = -dot;
    }
    way = Eva::EmVector(side.x * dot - way.x, side.y * dot - way.y, side.z * dot - way.z, 0.0f);
    Normalize(&way);
    const Eva::EmVector moved = Add(Mul(distance, Mul(sign, way)), interest);
    position.x = moved.x;
    position.z = moved.z;
    position.w = moved.w;
    m_camera008->SetPosition(position);
}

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
