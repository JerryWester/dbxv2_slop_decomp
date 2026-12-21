#include "Game/Battle/MobShareStateGuardBreak.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Common/GameRenderPass.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;

namespace Game {
namespace Battle {

namespace {

struct GuardBreakVfxParam {
    GuardBreakVfxParam() {
        m_effectId00 = 0;
        m_owner08 = nullptr;
        m_pos10 = Eva::EmMathConst::vW;
        m_dir20 = Eva::EmMathConst::vY;
        m_rot30 = Eva::EmMathConst::vW;
        m_scale40 = Eva::EmMathConst::vOne;
        m_unk54 = 0.0f;
        m_unk50 = 0;
        m_unk58 = 0;
        m_unk5c = 0;
        m_unk60 = 0;
        m_unk64 = -1;
        m_unk68 = 0;
        Eva::EmVector zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        zero.w = 0.0f;
        m_unk70 = zero;
    }

    int m_effectId00;         // +0x00
    int m_pad04;              // +0x04
    void* m_owner08;          // +0x08 (&Mob::m_vfxOwner9e0)
    Eva::EmVector m_pos10;    // +0x10
    Eva::EmVector m_dir20;    // +0x20
    Eva::EmVector m_rot30;    // +0x30
    Eva::EmVector m_scale40;  // +0x40
    int m_unk50;              // +0x50
    float m_unk54;            // +0x54
    uint16_t m_unk58;         // +0x58
    uint16_t m_pad5a;         // +0x5a
    uint32_t m_unk5c;         // +0x5c
    uint32_t m_unk60;         // +0x60
    int m_unk64;              // +0x64
    int m_unk68;              // +0x68
    int m_pad6c;              // +0x6c
    Eva::EmVector m_unk70;    // +0x70
};
static_assert(sizeof(GuardBreakVfxParam) == 0x80, "GuardBreakVfxParam size");

struct alignas(16) GuardBreakCamEffectParam {
    int m_id00;               // +0x00 (0x2a)
    int m_pad04;              // +0x04
    void* m_owner08;          // +0x08 (&Mob::m_vfxOwner9e0)
    int m_unk10;              // +0x10 (1)
    int m_pad14;              // +0x14
    int m_pad18;              // +0x18
    int m_pad1c;              // +0x1c
    Eva::EmVector m_pos20;    // +0x20 (vZero)
    uint64_t m_unk30;         // +0x30 (0)
    unsigned int m_screen38;  // +0x38 (mobIndex % screenCount)
    int m_unk3c;              // +0x3c (-1)
};
static_assert(sizeof(GuardBreakCamEffectParam) == 0x40, "GuardBreakCamEffectParam size");

extern "C" {
extern void* g_vfxMgr141568368;                                                       // 0x141568368
extern void* g_camEffectMgr14157f980;                                                 // 0x14157f980
extern void* g_battleMgr1415681c0;                                                    // 0x1415681c0
extern void* g_guardEvent14157f0b8;                                                   // 0x14157f0b8

Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* outPos);                      // 0x1400c8550
void SpawnBattleVfx(void* vfxMgr, const GuardBreakVfxParam* param, int a3, int a4, int a5, int a6, int a7);  // 0x140965080
int BattleMgrIsLocalSplitScreen(void* mgr);                                           // 0x140155f80
void PlayCamEffect(void* camMgr, const GuardBreakCamEffectParam* param);              // 0x14079c570
void MobSoundPlay(void* sound9d8, int a2, int seId, int a4);                          // 0x1401162c0
void NotifyGuardBreakDealt(void* mgr, int attackerIdx);                               // 0x1401786f0
void NotifyGuardBreakTaken(void* mgr, int victimIdx);                                 // 0x1401787b0
void* GetBattleVoiceMgr();                                                            // 0x140064940
void PlayBattleVoice(void* mgr, Mob* mob, int eventId, int a4, int a5);               // 0x1400653c0
void MobGiantGuardBreak(Mob* mob);                                                    // 0x1400bafe0
void MobApplyStaminaBreak(Mob* mob, float value, int flag);                           // 0x1400d8f50
int IsMobRemote(Mob* mob);                                                            // 0x1400d02d0
int MobCheckTransformReset(Mob* mob, float value);                                    // 0x1400d00c0
void MobRevertTransform(Mob* mob);                                                    // 0x1400d0ed0
void MobPlayAction(Mob* mob, int bacId);                                              // 0x1400c3be0
}

inline int MobCharaKind40(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x40);
}
inline uint8_t MobFlags54Byte(const Mob* mob) {
    return *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x54);
}
inline uint8_t MobFlags60Byte(const Mob* mob) {
    return *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x60);
}
inline uint16_t MobFlags62Word(const Mob* mob) {
    return *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x62);
}
inline void* MobSound9D8(Mob* mob) {
    return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(mob) + 0x9d8);
}
inline void* MobVfxOwner9E0(Mob* mob) {
    return reinterpret_cast<uint8_t*>(mob) + 0x9e0;
}
inline MobAction* MobActionPtr(Mob* mob) {
    return reinterpret_cast<MobAction*>(reinterpret_cast<uint8_t*>(mob) + 0x11d0);
}
inline Mob* MobLastAttacker1E20(Mob* mob) {
    return *reinterpret_cast<Mob**>(reinterpret_cast<uint8_t*>(mob) + 0x1e20);
}
inline int MobVal273C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x273c);
}

}  // namespace

// 0x14012caa0
void MobShareStateGuardBreak::OnEnter() {
    MobStateShareBase::OnEnter();

    {
        void* vfxMgr = g_vfxMgr141568368;
        GuardBreakVfxParam vfxParam;
        Eva::EmVector centerPos;
        vfxParam.m_pos10 = *MobGetCenterPos(m_mob08, &centerPos);
        vfxParam.m_owner08 = MobVfxOwner9E0(m_mob08);
        vfxParam.m_effectId00 = 0x22;
        vfxParam.m_dir20 = Eva::EmMathConst::vW;
        SpawnBattleVfx(vfxMgr, &vfxParam, 0, 0, 0, -1, -1);
    }

    {
        void* camMgr = g_camEffectMgr14157f980;
        GuardBreakCamEffectParam camParam;
        camParam.m_owner08 = MobVfxOwner9E0(m_mob08);
        camParam.m_screen38 = 0;
        camParam.m_unk3c = -1;
        camParam.m_id00 = 0x2a;
        camParam.m_unk10 = 1;
        camParam.m_pos20 = Eva::EmMathConst::vZero;
        camParam.m_unk30 = 0;

        if (g_battleMgr1415681c0 != nullptr && BattleMgrIsLocalSplitScreen(g_battleMgr1415681c0) != 0) {
            unsigned int screenNum = 1;
            Common::GameRenderPass* rp = Common::GameRenderPass::GetInstancePtr();
            if (rp != nullptr) {
                Common::GameRenderPassStateMgr* stateMgr = rp->GetGRPStateMgr();
                if (stateMgr != nullptr) {
                    screenNum = stateMgr->GetRenderingScreenNum();
                }
            }
            camParam.m_screen38 = static_cast<unsigned int>(m_mob08->GetIndex()) % screenNum;
        }
        PlayCamEffect(camMgr, &camParam);
    }

    MobSoundPlay(MobSound9D8(m_mob08), 0, 0x44, 0);

    Mob* attacker = MobLastAttacker1E20(m_mob08);
    if (attacker != nullptr) {
        NotifyGuardBreakDealt(g_guardEvent14157f0b8, attacker->GetIndex());
    }
    NotifyGuardBreakTaken(g_guardEvent14157f0b8, m_mob08->GetIndex());

    void* voiceMgr = GetBattleVoiceMgr();
    if (voiceMgr != nullptr) {
        PlayBattleVoice(voiceMgr, m_mob08, 0x22, -1, -1);
    }

    if (MobCharaKind40(m_mob08) == 3) {
        MobGiantGuardBreak(m_mob08);
    } else {
        MobApplyStaminaBreak(m_mob08, -1.0f, MobFlags62Word(m_mob08) & 1);
    }

    Mob* mob = m_mob08;
    if (IsMobRemote(mob) == 0 || MobVal273C(mob) != 1) {
        if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
            MobRevertTransform(m_mob08);
        }

        int bacId = ((MobFlags54Byte(m_mob08) & 0x30u) != 0 ? 1 : 0) + 0x42;
        if ((MobFlags60Byte(m_mob08) & 2u) != 0) {
            int baseId = MobActionPtr(m_mob08)->GetSkillSlotBaseId(8);
            bacId = baseId + 0x0a + ((MobFlags54Byte(m_mob08) & 0x30u) != 0 ? 1 : 0);
        }
        MobPlayAction(m_mob08, bacId);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
