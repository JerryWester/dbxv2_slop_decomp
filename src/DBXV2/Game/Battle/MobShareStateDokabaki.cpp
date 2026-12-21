#include "Game/Battle/MobShareStateDokabaki.h"

#include <cstdint>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

struct BattleVfxParam {
    BattleVfxParam() {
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
static_assert(sizeof(BattleVfxParam) == 0x80, "BattleVfxParam size");

struct FighterSetup {
    std::uint8_t m_unknown000[0xf8];
    int m_side0f8;  // +0x0f8
    std::uint8_t m_unknown0fc[0x1f0 - 0xfc];
};
static_assert(sizeof(FighterSetup) == 0x1f0, "FighterSetup size");

struct BattleManagerView {
    FighterSetup m_setups[1];
    std::uint8_t m_unknown01f0[0x3a58 - 0x1f0];
    Mob* m_mobs3a58[14];  // +0x3a58
};

extern "C" {
extern BattleManagerView* g_1415681c0;
extern void* g_vfxMgr141568368;  // 0x141568368

void SpawnBattleVfx(void* vfxMgr, const BattleVfxParam* param, int a3, int a4, int a5, int a6, int a7);  // 0x140965080
void MobSoundPlay(void* sound9d8, int a2, int seId, int a4);       // 0x1401162c0
void sub_140117540(void* sound9d8);
void MobPlayAction(Mob* mob, int bacId);                           // 0x1400c3be0
void MobSetHitstopFlash(Mob* mob, float frames);                   // 0x1400d5390
void MobStopFreezeEnd(Mob* mob);                                   // 0x1400d5630
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);  // 0x1400d8e90
void MobStopMotion(Mob* mob);                                      // 0x1400d9910
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}
inline Mob* GetMobByIndex(int index) {
    return static_cast<unsigned int>(index) < 14 ? g_1415681c0->m_mobs3a58[index] : nullptr;
}
// The spark halfway between the two fighters.
__forceinline void SpawnClashSpark(MobShareStateDokabaki* state, Mob* opponent) {
    void* manager = g_vfxMgr141568368;
    BattleVfxParam param;
    Eva::EmVector a;
    Eva::EmVector b;
    typedef Eva::EmVector* (__fastcall *Fn)(void*, Eva::EmVector*, int);
    void* model = MobField<void*>(state->m_mob08, 0x4d8);
    reinterpret_cast<Fn>((*reinterpret_cast<void***>(model))[0x210 / 8])(model, &a, 1);
    model = MobField<void*>(opponent, 0x4d8);
    reinterpret_cast<Fn>((*reinterpret_cast<void***>(model))[0x210 / 8])(model, &b, 1);
    param.m_effectId00 = 5;
    param.m_owner08 = state->m_mob08->GetVfxOwner();
    param.m_pos10.v = _mm_div_ps(_mm_add_ps(a.v, b.v), _mm_set1_ps(2.0f));
    param.m_dir20 = Eva::EmMathConst::vW;
    SpawnBattleVfx(manager, &param, 0, 0, 0, -1, -1);
}

}  // namespace

// 0x140129100
void MobShareStateDokabaki::OnExit() {
    MobStopFreezeEnd(m_mob08);
}

// 0x140129110
void MobShareStateDokabaki::OnEnter() {
    MobStateShareBase::OnEnter();
    m_started28 = 0;
    m_opponent2c = 0;
    m_opponent2c = MobField<int>(m_mob08, 0x2714);
    MobStopMotion(m_mob08);
    MobSetHitstopFlash(m_mob08, 18.0f);
    Mob* opponent = GetMobByIndex(m_opponent2c);
    if (opponent != nullptr) {
        SpawnClashSpark(this, opponent);
    }
    MobSoundPlay(MobField<void*>(m_mob08, 0x9d8), 0, 0x4d, 0);
    sub_140117540(MobField<void*>(m_mob08, 0x9d8));
}

// 0x140129320
int MobShareStateDokabaki::OnUpdate(float) {
    Mob* opponent = GetMobByIndex(m_opponent2c);
    if (opponent == nullptr || m_mob08->vf62() != 0 || opponent->vf62() != 0) {
        return 1;
    }
    if (m_started28 == 0) {
        if (g_1415681c0 != nullptr) {
            if (g_1415681c0->m_setups[m_mob08->GetIndex()].m_side0f8 == 1) {
                MobPlayAction(m_mob08, 0xd7);
            } else {
                MobPlayAction(m_mob08, 0xd8);
            }
        }
        m_started28 = 1;
    }
    int bacId = MobField<int>(m_mob08, 0x1288);
    if (MobField<MobAction>(m_mob08, 0x11d0).IsCurrentAnimFinished() != 0) {
        if (bacId == 0xd9) {
            return 1;
        }
        if (MobField<int>(m_mob08, 0x1288) == 0xd7) {
            SpawnClashSpark(this, opponent);
        }
        MobStopFreezeEnd(m_mob08);
        MobPlayAction(m_mob08, 0xd9);
        if (MobField<int>(m_mob08, 0x1288) == 0xd8) {
            MobSetFaceDir(m_mob08, &m_mob08->GetDir1cd0(), 0);
        }
    }
    return 0;
}

// Folds with MobShareStateCmnReaction::Reset (0x140124ee0).
void MobShareStateDokabaki::Reset() {
    m_started28 = 0;
    m_opponent2c = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
