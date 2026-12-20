#include "Game/Battle/MobShareStateDownRecovery.h"

#include <cmath>

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Recovery actions (GUESS: names).
enum RecoveryBac {
    BAC_RECOVER_STAND = 0x55,
    BAC_RECOVER_FRONT = 0x56,
    BAC_RECOVER_BACK = 0x57,
    BAC_RECOVER_LEFT = 0x58,
    BAC_RECOVER_RIGHT = 0x59,
    BAC_RECOVER_BUTTON = 0x5a,
    BAC_RECOVER_AIR = 0x5b,
    BAC_RECOVER_AIR_FACE_DOWN = 0x5c,
    BAC_RECOVER_BACK_HIGH = 0xc7,
};

struct RecoveryCamera {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual int vf25();  // +0xc8
    void Func0A2040();   // sub_1400a2040
};
struct RecoveryCameraManager {
    RecoveryCamera* GetCamera(int index);        // sub_1400b9ec0
    void Func0B8C70(int index, const int* arg);  // 0x1400b8c70
};

extern "C" {
extern RecoveryCameraManager* g_cameraManager;  // 0x14157f168

int IsMobRemote(Mob* mob);                                                     // 0x1400d02d0
int MobIsCameraOwner(Mob* mob);                                                // 0x1400d0230 (GUESS: name)
void MobPlayAction(Mob* mob, int bacId);                                       // 0x1400c3be0
Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* outPos);               // 0x1400c8550
int MobCheckTransformReset(Mob* mob, float value);                             // 0x1400d00c0
void MobSetGrounded(Mob* mob);                                                 // 0x1400d0ed0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);              // 0x1400d8e90
void MobSetAirborne(Mob* mob);                                                 // 0x1400da800
void MobSetPitch(Mob* mob, float pitch, int flag);                             // 0x1400e7950
void MobScaleVelocity(Mob* mob, Eva::EmVector* velocity, float scale);         // 0x1400cea50 (GUESS: name)
Eva::EmVector* MobGetMoveInputDir(Eva::EmVector* outDir, Mob* mob);            // 0x14011f340
int ClassifyRelativeDir4(const Eva::EmVector* dir, const Eva::EmVector* ref);  // 0x140278bd0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline float LengthSq(const Eva::EmVector& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }
inline Eva::EmVector RotateY(const Eva::EmVector& v, float angle) {
    float c = cosf(angle);
    float s = sinf(angle);
    Eva::EmMatrix m;
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.m[0][0] = c;
    m.m[0][2] = -s;
    m.m[2][0] = s;
    m.m[2][2] = c;
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}
inline Mob* GetLockTarget(Mob* mob) {
    return MobField<unsigned int>(mob, 0x2134) <= 1 ? MobField<Mob*>(mob, 0x2020) : nullptr;
}

const float kMoveThresholdSq = 0.6f;
const float kHalfPi = 1.5707964f;

}  // namespace

// 0x140129760
void MobShareStateDownRecovery::OnEnter() {
    MobStateShareBase::OnEnter();

    bool timed = false;
    if (MobField<float>(m_mob08, 0x286c) > 0.0f) {
        timed = true;
        RecoveryCameraManager* manager = g_cameraManager;
        if (manager != nullptr) {
            RecoveryCamera* camera = manager->GetCamera(0);
            if (camera != nullptr && camera->vf25() && MobIsCameraOwner(m_mob08)) {
                camera->Func0A2040();
                int arg = 0;
                manager->Func0B8C70(0, &arg);
            }
        }
    }
    if (IsRemoteControlled(m_mob08)) {
        return;
    }

    Eva::EmVector input;
    {
        Eva::EmVector tmp;
        input = *MobGetMoveInputDir(&tmp, m_mob08);
    }
    Eva::EmVector dir;
    int bac;
    if (MobField<float>(m_mob08, 0x286c) > 0.0f) {
        bac = BAC_RECOVER_AIR;
    } else if (LengthSq(input) < kMoveThresholdSq) {
        if (MobField<Command*>(m_mob08, 0x4e8)->vf20()) {
            bac = BAC_RECOVER_BUTTON;
        } else if ((MobField<uint32_t>(m_mob08, 0x54) & 0x30) != 0) {
            if (MobField<int>(m_mob08, 0x8c) == 2) {
                const Eva::EmVector& face = MobField<Eva::EmVector>(m_mob08, 0x1cd0);
                dir = Eva::EmVector(-face.x, -face.y, -face.z, -face.w);
                MobSetFaceDir(m_mob08, &dir, 0);
                bac = BAC_RECOVER_AIR_FACE_DOWN;
            } else {
                bac = BAC_RECOVER_AIR;
            }
        } else {
            bac = BAC_RECOVER_STAND;
            if (LengthSq(input) > kMoveThresholdSq) {
                dir = Eva::EmVector(-input.x, -input.y, -input.z, -input.w);
                MobSetFaceDir(m_mob08, &dir, 0);
            }
        }
    } else {
        dir = MobField<Eva::EmVector>(m_mob08, 0x1cd0);
        if (GetMobAction()->m_actionIdB8 != 0x112 && MobField<int>(m_mob08, 0x8c) == 2) {
            dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(-1.0f));
        }
        switch (ClassifyRelativeDir4(&input, &dir)) {
        case 1:
            bac = MobCheckTransformReset(m_mob08, 0.2f) ? BAC_RECOVER_BACK : BAC_RECOVER_BACK_HIGH;
            break;
        case 2:
            bac = BAC_RECOVER_RIGHT;
            break;
        case 3:
            bac = BAC_RECOVER_LEFT;
            break;
        default:
            bac = BAC_RECOVER_FRONT;
            break;
        }
    }

    dir = input;
    switch (bac) {
    case BAC_RECOVER_FRONT:
        MobSetFaceDir(m_mob08, &dir, 1);
        break;
    case BAC_RECOVER_BACK: {
        Eva::EmVector back(-input.x, -input.y, -input.z, -input.w);
        MobSetFaceDir(m_mob08, &back, 1);
        break;
    }
    case BAC_RECOVER_LEFT:
        dir = RotateY(input, kHalfPi);
        MobSetFaceDir(m_mob08, &dir, 1);
        break;
    case BAC_RECOVER_RIGHT:
        dir = RotateY(input, -kHalfPi);
        MobSetFaceDir(m_mob08, &dir, 1);
        break;
    }
    if (bac == BAC_RECOVER_AIR || bac == BAC_RECOVER_AIR_FACE_DOWN) {
        MobSetAirborne(m_mob08);
        if (timed) {
            Mob* target = GetLockTarget(m_mob08);
            if (target != nullptr) {
                MobGetCenterPos(target, &dir);
                Eva::EmVector pos;
                Eva::EmVector toTarget;
                toTarget.v = _mm_sub_ps(dir.v, MobGetCenterPos(m_mob08, &pos)->v);
                MobSetFaceDir(m_mob08, &toTarget, 0);
            }
        }
    } else if (MobCheckTransformReset(m_mob08, -1.0f)) {
        MobSetGrounded(m_mob08);
    }
    MobPlayAction(m_mob08, bac);
    if (bac == BAC_RECOVER_AIR || bac == BAC_RECOVER_AIR_FACE_DOWN) {
        MobScaleVelocity(m_mob08, &MobField<Eva::EmVector>(m_mob08, 0x1a90), 0.8f);
    }
}

// 0x140129c50
int MobShareStateDownRecovery::OnUpdate(float dt) {
    (void)dt;
    if (!IsRemoteControlled(m_mob08)) {
        int next = CheckCancelTransition();
        if (next != 0) {
            return next;
        }
        if (GetMobAction()->IsCurrentAnimFinished()) {
            return CheckMovementOrIdle(0, 0);
        }
        if (GetMobAction()->m_actionIdB8 != BAC_RECOVER_AIR &&
            GetMobAction()->m_actionIdB8 != BAC_RECOVER_AIR_FACE_DOWN && MobCheckTransformReset(m_mob08, -1.0f)) {
            MobSetPitch(m_mob08, 0.0f, 0);
            MobSetGrounded(m_mob08);
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
