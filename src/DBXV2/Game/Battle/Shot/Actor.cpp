#include "Game/Battle/Shot/Actor.h"

#include <climits>
#include <cmath>

#include "Game/Battle/Hit.h"
#include "Game/Battle/Shot/Manager.h"
#include "Game/Common/FrameTiming.h"

namespace XG {
namespace Game {
namespace Battle {

// Minimal views of Mob, MobModel, and external battle helpers used by Shot::Actor.
class ShotMobModelView {
public:
    virtual ~ShotMobModelView();
    void* m_vtablePad[64];
    // Slot 65 (+0x208): std::uint16_t GetDefaultShotBoneId(int arg)
    // Slot 66 (+0x210): void GetCenterPos(Eva::EmVector* outPos, int mode)
    // Slot 72 (+0x240): void GetBoneMatrix(Eva::EmMatrix* outMat, std::uint16_t boneId)
};

struct ShotMobView {
    std::uint8_t m_unk00[0x40];           // 0x0000
    int m_stateType40;                    // 0x0040 (1 or 2 => special lock-on target pos via +0x1fd0)
    int m_playerSlot44;                   // 0x0044 (network player slot index)
    std::uint8_t m_unk48[0x3b8];          // 0x0048
    Eva::EmVector m_curPos400;            // 0x0400 (current frame pos for predictive velocity)
    Eva::EmVector m_prevPos410;           // 0x0410 (previous frame pos)
    std::uint8_t m_unk420[0xb8];          // 0x0420
    void* m_model4d8;                     // 0x04d8 (ShotMobModelView*)
    std::uint8_t m_unk4e0[0x10e0];        // 0x04e0
    int m_mobState15c0;                   // 0x15c0 (MobStateId; 0x13..0x17, 0x20..0x21 knockdown)
    std::uint8_t m_unk15c4[0x4ac];        // 0x15c4
    Eva::EmVector m_worldPos1a70;         // 0x1a70
    std::uint8_t m_unk1a80[0x250];        // 0x1a80
    Eva::EmVector m_forward1cd0;          // 0x1cd0
    std::uint8_t m_unk1ce0[0x2f0];        // 0x1ce0
    std::uint8_t m_lockSub1fd0[0x50];     // 0x1fd0
    Mob* m_lockTarget2020;                // 0x2020
    std::uint8_t m_unk2028[0x10c];        // 0x2028
    int m_lockState2134;                  // 0x2134 (<2 && >=0 => valid lock target)
    std::uint8_t m_unk2138[0x1a0];        // 0x2138
    float m_aimPitch22d8;                 // 0x22d8
    std::uint8_t m_unk22dc[0x24];         // 0x22dc
    int m_charaSlot2300;                  // 0x2300 (battle stats slot index)
};

// External math, mob, stats, and network helpers referenced by Shot::Actor.
extern void NormalizeVector3(Eva::EmVector* v);                                 // 0x140077b10
extern void GetMobOrientationMatrix(Mob* mob, Eva::EmMatrix* outMat);           // 0x140096150
extern void QuatToMatrix(Eva::EmMatrix* outMat, const Eva::EmQuat* q);          // 0x140096e50
extern void QuatFromTwoVectors(Eva::EmQuat* outQuat, const Eva::EmVector* from,
                               const Eva::EmVector* to);                        // 0x140096fa0
extern Eva::EmQuat* QuatMultiply(Eva::EmQuat* outA, const Eva::EmQuat* b);      // 0x140098350
extern Eva::EmVector* GetMobCenterPos(Mob* mob, Eva::EmVector* outPos);         // 0x1400c8550
extern Eva::EmVector* GetMobUpVector(Mob* mob, Eva::EmVector* outUp);           // 0x1400c8950
extern Eva::EmVector* GetMobVelocity(Mob* mob, Eva::EmVector* outVel);          // 0x1400c9290
extern int IsMobLocal(Mob* mob);                                                // 0x1400d0210
extern int IsMobRemote(Mob* mob);                                               // 0x1400d02d0
extern int IsMobAiOrBlocked(Mob* mob);                                          // 0x1400d03e0
extern Eva::EmVector* GetMobSpecialTargetPos(void* lockSub, Eva::EmVector* out);// 0x14010eef0
extern int IsMobInSpecialPosMode(Mob* mob, Eva::EmVector* outPos);              // 0x140120410
extern int IsMobInSpecialShotState(Mob* mob);                                   // 0x140120580
extern void QueueNetShotSync(void* netMgr, int playerSlot, Shot::Actor* actor,
                             int counter, int forceFlag, int packetType);       // 0x140224b70
extern int IsTargetMobAlive(Mob* mob);                                          // 0x1402798f0
extern void RecordShotClashStat0(void* statsMgr, int ownerSlot, int hitSlot,
                                 float damage);                                 // 0x1407f96e0
extern void RecordShotClashStat1(void* statsMgr, int ownerSlot, int hitSlot,
                                 float damage);                                 // 0x1407f97b0

extern void* g_battleStatsEnable1415683c0;                                      // 0x1415683c0
extern void* g_battleStatsMgr14157f958;                                         // 0x14157f958
extern void* g_netShotSyncMgr141581a58;                                         // 0x141581a58

namespace Shot {

namespace {

inline ShotMobView* AsMobView(Mob* mob) {
    return reinterpret_cast<ShotMobView*>(mob);
}

inline std::uint16_t CallModelGetDefaultBone(void* model) {
    typedef std::uint16_t (*Fn)(void*, int);
    void** vtbl = *reinterpret_cast<void***>(model);
    return reinterpret_cast<Fn>(vtbl[65])(model, 0);
}

inline void CallModelGetCenterPos(void* model, Eva::EmVector* outPos, int mode) {
    typedef void (*Fn)(void*, Eva::EmVector*, int);
    void** vtbl = *reinterpret_cast<void***>(model);
    reinterpret_cast<Fn>(vtbl[66])(model, outPos, mode);
}

inline void CallModelGetBoneMatrix(void* model, Eva::EmMatrix* outMat, std::uint16_t boneId) {
    typedef void (*Fn)(void*, Eva::EmMatrix*, std::uint16_t);
    void** vtbl = *reinterpret_cast<void***>(model);
    reinterpret_cast<Fn>(vtbl[72])(model, outMat, boneId);
}

inline Eva::EmVector NegateVec4(const Eva::EmVector& v) {
    return Eva::EmVector(-v.x, -v.y, -v.z, -v.w);
}

inline void NormalizeVec3Inline(Eva::EmVector& v) {
    float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len != 0.0f) {
        float inv = 1.0f / len;
        __m128 s = _mm_set1_ps(inv);
        v.v = _mm_mul_ps(v.v, s);
    }
}

inline Eva::EmVector TransformDir3x3(const Eva::EmMatrix& m, const Eva::EmVector& v) {
    __m128 x = _mm_set1_ps(v.x);
    __m128 y = _mm_set1_ps(v.y);
    __m128 z = _mm_set1_ps(v.z);
    Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(x, m.r[0]), _mm_mul_ps(y, m.r[1])), _mm_mul_ps(z, m.r[2]));
    return out;
}

inline Eva::EmVector TransformPoint4x3(const Eva::EmMatrix& m, const Eva::EmVector& v) {
    __m128 x = _mm_set1_ps(v.x);
    __m128 y = _mm_set1_ps(v.y);
    __m128 z = _mm_set1_ps(v.z);
    Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(x, m.r[0]), _mm_mul_ps(y, m.r[1])), _mm_mul_ps(z, m.r[2])), m.r[3]);
    return out;
}

inline const BsaFileHeader* ResolveBsaFile(const Resource* res, const BsaFileHeader* overrideBsa) {
    if (overrideBsa != nullptr) {
        return overrideBsa;
    }
    if (res->m_bsaFile48 == nullptr) {
        return nullptr;
    }
    return static_cast<const BsaFileHeader*>(res->m_bsaFile48->GetData());
}

}  // namespace

// 0x1402511f0
Actor::Actor()
    : m_resource08(nullptr),
      m_vfxObjIndex10(0),
      m_pos30(Eva::EmMathConst::vW),
      m_prevPos40(Eva::EmMathConst::vW),
      m_dir50(NegateVec4(Eva::EmMathConst::vZ)),
      m_prevDir60(NegateVec4(Eva::EmMathConst::vZ)),
      m_up70(Eva::EmMathConst::vY),
      m_worldMat80(Eva::EmMathConst::mIdentity),
      m_vfxOwnerD0(),
      m_bsaIndex3c0(-1),
      m_owner3c8(nullptr),
      m_target3d0(nullptr),
      m_netKey3d8(0),
      m_boneId3dc(0),
      m_actorFlags3e0(0),
      m_bacSpawnParam3e8(nullptr),
      m_bsaOverride3f0(nullptr),
      m_delayTimer3f8(0.0f),
      m_hp3fc(0.0f),
      m_maxHp400(0.0f),
      m_netSyncCounter404(0),
      m_bsaPhaseCount408(0),
      m_updateJob410(nullptr) {
    m_vfxOwnerD0.m_actorBackPtrF0 = this;
    m_vfxOwnerD0.m_ownerF8.m_actor08 = this;
}

// 0x140251390
Actor::~Actor() {
    Deactivate(0);
}

// 0x140251430
void Actor::Spawn(const ShotSpawnParams* params) {
    if (m_resource08 == nullptr) {
        return;
    }
    const BsaFileHeader* bsa = ResolveBsaFile(
        m_resource08, reinterpret_cast<const BsaFileHeader*>(params->m_mat40));
    if (bsa == nullptr) {
        return;
    }
    const BsaEntryHeader* entry = bsa->GetEntry(static_cast<std::uint32_t>(params->m_bsaIndex00));
    if (entry == nullptr) {
        return;
    }

    m_bsaIndex3c0 = params->m_bsaIndex00;
    m_owner3c8 = params->m_owner08;

    Mob* target = params->m_target10;
    if (target == nullptr) {
        ShotMobView* ownerView = AsMobView(params->m_owner08);
        int lockState = ownerView->m_lockState2134;
        if (lockState < 2 && lockState >= 0) {
            target = ownerView->m_lockTarget2020;
        } else {
            target = nullptr;
        }
    }
    m_target3d0 = target;

    m_pos30 = params->m_pos20;
    m_pos30.x += entry->m_initOffsetX28;
    m_pos30.y += entry->m_initOffsetY2c;
    m_pos30.z += entry->m_initOffsetZ30;
    m_basePos20 = m_pos30;
    m_prevPos40 = m_pos30;

    m_dir50 = params->m_rot30;
    m_dir50.w = 0.0f;
    m_prevDir60 = m_dir50;

    Eva::EmVector upTmp;
    m_up70 = *GetMobUpVector(m_owner3c8, &upTmp);

    m_netKey3d8 = params->m_netKey48;
    m_bsaPhaseCount408 = 0;
    m_boneId3dc = params->m_flags4c;
    UpdateWorldMatrix();

    const void* bdmData = nullptr;
    int category = m_resource08->m_category70;
    int id = m_resource08->m_id74;
    if (m_resource08->m_bdmFile50 != nullptr) {
        bdmData = m_resource08->m_bdmFile50->GetData();
    }
    m_vfxOwnerD0.StartEntry(entry, bdmData, category, id);
    m_bsaOverride3f0 = reinterpret_cast<const BsaFileHeader*>(params->m_mat40);

    m_actorFlags3e0 |= SHOT_FLAG_ACTIVE;
    if ((entry->m_flags10 & (1u << 10)) != 0u) {
        m_actorFlags3e0 |= SHOT_FLAG_LOCK_HORIZ_PITCH;
    }
    if ((entry->m_flags10 & (1u << 8)) != 0u) {
        m_actorFlags3e0 |= SHOT_FLAG_OWNER_UP_ALIGN;
    }
    m_actorFlags3e0 &= ~SHOT_FLAG_OWNER_SPECIAL_STATE;
    if (m_owner3c8 != nullptr && IsMobInSpecialShotState(m_owner3c8) != 0) {
        m_actorFlags3e0 |= SHOT_FLAG_OWNER_SPECIAL_STATE;
    }
    if (m_updateJob410 != nullptr) {
        m_updateJob410->SetActive(1);
    }
}

// 0x140251670
void Actor::SpawnNet(const ShotNetSpawnPacket* pkt, Mob* owner, Mob* target, int netKey) {
    if (m_resource08 == nullptr || m_resource08->m_bsaFile48 == nullptr) {
        return;
    }
    const BsaFileHeader* bsa = static_cast<const BsaFileHeader*>(m_resource08->m_bsaFile48->GetData());
    if (bsa == nullptr) {
        return;
    }
    const BsaEntryHeader* entry = bsa->GetEntry(static_cast<std::uint32_t>(pkt->m_bsaIndex0c));
    if (entry == nullptr) {
        return;
    }

    m_bsaIndex3c0 = pkt->m_bsaIndex0c;
    m_owner3c8 = owner;
    if (target == nullptr) {
        ShotMobView* ownerView = AsMobView(owner);
        int lockState = ownerView->m_lockState2134;
        if (lockState < 2 && lockState >= 0) {
            target = ownerView->m_lockTarget2020;
        } else {
            target = nullptr;
        }
    }
    m_target3d0 = target;

    m_pos30.x = entry->m_initOffsetX28;
    m_pos30.y = entry->m_initOffsetY2c;
    m_pos30.z = entry->m_initOffsetZ30;
    m_pos30.w = 1.0f;
    m_basePos20 = m_pos30;
    m_prevPos40 = m_pos30;

    Eva::EmVector upTmp;
    m_up70 = *GetMobUpVector(owner, &upTmp);
    m_netKey3d8 = netKey;
    m_bsaPhaseCount408 = 0;

    const void* bdmData = nullptr;
    int category = m_resource08->m_category70;
    int id = m_resource08->m_id74;
    if (m_resource08->m_bdmFile50 != nullptr) {
        bdmData = m_resource08->m_bdmFile50->GetData();
    }
    m_vfxOwnerD0.StartEntry(entry, bdmData, category, id);

    m_actorFlags3e0 |= SHOT_FLAG_PENDING_SPAWN_XFORM;
    m_bacSpawnParam3e8 = pkt;
    if ((entry->m_flags10 & (1u << 10)) != 0u) {
        m_actorFlags3e0 |= SHOT_FLAG_LOCK_HORIZ_PITCH;
    }
    if ((entry->m_flags10 & (1u << 8)) != 0u) {
        m_actorFlags3e0 |= SHOT_FLAG_OWNER_UP_ALIGN;
    }
    if ((pkt->m_spawnFlags2e & 2u) != 0u) {
        m_actorFlags3e0 |= SHOT_FLAG_HAS_HP;
        if (pkt->m_hpOrLeadTime30 > 0.0f) {
            m_hp3fc = pkt->m_hpOrLeadTime30;
            m_maxHp400 = pkt->m_hpOrLeadTime30;
        }
    }
    if ((pkt->m_spawnFlags2e & 0x20u) != 0u) {
        m_actorFlags3e0 |= SHOT_FLAG_REFLECTABLE;
    }
    m_actorFlags3e0 &= ~SHOT_FLAG_OWNER_SPECIAL_STATE;
    if (IsMobInSpecialShotState(m_owner3c8) != 0) {
        m_actorFlags3e0 |= SHOT_FLAG_OWNER_SPECIAL_STATE;
    }
    if (m_updateJob410 != nullptr) {
        m_updateJob410->SetActive(1);
    }
}

// 0x140251890
void Actor::vf01(Mob* owner, int arg) {
    if (m_owner3c8 != owner) {
        return;
    }
    if ((arg & 2) != 0 && (m_vfxOwnerD0.m_runnerFlags18 & 0x80000u) == 0u) {
        return;
    }
    m_vfxOwnerD0.Cancel(arg);
    m_actorFlags3e0 |= SHOT_FLAG_CANCELLED;
}

// 0x1402518d0
void Actor::vf06(int bsaEntryIndex) {
    if (m_resource08 == nullptr) {
        return;
    }
    const BsaFileHeader* bsa = ResolveBsaFile(m_resource08, m_bsaOverride3f0);
    if (bsa == nullptr) {
        return;
    }
    const BsaEntryHeader* entry = bsa->GetEntry(static_cast<std::uint32_t>(bsaEntryIndex));
    if (entry == nullptr) {
        return;
    }
    m_bsaIndex3c0 = bsaEntryIndex;
    m_vfxOwnerD0.TransitionEntry(entry);

    m_prevPos40 = m_pos30;
    m_pos30.x += entry->m_initOffsetX28;
    m_pos30.y += entry->m_initOffsetY2c;
    m_pos30.z += entry->m_initOffsetZ30;

    if ((entry->m_flags10 & (1u << 10)) != 0u) {
        m_actorFlags3e0 |= SHOT_FLAG_LOCK_HORIZ_PITCH;
    } else {
        m_actorFlags3e0 &= ~SHOT_FLAG_LOCK_HORIZ_PITCH;
    }
    if ((entry->m_flags10 & (1u << 8)) != 0u) {
        m_actorFlags3e0 |= SHOT_FLAG_OWNER_UP_ALIGN;
    } else {
        m_actorFlags3e0 &= ~SHOT_FLAG_OWNER_UP_ALIGN;
    }
    if (ShouldSendNetSync() != 0) {
        m_netSyncCounter404 = INT_MAX;
    }
    ++m_bsaPhaseCount408;
}

// 0x140251a10
void Actor::vf25(const HitResultEntry* hit) {
    if (hit == nullptr || hit->m_bdmEntry70 == nullptr) {
        return;
    }
    if (vf16() == 0 || m_hp3fc <= 0.0f) {
        return;
    }
    const BdmSubEntry* sub = &hit->m_bdmEntry70->m_subEntries[0];
    if (sub == nullptr) {
        return;
    }
    int basePower = static_cast<int>(sub->m_damageAmount04) + static_cast<int>(hit->m_unk88);
    float dmg = static_cast<float>(basePower) * hit->m_damageScale84 * 0.01f;
    m_hp3fc -= dmg;
    if (m_hp3fc <= 0.0f) {
        m_hp3fc = 0.0f;
        vf02(m_owner3c8, 0.0f, 0.0f);
    }
    if (g_battleStatsEnable1415683c0 != nullptr) {
        Mob* attacker = hit->m_attacker48;
        if (attacker != nullptr && m_owner3c8 != nullptr) {
            if (Hit::GetHitLayerCategory(hit->m_attackerLayer38) == 0) {
                RecordShotClashStat0(g_battleStatsMgr14157f958,
                                     AsMobView(m_owner3c8)->m_charaSlot2300,
                                     AsMobView(attacker)->m_charaSlot2300, dmg);
            }
            if (Hit::GetHitLayerCategory(hit->m_attackerLayer38) == 1) {
                RecordShotClashStat1(g_battleStatsMgr14157f958,
                                     AsMobView(m_owner3c8)->m_charaSlot2300,
                                     AsMobView(attacker)->m_charaSlot2300, dmg);
            }
        }
    }
}

// 0x140251b50
void Actor::vf03(int type, short node, int effect) {
    m_vfxOwnerD0.OnEvent03(type, node, effect);
}

// 0x140251b60
void Actor::vf04(Mob* owner) {
    if (m_owner3c8 == owner) {
        m_vfxOwnerD0.CancelByOwner();
    }
}

// 0x140251b80
int Actor::vf32() {
    return m_bsaIndex3c0;
}

// 0x140251b90
int Actor::vf30() {
    return m_resource08->m_category70;
}

// 0x140251ba0
const Eva::EmVector* Actor::vf12() {
    return &m_dir50;
}

// 0x140251bb0
int* Actor::vf39(int* outTime) {
    *outTime = m_vfxOwnerD0.m_currentTime28;
    return outTime;
}

// 0x140251bc0
int Actor::vf31() {
    return m_resource08->m_id74;
}

// 0x140251bd0
float Actor::GetSpeedMetric(float scale) {
    float best = -1.0f;
    if (m_resource08 == nullptr) {
        return best;
    }
    const BsaFileHeader* bsa = ResolveBsaFile(m_resource08, m_bsaOverride3f0);
    if (bsa == nullptr) {
        return best;
    }
    const BsaEntryHeader* entry = bsa->GetEntry(static_cast<std::uint32_t>(m_bsaIndex3c0));
    if (entry == nullptr) {
        return best;
    }
    const BsaSectionHeader* sections = entry->GetSections();
    if (sections == nullptr) {
        return best;
    }
    const BsaSectionHeader* condSec = nullptr;
    for (std::uint32_t i = 0; i < entry->m_sectionCount22; ++i) {
        if (sections[i].m_sectionType00 == 0) {
            condSec = &sections[i];
            break;
        }
    }
    if (condSec == nullptr) {
        return best;
    }
    for (std::uint32_t i = 0; i < condSec->m_itemCount06; ++i) {
        const BsaConditionItem* item = condSec->GetConditionItem(i);
        if (item->m_condType00 == 5 && (item->m_condFlags02 & 0x10u) != 0u) {
            if ((item->m_condFlags02 & 8u) == 0u || scale == item->m_matchValue08) {
                if (item->m_metricValue0c > best) {
                    best = item->m_metricValue0c;
                }
            }
        }
    }
    return best;
}

// 0x140251d20
int Actor::vf33() {
    return m_netKey3d8;
}

// 0x140251d30
float Actor::vf28() {
    return m_hp3fc;
}

// 0x140251d40
float Actor::vf29() {
    return m_maxHp400;
}

// 0x140251d50
std::uint16_t Actor::vf35() {
    if (m_bacSpawnParam3e8 != nullptr) {
        return m_bacSpawnParam3e8->m_boneId10;
    }
    if (m_owner3c8 != nullptr && IsMobLocal(m_owner3c8) == 0 && IsMobAiOrBlocked(m_owner3c8) != 0) {
        return m_boneId3dc;
    }
    void* model = AsMobView(m_owner3c8)->m_model4d8;
    if (model != nullptr) {
        return CallModelGetDefaultBone(model);
    }
    return 0;
}

// 0x140251e00
int Actor::GetBoneNodeIndex(int boneIdx) const {
    if (boneIdx >= 0 && boneIdx < 6) {
        return m_resource08->m_vfxObjects58[m_vfxObjIndex10].m_boneIndices[boneIdx];
    }
    return -1;
}

// 0x140251e30
void Actor::GetOwnerAttachMatrix(Eva::EmMatrix* outMat) {
    if (m_owner3c8 == nullptr) {
        return;
    }
    void* model = AsMobView(m_owner3c8)->m_model4d8;
    if (model != nullptr) {
        std::uint16_t boneId = vf35();
        CallModelGetBoneMatrix(model, outMat, boneId);
    } else {
        GetMobOrientationMatrix(m_owner3c8, outMat);
        outMat->Row(3) = AsMobView(m_owner3c8)->m_worldPos1a70;
    }
}

// 0x140251ed0
const Eva::EmVector* Actor::vf11() {
    return &m_pos30;
}

// 0x140251ee0
std::uint16_t Actor::vf34() {
    if (m_bacSpawnParam3e8 != nullptr) {
        return m_bacSpawnParam3e8->m_spawnFlags2e;
    }
    return 0;
}

// 0x140251f00
const Eva::EmVector* Actor::vf13() {
    return &m_vfxOwnerD0.m_velocity60;
}

// 0x140251f10
int Actor::vf16() {
    return static_cast<int>((m_actorFlags3e0 >> 5) & 1u);
}

// 0x140251f20
void Actor::vf38(const void* pkt) {
    m_vfxOwnerD0.OnHitReaction(pkt);
}

// 0x140251f30
void Actor::vf02(Mob* owner, float scale, float duration) {
    if (m_owner3c8 == owner) {
        m_vfxOwnerD0.SetTimeScale(scale, duration);
    }
}

// 0x140251f50
void Actor::Deactivate(int force) {
    if (force != 0) {
        m_vfxOwnerD0.OnForceDeactivate();
    }
    m_vfxOwnerD0.Deactivate();
    Mob* owner = m_owner3c8;
    m_bsaIndex3c0 = -1;
    if (owner != nullptr && IsMobAiOrBlocked(owner) != 0 && IsMobRemote(owner) == 0) {
        QueueNetShotSync(g_netShotSyncMgr141581a58, AsMobView(owner)->m_playerSlot44, this, -1, 1, 0x31);
    }
    m_owner3c8 = nullptr;
    m_target3d0 = nullptr;
    m_bacSpawnParam3e8 = nullptr;
    m_bsaOverride3f0 = nullptr;
    m_actorFlags3e0 = 0;
    if (m_updateJob410 != nullptr) {
        m_updateJob410->SetActive(0);
    }
}

// 0x140252010
void Actor::SetFlag(Mob* owner, int force) {
    if (m_owner3c8 == owner) {
        Deactivate(force);
    }
}

// 0x140252030
void Actor::InitPool(Resource* resource, int, int, int, Job::HandlePrefix* job) {
    m_updateJob410 = job;
    m_resource08 = resource;
}

// 0x140252050
int Actor::vf14() {
    return (m_actorFlags3e0 & 6u) != 0u;
}

// 0x140252060
int Actor::vf23() {
    return static_cast<int>((m_actorFlags3e0 >> 6) & 1u);
}

// 0x140252070
int Actor::vf15() {
    return static_cast<int>((m_actorFlags3e0 >> 3) & 1u);
}

// 0x140252080
int Actor::vf21() {
    return static_cast<int>((m_vfxOwnerD0.m_runnerFlags18 >> 4) & 1u);
}

// 0x140252090
int Actor::vf22() {
    return static_cast<int>((m_vfxOwnerD0.m_runnerFlags18 >> 5) & 1u);
}

// 0x1402520a0
int Actor::vf20() {
    return static_cast<int>((m_vfxOwnerD0.m_runnerFlags18 >> 17) & 1u);
}

// 0x1402520b0
int Actor::IsLocalControlled() const {
    Mob* owner = m_owner3c8;
    if (owner != nullptr && IsMobLocal(owner) == 0 && IsMobAiOrBlocked(owner) != 0) {
        return 0;
    }
    return 1;
}

// 0x1402520f0
int Actor::vf18() {
    return static_cast<int>((m_actorFlags3e0 >> 8) & 1u);
}

// 0x140252100
void Actor::vf07(const Eva::EmVector* delta) {
    m_pos30 = *delta + m_pos30;
}

// 0x140252110
void Actor::SetAlpha(Mob* owner, float alpha) {
    if (m_owner3c8 == owner) {
        m_vfxOwnerD0.SetAlpha(alpha);
    }
}

// 0x140252130
void Actor::vf37() {
    m_netSyncCounter404 = 0;
}

// 0x140252140
void Actor::vf36() {
    m_vfxOwnerD0.OnEvent36();
}

// 0x140252150
void Actor::ApplyAttrAttack(int bsaIndex, std::uint8_t slotIndex, std::uint16_t value) {
    if (vf32() != bsaIndex) {
        return;
    }
    std::ptrdiff_t idx = static_cast<signed char>(slotIndex);
    if (static_cast<std::size_t>(idx) < m_vfxOwnerD0.m_attrD8.size()) {
        std::int16_t maxVal = static_cast<std::int16_t>(m_vfxOwnerD0.m_attrD8[idx].m_max02);
        std::int16_t val = static_cast<std::int16_t>(value);
        m_vfxOwnerD0.m_attrD8[idx].m_current00 = static_cast<std::uint16_t>(val < maxVal ? val : maxVal);
    }
}

// 0x1402521d0
void Actor::vf24() {
    m_actorFlags3e0 |= SHOT_FLAG_DEFLECTED;
}

// 0x1402521e0
void Actor::vf09(const Eva::EmVector* dir) {
    m_dir50 = *dir;
    NormalizeVec3Inline(m_dir50);
}

// 0x140252240
void Actor::vf17() {
    m_actorFlags3e0 |= SHOT_FLAG_HAS_HP;
}

// 0x140252250
void Actor::vf26(float hp) {
    if (vf16() == 0) {
        return;
    }
    if (hp < 0.0f) {
        m_hp3fc = 1.0f;
        return;
    }
    m_hp3fc = (hp < m_maxHp400) ? hp : m_maxHp400;
}

// 0x1402522b0
void Actor::vf27(float maxHp) {
    if (vf16() == 0) {
        return;
    }
    if (maxHp > 0.0f) {
        m_maxHp400 = maxHp;
        return;
    }
    m_maxHp400 = 1.0f;
}

// 0x140252300
void Actor::vf19() {
    m_actorFlags3e0 |= SHOT_FLAG_REFLECTABLE;
}

// 0x140252310
void Actor::vf08(const Eva::EmVector* targetPos) {
    m_vfxOwnerD0.m_runnerFlags18 |= 0x40000u;
    m_vfxOwnerD0.m_redirectTarget50 = *targetPos;

    Eva::EmVector toTarget = *targetPos - m_pos30;
    NormalizeVec3Inline(toTarget);

    Eva::EmQuat rotQ;
    QuatFromTwoVectors(&rotQ, &m_dir50, &toTarget);
    Eva::EmMatrix rotM;
    QuatToMatrix(&rotM, &rotQ);
    m_vfxOwnerD0.m_velocity60 = TransformDir3x3(rotM, m_vfxOwnerD0.m_velocity60);
}

// 0x140252400
void BuildQuatFromEuler(Eva::EmQuat* outQuat, float rx, float ry, float rz) {
    float hx = rx * 0.5f;
    float sx = std::sin(hx);
    float cx = std::cos(hx);
    float hy = ry * 0.5f;
    float sy = std::sin(hy);
    float cy = std::cos(hy);
    float hz = rz * 0.5f;
    float sz = std::sin(hz);
    float cz = std::cos(hz);

    outQuat->x = cy * sx * cz - sy * cx * sz;
    outQuat->y = sy * cx * cz + cy * sx * sz;
    outQuat->z = cy * cx * sz - sy * sx * cz;
    outQuat->w = cy * cx * cz + sy * sx * sz;
}

// 0x140252540
void Actor::vf10(const Eva::EmVector* vel) {
    m_vfxOwnerD0.m_velocity60 = *vel;
}

// 0x140252550
void Actor::vf05(void* havokWorld) {
    m_vfxOwnerD0.SetHavokWorld(havokWorld);
}

// 0x140252560
void Actor::ApplyNetSyncState(int frame, std::uint64_t a2, std::uint64_t a3,
                              const Eva::EmVector* posDelta, std::uint16_t flags) {
    m_vfxOwnerD0.ApplyNetTime(static_cast<float>(frame), a2, a3, flags);
    m_basePos20 = *posDelta + m_basePos20;
}

// 0x1402525a0
void Actor::SetHavokWorldDynamic(void* targetMob) {
    if (m_target3d0 == reinterpret_cast<Mob*>(targetMob)) {
        m_target3d0 = nullptr;
    }
}

// 0x1402525c0
void Actor::vf00() {
    if (m_delayTimer3f8 > 0.0f) {
        m_delayTimer3f8 -= Common::GetFrameDelta() * 60.0f;
        if (m_delayTimer3f8 <= 0.0f) {
            if (m_bacSpawnParam3e8 != nullptr) {
                float leadFrames = (0.016666668f / Common::GetFrameDelta()) * m_bacSpawnParam3e8->m_hpOrLeadTime30;
                if (m_target3d0 != nullptr) {
                    Eva::EmVector velTmp;
                    Eva::EmVector halfVel = *GetMobVelocity(m_target3d0, &velTmp);
                    __m128 two = _mm_set1_ps(2.0f);
                    halfVel.v = _mm_div_ps(halfVel.v, two);
                    __m128 scale = _mm_set1_ps(leadFrames);
                    Eva::EmVector centerTmp;
                    Eva::EmVector center = *GetMobCenterPos(m_target3d0, &centerTmp);
                    m_basePos20.v = _mm_add_ps(center.v, _mm_mul_ps(scale, halfVel.v));
                }
                if (m_bacSpawnParam3e8->m_posMode12 == SHOT_POS_TARGET_PRED_YAW) {
                    Eva::EmVector off(m_bacSpawnParam3e8->m_offsetX14,
                                      m_bacSpawnParam3e8->m_offsetY18,
                                      m_bacSpawnParam3e8->m_offsetZ1c, 1.0f);
                    ApplyYawRelativeOffset(&off);
                }
            }
            m_pos30 = m_basePos20;
            m_prevPos40 = m_basePos20;
            m_delayTimer3f8 = 0.0f;
        }
    }

    if ((m_actorFlags3e0 & SHOT_FLAG_PENDING_SPAWN_XFORM) != 0u) {
        InitSpawnTransform();
        m_actorFlags3e0 = (m_actorFlags3e0 & ~SHOT_FLAG_PENDING_SPAWN_XFORM) | SHOT_FLAG_ACTIVE;
    }

    m_vfxOwnerD0.Update();
    if (vf14() == 0) {
        return;
    }

    UpdateWorldMatrix();
    m_vfxOwnerD0.PostTick();

    if (m_owner3c8 != nullptr && IsMobAiOrBlocked(m_owner3c8) != 0 && IsMobRemote(m_owner3c8) == 0) {
        int forceFlag = 0;
        int counter;
        if ((m_actorFlags3e0 & SHOT_FLAG_FIRST_TICK_DONE) == 0u) {
            m_netSyncCounter404 = INT_MAX;
            forceFlag = 1;
            counter = INT_MAX;
        } else {
            counter = m_netSyncCounter404;
            if (counter < INT_MAX) {
                m_netSyncCounter404 = counter + 1;
            }
        }
        QueueNetShotSync(g_netShotSyncMgr141581a58, AsMobView(m_owner3c8)->m_playerSlot44,
                         this, counter, forceFlag, 0x30);
    }
    m_actorFlags3e0 |= SHOT_FLAG_FIRST_TICK_DONE;
}

// 0x1402527c0
void Actor::RefreshTarget() {
    m_target3d0 = nullptr;
    if (m_owner3c8 == nullptr) {
        return;
    }
    if (static_cast<unsigned int>(AsMobView(m_owner3c8)->m_lockState2134) > 1u) {
        return;
    }
    Mob* tgt = AsMobView(m_owner3c8)->m_lockTarget2020;
    if (tgt != nullptr && IsTargetMobAlive(tgt) == 1) {
        m_target3d0 = tgt;
    }
}

// 0x140252820
int Actor::ShouldSendNetSync() const {
    Mob* owner = m_owner3c8;
    if (owner != nullptr && IsMobAiOrBlocked(owner) != 0 && IsMobRemote(owner) == 0) {
        return 1;
    }
    return 0;
}

// 0x140252860
void Actor::ComputeBoneOffset(Eva::EmVector* inOutPos, Mob* mob, const Eva::EmVector* localOffset) {
    Eva::EmVector offset = *localOffset;
    void* model = AsMobView(mob)->m_model4d8;
    Eva::EmMatrix boneMat;
    Eva::EmVector worldDelta;

    if (m_bacSpawnParam3e8 != nullptr) {
        CallModelGetBoneMatrix(model, &boneMat, m_bacSpawnParam3e8->m_boneId10);
        if ((m_bacSpawnParam3e8->m_spawnFlags2e & 0x40u) != 0u) {
            m_actorFlags3e0 |= SHOT_FLAG_NORMALIZE_BASIS;
            Eva::EmVector trans = boneMat.Row(3);
            boneMat.Row(3) = Eva::EmMathConst::vZero;
            NormalizeVec3Inline(boneMat.Row(2));
            NormalizeVec3Inline(boneMat.Row(1));
            NormalizeVec3Inline(boneMat.Row(0));
            worldDelta = TransformDir3x3(boneMat, offset) + trans;
        } else {
            worldDelta = TransformPoint4x3(boneMat, offset);
        }
        if ((m_bacSpawnParam3e8->m_spawnFlags2e & 0x80u) != 0u) {
            m_actorFlags3e0 |= SHOT_FLAG_SPAWN_FLAG_BIT7;
        }
    } else {
        CallModelGetBoneMatrix(model, &boneMat, 0);
        worldDelta = TransformPoint4x3(boneMat, offset);
    }

    *inOutPos = *inOutPos + worldDelta;
    inOutPos->w = 1.0f;
}

// 0x140252a90
void Actor::InitSpawnTransform() {
    if (m_owner3c8 == nullptr) {
        return;
    }
    Eva::EmVector offset = Eva::EmMathConst::vW;
    if (m_bacSpawnParam3e8 != nullptr) {
        offset.Set(m_bacSpawnParam3e8->m_offsetX14,
                   m_bacSpawnParam3e8->m_offsetY18,
                   m_bacSpawnParam3e8->m_offsetZ1c, 1.0f);
        switch (m_bacSpawnParam3e8->m_posMode12) {
        case SHOT_POS_OWNER_BONE:
        case SHOT_POS_OWNER_BONE_ALT2:
        case SHOT_POS_OWNER_BONE_ALT3:
            ComputeBoneOffset(&m_basePos20, m_owner3c8, &offset);
            break;
        case SHOT_POS_TARGET_BONE:
            if (m_target3d0 != nullptr) {
                ComputeBoneOffset(&m_basePos20, m_target3d0, &offset);
            } else if (IsMobInSpecialPosMode(m_owner3c8, &m_basePos20) != 0) {
                m_basePos20 = m_basePos20 + offset;
                m_basePos20.w = 1.0f;
            } else {
                ComputeBoneOffset(&m_basePos20, m_owner3c8, &offset);
                Eva::EmVector fwdScale;
                fwdScale.v = _mm_mul_ps(_mm_set1_ps(5.0f), AsMobView(m_owner3c8)->m_forward1cd0.v);
                m_basePos20 = m_basePos20 + fwdScale;
                m_basePos20.w = 1.0f;
            }
            break;
        case SHOT_POS_TARGET_PREDICTIVE:
            ComputeTargetPredictivePos(&offset, 1);
            break;
        case SHOT_POS_OWNER_YAW_OFFSET:
            if (IsMobInSpecialPosMode(m_owner3c8, &m_basePos20) == 0) {
                Eva::EmVector zeroOff = Eva::EmMathConst::vW;
                ComputeBoneOffset(&m_basePos20, m_owner3c8, &zeroOff);
            }
            ApplyYawRelativeOffset(&offset);
            break;
        case SHOT_POS_TARGET_PRED_YAW: {
            Eva::EmVector zeroOff = Eva::EmMathConst::vW;
            ComputeTargetPredictivePos(&zeroOff, 1);
            ApplyYawRelativeOffset(&offset);
            break;
        }
        default:
            break;
        }
    }

    m_pos30 = m_basePos20;
    m_prevPos40 = m_basePos20;
    m_spawnOffsetC0 = offset;

    if (m_bacSpawnParam3e8 != nullptr) {
        switch (m_bacSpawnParam3e8->m_dirMode13) {
        case SHOT_DIR_OWNER_BONE_FORWARD: {
            Eva::EmMatrix mat;
            GetMobOrientationMatrix(m_owner3c8, &mat);
            void* model = AsMobView(m_owner3c8)->m_model4d8;
            if (model != nullptr) {
                CallModelGetBoneMatrix(model, &mat, m_bacSpawnParam3e8->m_boneId10);
            }
            Eva::EmVector negZ(0.0f, 0.0f, -1.0f, 0.0f);
            m_dir50 = TransformDir3x3(mat, negZ);
            m_dir50.w = 0.0f;
            NormalizeVector3(&m_dir50);
            break;
        }
        case SHOT_DIR_AIM_AT_TARGET:
            if (m_target3d0 != nullptr) {
                Eva::EmVector tgtPos = AsMobView(m_target3d0)->m_worldPos1a70;
                void* model = AsMobView(m_target3d0)->m_model4d8;
                if (model != nullptr) {
                    CallModelGetCenterPos(model, &tgtPos, 1);
                }
                m_dir50 = tgtPos - m_basePos20;
            } else {
                m_dir50 = AsMobView(m_owner3c8)->m_forward1cd0;
            }
            m_dir50.w = 0.0f;
            NormalizeVector3(&m_dir50);
            break;
        case SHOT_DIR_OWNER_EULER_PITCH: {
            Eva::EmMatrix ownerMat;
            GetMobOrientationMatrix(m_owner3c8, &ownerMat);
            float sx = std::sin(m_bacSpawnParam3e8->m_eulerX20);
            float cx = std::cos(m_bacSpawnParam3e8->m_eulerX20);
            float sy = std::sin(m_bacSpawnParam3e8->m_eulerY24);
            float cy = std::cos(m_bacSpawnParam3e8->m_eulerY24);
            float sz = std::sin(m_bacSpawnParam3e8->m_eulerZ28);
            float cz = std::cos(m_bacSpawnParam3e8->m_eulerZ28);

            Eva::EmMatrix eulerMat = Eva::EmMathConst::mIdentity;
            eulerMat.m[0][0] = cy * cz;
            eulerMat.m[0][1] = cy * sz;
            eulerMat.m[0][2] = -sy;
            eulerMat.m[1][0] = sx * sy * cz - cx * sz;
            eulerMat.m[1][1] = sx * sy * sz + cx * cz;
            eulerMat.m[1][2] = sx * cy;
            eulerMat.m[2][0] = cx * sy * cz + sx * sz;
            eulerMat.m[2][1] = cx * sy * sz - sx * cz;
            eulerMat.m[2][2] = cx * cy;

            Eva::EmMatrix combined;
            for (int r = 0; r < 3; ++r) {
                combined.Row(r) = TransformPoint4x3(eulerMat, ownerMat.Row(r));
            }
            Eva::EmVector negZ(0.0f, 0.0f, -1.0f, 0.0f);
            m_dir50 = TransformDir3x3(combined, negZ);
            m_dir50.y += AsMobView(m_owner3c8)->m_aimPitch22d8;
            m_dir50.w = 0.0f;
            NormalizeVector3(&m_dir50);
            break;
        }
        default:
            break;
        }
    }

    m_prevDir60 = m_dir50;
    UpdateWorldMatrix();
}

// 0x140253110
void Actor::ApplyYawRelativeOffset(const Eva::EmVector* offset) {
    Eva::EmVector ownerCenter;
    GetMobCenterPos(m_owner3c8, &ownerCenter);
    Eva::EmVector horiz = m_basePos20 - ownerCenter;
    horiz.y = 0.0f;
    float len = std::sqrt(horiz.x * horiz.x + horiz.z * horiz.z);
    if (len != 0.0f) {
        float inv = 1.0f / len;
        horiz.v = _mm_mul_ps(horiz.v, _mm_set1_ps(inv));
    }
    horiz.w = 1.0f;

    Eva::EmQuat q = Eva::EmMathConst::qIdentity;
    QuatFromTwoVectors(&q, &Eva::EmMathConst::vZ, &horiz);
    Eva::EmMatrix rotM = Eva::EmMathConst::mIdentity;
    QuatToMatrix(&rotM, &q);

    Eva::EmVector delta = TransformDir3x3(rotM, *offset);
    m_basePos20 = m_basePos20 + delta;
    m_basePos20.w = 1.0f;
}

// 0x140253260
void Actor::ComputeTargetPredictivePos(const Eva::EmVector* fallbackOffset, int checkKnockdown) {
    if (m_target3d0 == nullptr) {
        if (IsMobInSpecialPosMode(m_owner3c8, &m_basePos20) == 0) {
            ComputeBoneOffset(&m_basePos20, m_owner3c8, fallbackOffset);
            Eva::EmVector fwdScale;
            fwdScale.v = _mm_mul_ps(_mm_set1_ps(5.0f), AsMobView(m_owner3c8)->m_forward1cd0.v);
            m_basePos20 = m_basePos20 + fwdScale;
        }
        return;
    }

    ShotMobView* tgtView = AsMobView(m_target3d0);
    Eva::EmVector deltaPos = tgtView->m_curPos400 - tgtView->m_prevPos410;
    Eva::EmVector leadOffset = deltaPos;
    if (m_bacSpawnParam3e8 != nullptr) {
        float leadFrames = (0.016666668f / Common::GetFrameDelta()) * m_bacSpawnParam3e8->m_hpOrLeadTime30;
        leadOffset.v = _mm_mul_ps(_mm_set1_ps(leadFrames), deltaPos.v);
        if (checkKnockdown != 0) {
            int state = tgtView->m_mobState15c0;
            if (state >= 0x13 && state <= 0x17) {
                leadOffset = deltaPos;
            } else if (state == 0x20 || state == 0x21) {
                m_delayTimer3f8 = 20.0f;
                leadOffset = Eva::EmMathConst::vW;
                leadOffset.y = -150.0f;
            }
        }
    }

    Eva::EmVector tmpPos;
    if (static_cast<unsigned int>(tgtView->m_stateType40 - 1) <= 1u) {
        m_basePos20 = m_basePos20 + *GetMobSpecialTargetPos(&AsMobView(m_owner3c8)->m_lockSub1fd0, &tmpPos);
    } else {
        m_basePos20 = m_basePos20 + (*GetMobCenterPos(m_target3d0, &tmpPos) + leadOffset);
    }
}

// 0x1402533f0
void Actor::UpdateWorldMatrix() {
    Eva::EmQuat qFlip = Eva::EmMathConst::qIdentity;
    Eva::EmVector baseDir = NegateVec4(Eva::EmMathConst::vZ);
    if (baseDir.z * m_dir50.z < 0.0f) {
        baseDir = NegateVec4(baseDir);
        BuildQuatFromEuler(&qFlip, 0.0f, 3.1415927f, 0.0f);
    }

    int allowPitch = ((m_actorFlags3e0 >> 4) & 1u) == 0u;
    Eva::EmVector targetDir = m_dir50;
    if (!allowPitch) {
        targetDir.y = 0.0f;
    }

    Eva::EmVector halfVec = baseDir + targetDir;
    NormalizeVec3Inline(halfVec);

    Eva::EmQuat qPitch = Eva::EmMathConst::qIdentity;
    Eva::EmQuat qRoll = Eva::EmMathConst::qIdentity;
    Eva::EmQuat qUpFlip = Eva::EmMathConst::qIdentity;

    // Shortest-arc quaternion from baseDir to halfVec (half-angle formula).
    qPitch.x = baseDir.y * halfVec.z - baseDir.z * halfVec.y;
    qPitch.y = baseDir.z * halfVec.x - baseDir.x * halfVec.z;
    qPitch.z = baseDir.x * halfVec.y - baseDir.y * halfVec.x;
    qPitch.w = baseDir.x * halfVec.x + baseDir.y * halfVec.y + baseDir.z * halfVec.z;

    if (allowPitch) {
        Eva::EmMatrix pitchMat = Eva::EmMathConst::mIdentity;
        QuatToMatrix(&pitchMat, &qPitch);
        Eva::EmVector curUp = TransformPoint4x3(pitchMat, Eva::EmMathConst::vY);

        bool useOwnerUp = false;
        if ((m_actorFlags3e0 & SHOT_FLAG_OWNER_UP_ALIGN) != 0u && m_bacSpawnParam3e8 != nullptr) {
            if ((m_bacSpawnParam3e8->m_category2c == 6 && m_bacSpawnParam3e8->m_id08 == 0x17c) ||
                (m_bacSpawnParam3e8->m_category2c == 5 && m_bacSpawnParam3e8->m_id08 == 0x4ba)) {
                useOwnerUp = true;
            }
        }

        if (useOwnerUp) {
            Eva::EmMatrix ownerMat = Eva::EmMathConst::mIdentity;
            GetOwnerAttachMatrix(&ownerMat);
            Eva::EmVector desiredUp = TransformDir3x3(ownerMat, Eva::EmMathConst::vY);
            NormalizeVec3Inline(desiredUp);
            if (desiredUp.y < 0.0f) {
                curUp = NegateVec4(curUp);
                BuildQuatFromEuler(&qUpFlip, 0.0f, 0.0f, 3.1415927f);
            }
            QuatFromTwoVectors(&qRoll, &curUp, &desiredUp);
        } else {
            // Orthogonalize m_up70 against m_dir50: right = dir x up, newUp = right x dir.
            Eva::EmVector right;
            right.x = m_dir50.z * m_up70.y - m_dir50.y * m_up70.z;
            right.y = m_dir50.x * m_up70.z - m_dir50.z * m_up70.x;
            right.z = m_dir50.y * m_up70.x - m_dir50.x * m_up70.y;
            right.w = m_up70.w;
            NormalizeVec3Inline(right);

            Eva::EmVector newUp;
            newUp.x = m_dir50.y * right.z - m_dir50.z * right.y;
            newUp.y = m_dir50.z * right.x - m_dir50.x * right.z;
            newUp.z = m_dir50.x * right.y - m_dir50.y * right.x;
            newUp.w = m_dir50.w;
            NormalizeVec3Inline(newUp);

            Eva::EmVector upHalf = curUp + newUp;
            NormalizeVec3Inline(upHalf);
            m_up70 = newUp;

            qRoll.x = curUp.y * upHalf.z - curUp.z * upHalf.y;
            qRoll.y = curUp.z * upHalf.x - curUp.x * upHalf.z;
            qRoll.z = curUp.x * upHalf.y - curUp.y * upHalf.x;
            qRoll.w = curUp.x * upHalf.x + curUp.y * upHalf.y + curUp.z * upHalf.z;
        }
    }

    Eva::EmQuat q = *QuatMultiply(&qRoll, &qPitch);
    q = *QuatMultiply(&q, &qFlip);
    q = *QuatMultiply(&q, &qUpFlip);
    QuatToMatrix(&m_worldMat80, &q);
    m_worldMat80.Row(3) = m_pos30;
}

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
