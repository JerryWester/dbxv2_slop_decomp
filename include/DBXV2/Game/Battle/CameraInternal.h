#pragma once
// What the battle camera sources share: partial views of other classes and
// vector helpers. Only for the Camera*.cpp files.
#include "Game/Battle/CameraBase.h"
#include "Game/Battle/Mob.h"
#include "Eva/EmDrawContext.h"
#include "Eva/Skeleton.h"
#include <math.h>

struct EventCameraRequestOwner;
extern EventCameraRequestOwner* g_14157f5b8;
void sub_1402d1160(EventCameraRequestOwner* owner, int a, int b, int c, int d);  // sets the fog (GUESS)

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
    unsigned char unk0000[0x24];
    unsigned int m_flags24;
    unsigned char unk0028[0x7c - 0x28];
    CameraLocalPlayer m_player7c;
    unsigned char unk0080[0x3954 - 0x80];
    float m_nearClip3954;
    float m_farClip3958;
    float m_fovY395c;
    unsigned char unk3960[0x3a58 - 0x3960];
    Mob* m_mobs3a58[14];
    unsigned char unk3ac8[0x6f28 - 0x3ac8];
    int m_word6f28;
    unsigned char unk6f2c[0xf3f8 - 0x6f2c];
    struct CameraStageViews* m_stageViewsf3f8;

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
    virtual int GetPartBone(int part);                          // slot 65 (GUESS: name)
    virtual void GetBonePosition(Eva::EmVector* out, int bone);  // slot 66
    virtual void GetPartPosition(Eva::EmVector* out, int bone);  // slot 67 (GUESS: name)
    virtual void GetBoneRotation(Eva::EmQuat* out, int bone);   // slot 68 (GUESS: name)
    virtual void v69();
    virtual void GetBoneScale(Eva::EmVector* out, int bone);    // slot 70 (GUESS: name)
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
    virtual const Eva::EmVector* GetFlatOffset();  // slot 82 (GUESS: name)
    virtual void v83();
    virtual float GetSpeed();   // slot 84
    virtual void v85();
    virtual void v86();
    virtual void v87();
    virtual void v88();
    virtual int GetSkillOwner();    // slot 89 (GUESS: name); index of a player or -1
    virtual int GetSkillSlot();     // slot 90 (GUESS: name)
    virtual void v91();
    virtual void v92();
    virtual void v93();
    virtual void v94();
    virtual void v95();
    virtual void v96();
    virtual float GetCameraScale();  // slot 97 (GUESS: name)
    virtual float GetHeight();  // slot 98
    virtual float GetScale();   // slot 99
    virtual void v100();
    virtual float GetBaseHeight();   // slot 101 (GUESS: name)
    virtual void v102();
    virtual int IsScaled();        // slot 103 (GUESS: name)
    virtual void v104();
    virtual void v105();
    virtual int IsPartScaled(int part);  // slot 106 (GUESS: name)
    virtual void v107();
    virtual void v108();
    virtual void v109();
    virtual void v110();
    virtual void v111();
    virtual void v112();
    virtual void v113();
    virtual void v114();
    virtual void v115();
    virtual void v116();
    virtual void v117();
    virtual void v118();
    virtual void v119();
    virtual void v120();
    virtual void v121();
    virtual void v122();
    virtual void v123();
    virtual void v124();
    virtual void v125();
    virtual void v126();
    virtual void v127();
    virtual void v128();
    virtual void v129();
    virtual void v130();
    virtual void v131();
    virtual void v132();
    virtual void v133();
    virtual void v134();
    virtual void v135();
    virtual void v136();
    virtual void v137();
    virtual void v138();
    virtual void v139();
    virtual void v140();
    virtual void v141();
    virtual void v142();
    virtual void v143();
    virtual void v144();
    virtual void v145();
    virtual void v146();
    virtual void v147();
    virtual void v148();
    virtual void v149();
    virtual void v150();
    virtual void v151();
    virtual void v152();
    virtual void v153();
    virtual void v154();
    virtual void v155();
    virtual void v156();
    virtual void v157();
    virtual void v158();
    virtual void v159();
    virtual void v160();
    virtual void v161();
    virtual short GetBodySize();    // slot 162 (GUESS: name)
    virtual void v163();
    virtual void v164();
    virtual void v165();
    virtual void v166();
    virtual Eva::Skeleton* GetSkeleton();  // slot 167
};
struct CameraMobView {
    unsigned char unk0000[0x44];
    int m_index44;
    unsigned char unk0048[0x54 - 0x48];
    unsigned int m_flags54;            // 0x2000 stops the camera effects
    unsigned char unk0058[0x78 - 0x58];
    unsigned int m_flags78;            // 0x10: no camera input while the screen is faded
    unsigned char unk007c[0xb0 - 0x7c];
    unsigned int m_flags0b0;           // 0x10: the camera looks at m_viewKind22ec
    unsigned char unk00b4[0xbc - 0xb4];
    int m_charaId0bc;
    unsigned char unk00c0[8];
    int m_skillCamera0c8;              // camera data ids (GUESS: name)
    int m_camera0cc;
    int m_camera0d0;
    int m_camera0d4;
    unsigned char unk00d8[0x2fc - 0xd8];
    float m_centerHeight2fc;
    unsigned char unk0300[0x400 - 0x300];
    Eva::EmVector m_vector400;
    unsigned char unk0410[0x430 - 0x410];
    Eva::EmVector m_vector430;
    unsigned char unk0440[0x4d8 - 0x440];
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
    unsigned char unk1e28[0x1e8c - 0x1e28];
    int m_comboCount1e8c;
    unsigned char unk1e90[0x1fd0 - 0x1e90];
    unsigned char m_lookObject1fd0[0x2020 - 0x1fd0];  // CameraLookObject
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
// Distances and rates for one distance to the target.
struct CameraViewKind {
    float distanceRate00;
    float angle04;             // degrees
    float height08;
};
struct CameraViewSet {
    float distance00;          // to the target; the sets are blended between their distances
    float interestRate04;
    float turnRate08;
    float followRate0c;
    float heightRate10;
    float fovY14;              // degrees
    float height18;            // as distance00, for the difference in height
    float distanceBelow1c;
    float pitchUp20;           // degrees
    float distanceAbove24;
    float pitchDown28;
    CameraViewKind kinds2c[7];
};
struct CameraSkillData {
    int m_id000;
    CameraViewSet m_near004;
    CameraViewSet m_far084;
    CameraSkillEntry m_common104;
    CameraSkillEntry m_steps128[3];
};

void RotateMatrixY(Eva::EmMatrix* out, const Eva::EmMatrix* matrix, float s, float c);  // sub_140077b90

// Shakes the pad (GUESS); index 0 to 2 by strength.
struct CameraCommandState {
    unsigned char unk00[0x4c];
    int m_kind4c;
};
struct CameraCommand {
    unsigned char unk000[0xd48];
    unsigned __int64 m_padD48;
    unsigned char unkd50[0xda8 - 0xd50];
    CameraCommandState* m_stateDa8;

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
    CameraFixedView();                    // 0x1400ba680
    ~CameraFixedView();                   // empty, 0x14001f580
    void Reset();                         // 0x1400ba6d0
    void Capture(Eva::EmCamera* camera);  // 0x1400ba750
    void Update(float dt);                // 0x1400ba800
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
    void* unk00;
    void* m_system08;  // holds the ten cameras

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
// Without the height.
static inline Eva::EmVector Flat(const Eva::EmVector& v) {
    Eva::EmVector r;
    r.x = v.x;
    r.y = 0.0f;
    r.z = v.z;
    r.w = v.w;
    return r;
}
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

// Turns a direction; the matrix' translation is not used.
static inline Eva::EmVector TransformNormal(Eva::EmVector v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]),
                                _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}
static inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float Length(const Eva::EmVector& v) { return sqrtf(LengthSquared(v)); }
static inline int IsInfinite(float value) {
    const unsigned int bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7fffffff) == 0x7f800000;
}
static inline bool IsNan(float value) {
    const unsigned int bits = *reinterpret_cast<unsigned int*>(&value);
    const bool mantissa = (bits & 0x7fffff) != 0;
    const bool exponent = (bits & 0x7f800000) == 0x7f800000;
    return mantissa & exponent;
}
static inline float ZeroIfInvalid(float value) {
    if (IsInfinite(value)) value = 0.0f;
    if (IsNan(value)) value = 0.0f;
    return value;
}
static inline float Min(float a, float b) { return a < b ? a : b; }
static inline float Max(float a, float b) { return a > b ? a : b; }
static inline float Clamp(float value, float low, float high) {
    return value < low ? low : (high < value ? high : value);
}
// From a to b, with t held between 0 and 1.
static inline float Blend(float a, float b, float t) {
    if (t <= 0.0f) return a;
    if (t >= 1.0f) return b;
    return (b - a) * t + a;
}
static inline float BlendRef(const float& a, const float& b, float t) {
    if (t <= 0.0f) return a;
    if (t >= 1.0f) return b;
    return (b - a) * t + a;
}

static inline Eva::EmVector Lerp(const Eva::EmVector& a, const Eva::EmVector& b, float t) {
    Eva::EmVector r;
    r.v = _mm_add_ps(a.v, _mm_mul_ps(_mm_set1_ps(t), _mm_sub_ps(b.v, a.v)));
    return r;
}

static const float kDegToRad = 0.01745329238474369f;

// Mob +0x1fd0: what the mob looks at in place of its target. Names are GUESSES.
struct CameraLookObject {
    void* GetFirst();                    // 0x14010f260
    Eva::EmVector GetFirstPosition();    // 0x14010f2d0
    void* GetSecond();                   // 0x14010f310
    Eva::EmVector GetSecondPosition();   // 0x14010f360
    void* GetThird();                    // 0x14010f420
    Eva::EmVector GetThirdPosition();    // 0x14010f440
};
static inline CameraLookObject* GetLookObject(Mob* mob) {
    return reinterpret_cast<CameraLookObject*>(View(mob)->m_lookObject1fd0);
}

// What a ray hit, filled by the physics library.
struct CameraRayBody {
    void Reset() {
        m_body00 = 0xffffff;
        m_key04 = 0xffff;
        m_unk08 = -1;
        m_surface0c = 0;
        m_unk18 = nullptr;
        m_unk10 = -1;
    }
    unsigned int m_body00;
    unsigned short m_key04;
    int m_unk08;
    int m_surface0c;  // kind of ground
    int m_unk10;
    void* m_unk18;
};
struct CameraRayHit;
int GetHitSurface(const CameraRayHit* hit);  // 0x1402df4a0 (GUESS: name); kind of ground
struct CameraRayHit {
    CameraRayHit() : m_unk68(nullptr) {
        m_pos00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
        m_bodies28[0].Reset();
        m_bodies28[1].Reset();
    }
    Eva::EmVector m_pos00;
    Eva::EmVector m_normal10;
    float m_fraction20;
    CameraRayBody m_bodies28[2];
    void* m_unk68;
};

int GetBacId(Mob* mob);           // 0x140120030 (GUESS: name)
int IsBacFrom300(Mob* mob);       // 0x1401204f0 (GUESS: name)
int IsState51Or52(Mob* mob);      // 0x140120bd0 (GUESS: name)

// Sphere tests against the stage. All move the end point to where the sphere stops.
int StopAtWall(const Eva::EmVector* from, Eva::EmVector* to, Eva::EmVector* normal, float radius);  // 0x1400ba030
int StopAtWall(const Eva::EmVector* from, Eva::EmVector* to, float radius);     // 0x1400ba0b0
int StopAtHit(const Eva::EmVector* from, Eva::EmVector* to, Eva::EmVector* normal, float radius);   // 0x1400ba600
int StopAtHit(const Eva::EmVector* from, Eva::EmVector* to, float radius);      // 0x1400ba640
void ApplyCameraView(void* view, Eva::EmCamera* camera);  // 0x1400ba750, CameraFixedView::Capture

void GetAxisAngle(const Eva::EmQuat* q, Eva::EmVector* axis, float* angle);     // 0x140279130 (GUESS: name)
void InvertMatrix(Eva::EmMatrix* out, const Eva::EmMatrix* matrix);             // 0x140096320
void SetRotationAxis(Eva::EmMatrix* out, const Eva::EmVector* axis, float s, float c);  // 0x140096ce0

// The player's input for the camera.
struct CameraStick {
    unsigned char unk000[0x110];
    Eva::EmVector m_stick110;
};

// Drv::Mouse::Input as used here: the movement follows the position.
struct CameraMouse {
    int m_x00;
    int m_y04;
    int m_moveX08;
    int m_moveY0c;
};

void MatrixFromQuat(Eva::EmMatrix* out, const Eva::EmQuat* q);                  // 0x140096e50 (GUESS: name)
Eva::EmQuat* MultiplyQuat(Eva::EmQuat* a, const Eva::EmQuat* b);                // 0x140098350, in CameraBase.cpp

static inline Eva::EmVector TransformPoint(Eva::EmVector v, const Eva::EmMatrix& m) {
    Eva::EmVector r = TransformNormal(v, m);
    r.v = _mm_add_ps(r.v, m.r[3]);
    return r;
}

// Normalize with the parts read into locals first.
static inline void NormalizeParts(Eva::EmVector* v) {
    const float x = v->x, y = v->y, z = v->z;
    const float length = sqrtf(y * y + x * x + z * z);
    if (length != 0.0f) v->v = _mm_mul_ps(_mm_set1_ps(1.0f / length), v->v);
}

// The product with an angle that is known when compiling is not rounded to a float.
static inline void SetRotationYDegrees(Eva::EmMatrix* m, float degrees) {
    const float s = sinf(degrees * kDegToRad);
    const float c = cosf(degrees * kDegToRad);
    *m = Eva::EmMathConst::mIdentity;
    m->m[0][0] = c;
    m->m[0][2] = -s;
    m->m[2][0] = s;
    m->m[2][2] = c;
}

static __forceinline void RotationAxis(Eva::EmMatrix* out, const Eva::EmVector* axis, float angle) {
    const float s = sinf(angle);
    const float c = cosf(angle);
    SetRotationAxis(out, axis, s, c);
}

// The first is nearer than the limit to the second in x, y and z.
static __forceinline int IsSamePoint(const Eva::EmVector& a, const Eva::EmVector& b, float limit) {
    Eva::EmVector first;
    first.x = a.x;
    first.y = a.y;
    first.z = a.z;
    first.w = 0.0f;
    Eva::EmVector second;
    second.x = b.x;
    second.y = b.y;
    second.z = b.z;
    second.w = 0.0f;
    return IsNear(first, second, limit);
}

// Where a distance is between those of the two sets.
static __forceinline void SetBlend(float* blend, float value, const float& nearest, const float& farthest) {
    if (value <= nearest) {
        *blend = 0.0f;
    } else if (value >= farthest) {
        *blend = 1.0f;
    } else {
        float range = farthest - nearest;
        if (range <= 0.0f) range = value;
        *blend = (value - nearest) / range;
        if (IsInfinite(*blend)) *blend = 0.0f;
        if (IsNan(*blend)) *blend = 0.0f;
    }
}

// A target up to 5 above is moved towards the subject's height, all the way up to 1.
void LowerTarget(float height, float* target);  // 0x1400a3070, in CameraDefault.cpp
}}}
