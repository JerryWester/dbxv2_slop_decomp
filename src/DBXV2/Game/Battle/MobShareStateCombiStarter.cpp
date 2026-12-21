#include "Game/Battle/MobShareStateCombiStarter.h"
#include <cmath>
#include <cstddef>
#include <cstring>
#include <vector>
#include "Game/Battle/CPacketSystemCombiHud.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobStateTuning.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;

namespace Game {
namespace Battle {

namespace {

const int BAC_COMBI_WAIT = 0x1c5;
const int BATTLE_PLAYER_MAX = 14;

// Flags of a launch (CombiRecord::m_flags74).
enum CombiLaunchFlag {
    COMBI_LAUNCH_TO_ALLY_OF_BASE = 0x1000,  // towards the fighter nearest to the base fighter
    COMBI_LAUNCH_TO_ALLY = 0x2000,          // towards the fighter nearest to the target
    COMBI_LAUNCH_TO_POINT = 0x4000,         // towards a point (m_launch54) when already in the air
    COMBI_LAUNCH_IGNORE_WALLS = 0x8000,
    COMBI_LAUNCH_STEERED = 0x200000,        // bent towards the attacker's facing
    COMBI_LAUNCH_DOWN = 0x800000            // knocked down on landing, without a bounce
};

// The combination attack a fighter takes part in (0x98 bytes).
struct CombiRecord {
    Mob* GetPlayer(int index);  // 0x140107830 (0 = owner, 1 = target, 2 = partner)

    int m_id00;
    int m_owner04;
    int m_target08;
    int m_partner0c;
    std::uint8_t m_pad10[0x3a];
    std::uint16_t m_damageType4a;
    std::uint16_t m_steer4c;     // percent
    std::uint8_t m_pad4e[2];
    float m_pointRate50;
    float m_launchX54;           // sideways, up and forward speed, or a point
    float m_launchY58;
    float m_launchZ5c;
    float m_gravity60;
    float m_dirX64;
    float m_dirY68;
    float m_dirZ6c;
    float m_frames70;            // time a partner has to join in
    std::uint32_t m_flags74;
    char m_attacker78;
    char m_base79;
    signed char m_playEffects7a;
    std::uint8_t m_pad7b[0x1d];
};
static_assert(sizeof(CombiRecord) == 0x98, "CombiRecord size");
static_assert(offsetof(CombiRecord, m_flags74) == 0x74, "CombiRecord::m_flags74");

// The fighter's part in a combination attack, at Mob+0xb10. GUESS: all names.
struct MobCombi {
    void StartMoveEffect(Mob* mob);         // 0x140106c70
    void SetMoveEffect(Mob* mob, int end);  // 0x140106d50
    Mob* GetOwner();                        // 0x140107470
    CombiRecord* GetRecord();               // 0x1401074d0
    Mob* GetTarget();                       // 0x1401074e0
    int IsRunning();                        // 0x140108600
    int IsWaiting();                        // 0x1401088c0
    int HasPartner();                       // 0x140108bc0
    void ClearUnk1f8();                     // 0x1401097b0
    void SetWaiting(int on);                // 0x140109d80
    void SetGauge(Mob* owner, float progress, float elapsed, float frames);  // 0x140109dd0

    std::uint8_t m_data[0x1b8];
    int m_unk1b8;  // +0x1b8 (Mob+0xcc8)
};

// The combination attacks of the battle.
struct CombiController {
    void Cancel(int owner, const CombiRecord* record, int player);  // 0x14014e980 (GUESS: name)
    std::uint8_t m_data[8];
};
struct CombiRules {
    float GetTime(int kind);  // 0x1401c9950 (50, 130, 150 or 24 frames)
};
struct CombiBattleSystem {
    std::uint8_t m_pad00000[0x1b5f0];
    CombiRules m_rules1b5f0;
};
struct CombiBattleManager {
    int IsLocalSplitScreen();     // 0x140155f80
    int AreAllies(int a, int b);  // 0x140156480
    Mob* GetPlayer(unsigned int index) { return index < BATTLE_PLAYER_MAX ? m_players3a58[index] : nullptr; }
    Mob* GetPlayerSigned(char index) {
        if (index < 0) {
            return nullptr;
        }
        if (static_cast<unsigned char>(index) >= BATTLE_PLAYER_MAX) {
            return nullptr;
        }
        return m_players3a58[index];
    }

    std::uint8_t m_pad0000[0x3a58];
    Mob* m_players3a58[BATTLE_PLAYER_MAX];
    std::uint8_t m_pad3ac8[0xf90];
    CombiBattleSystem* m_system4a58;
    std::uint8_t m_pad4a60[0x368];
    CombiController m_combi4dc8;
};
static_assert(offsetof(CombiBattleManager, m_system4a58) == 0x4a58, "CombiBattleManager::m_system4a58");
static_assert(offsetof(CombiBattleManager, m_combi4dc8) == 0x4dc8, "CombiBattleManager::m_combi4dc8");

// Payload of CPacketSystemCombiHud (type 0x62).
struct CombiHudPayload {
    CombiHudPayload() {
        std::memset(this, 0, offsetof(CombiHudPayload, m_frames18));  // GUESS: the last field was added later
        m_type00 = 0x62;
        m_session02 = -1;
    }
    unsigned char m_type00;
    unsigned char m_unk01;
    signed char m_session02;
    unsigned char m_unk03;
    int m_sequence04;
    int m_id08;
    signed char m_owner0c;
    unsigned char m_unk0d[3];
    float m_progress10;
    float m_elapsed14;
    float m_frames18;
};
static_assert(sizeof(CombiHudPayload) == 0x1c, "CombiHudPayload size");

struct CombiNetManager {
    void Send(NetPacketBase* packet, int target, int reliable);  // 0x1401fdee0
};
struct CombiSound {
    void StopLoops();                                   // 0x140117540 (GUESS: name)
    void Play(int channel, int seId, int mode);         // 0x1401162c0
};
struct CombiMotion {
    void SetRange(int kind, float start, float end);    // 0x14028b9c0 (GUESS: name)
};
struct CombiBody {
    CombiMotion* GetMotion340(int index) {
        typedef CombiMotion*(__fastcall * Fn)(CombiBody*, int);
        return reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x340 / 8])(this, index);
    }
};
struct CombiActionInfo {
    std::uint8_t m_pad00[0x20];
    float m_gravity20;
};

struct CombiVfxParam {
    CombiVfxParam() {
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

    int m_effectId00;
    void* m_owner08;
    Eva::EmVector m_pos10;
    Eva::EmVector m_dir20;
    Eva::EmVector m_rot30;
    Eva::EmVector m_scale40;
    int m_unk50;
    float m_unk54;
    std::uint16_t m_unk58;
    std::uint32_t m_unk5c;
    std::uint32_t m_unk60;
    int m_unk64;
    int m_unk68;
    Eva::EmVector m_unk70;
};
static_assert(sizeof(CombiVfxParam) == 0x80, "CombiVfxParam size");
struct CombiCamEffectParam {
    int m_id00;
    void* m_owner08;
    int m_unk10;
    Eva::EmVector m_pos20;
    std::uint64_t m_unk30;
    unsigned int m_screen38;
    int m_unk3c;
};
static_assert(sizeof(CombiCamEffectParam) == 0x40, "CombiCamEffectParam size");

// What a ray hit, filled by the physics library.
struct RayBody {
    void Reset() {
        m_body00 = 0xffffff;
        m_key04 = 0xffff;
        m_unk08 = -1;
        m_surface0c = 0;
        m_unk10 = -1;
        m_unk18 = nullptr;
    }
    std::uint32_t m_body00;
    std::uint16_t m_key04;
    int m_unk08;
    int m_surface0c;  // kind of ground
    int m_unk10;
    void* m_unk18;
};
struct RayHit {
    RayHit() : m_unk68(nullptr) { Reset(); }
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
    RayBody m_bodies28[2];  // the ray's own and the one that was hit
    void* m_unk68;
};
static_assert(sizeof(RayHit) == 0x70, "RayHit size");

extern "C" {
extern CombiBattleManager* g_battleManager1415681c0;  // 0x1415681c0
extern void* g_vfxManager141568368;                   // 0x141568368
extern void* g_camEffectManager14157f980;             // 0x14157f980
extern CombiNetManager* g_netManager14157f0b0;        // 0x14157f0b0
extern void* g_battleStats14157f0b8;                  // 0x14157f0b8
extern float g_combiSteerCos141487d1c;                // 0x141487d1c (cos of 100 degrees)

void* GetBattleVoiceManager();                                                     // 0x140064940
void PlayBattleVoice(void* manager, Mob* mob, int eventId, int a4, int a5);        // 0x1400653c0
int MobCheckGroundContact(Mob* mob, int arg);                                      // 0x1400c3b30
void MobPlayAction(Mob* mob, int bacId);                                           // 0x1400c3be0
Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* out);                      // 0x1400c8550
int IsMobLocal(Mob* mob);                                                          // 0x1400d0210
int IsMobRemote(Mob* mob);                                                         // 0x1400d02d0
void MobSetGrounded(Mob* mob);                                                     // 0x1400d0ed0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);                  // 0x1400d8e90
void MobApplyStaminaBreak(Mob* mob, float value, int flag);                        // 0x1400d8f50
void MobSetAirborne(Mob* mob);                                                     // 0x1400da800
void MobSetPitch(Mob* mob, float pitch, int flag);                                 // 0x1400e7950
void SetRotationMatrix(Eva::EmMatrix* out, const Eva::EmQuat* q);                  // 0x140096e50
int MobStateCheckWallCollision(MobStateShareBase* state, float radius, Eva::EmVector* outNormal);  // 0x140118c40
int AdjustDamageReactionFlags(std::uint32_t* flags, Mob* mob, int mode);           // 0x14011fb50
Mob* FindNearestAlly(Mob* mob, int aliveOnly);                                     // 0x14011fe00 (GUESS: name)
int CastRay(const Eva::EmVector* from, const Eva::EmVector* to, int layers, Eva::EmVector* outPos, Eva::EmVector* outNormal, RayHit* hit);  // 0x1401441f0
void NotifyGuardBreakDealt(void* stats, int attacker);                             // 0x1401786f0
void DirToAngles(const Eva::EmVector* dir, float* yaw, float* pitch, float* roll);  // 0x1402792a0
int IsDemoBattle();                                                                // 0x140279600 (GUESS: name)
int MobCheckCeilingContact(Mob* mob, float distance);                              // 0x140279620
int IsTargetMobAlive(Mob* mob);                                                    // 0x1402798f0
void PlayCamEffect(void* manager, const CombiCamEffectParam* param);               // 0x14079c570
void SpawnBattleVfx(void* manager, const CombiVfxParam* param, int a3, int a4, int a5, int a6, int a7);  // 0x140965080
}

// The part of Mob these states use.
struct CombiMob {
    std::uint8_t m_pad0000[0x44];
    int m_index44;                  // +0x0044
    std::uint8_t m_pad0048[0xc];
    std::uint32_t m_flags54;        // +0x0054 0x30 = airborne
    std::uint8_t m_pad0058[0x34];
    int m_faceMode8c;               // +0x008c 1 = flies backwards
    std::uint8_t m_pad0090[0x370];
    Eva::EmVector m_center400;      // +0x0400
    std::uint8_t m_pad0410[0xb0];
    float m_animTime4c0;            // +0x04c0
    std::uint8_t m_pad04c4[0x14];
    CombiBody* m_body4d8;           // +0x04d8
    std::uint8_t m_pad04e0[0x4f8];
    CombiSound* m_sound9d8;         // +0x09d8
    std::uint8_t m_vfxOwner9e0[0x130];  // +0x09e0
    MobCombi m_combi0b10;           // +0x0b10
    std::uint8_t m_pad0ccc[0x54c];
    CombiActionInfo* m_action1218;  // +0x1218
    std::uint8_t m_pad1220[0x3a0];
    int m_state15c0;                // +0x15c0
    int m_previousState15c4;        // +0x15c4
    std::uint8_t m_pad15c8[0x4a8];
    Eva::EmVector m_pos1a70;        // +0x1a70
    std::uint8_t m_pad1a80[0x10];
    Eva::EmVector m_velocity1a90;   // +0x1a90
    Eva::EmVector m_accel1aa0;      // +0x1aa0
    std::uint8_t m_pad1ab0[0x220];
    Eva::EmVector m_forward1cd0;    // +0x1cd0
    std::uint8_t m_pad1ce0[0x164];
    float m_groundLock1e44;         // +0x1e44
    std::uint8_t m_pad1e48[0x8f4];
    int m_replayMode273c;           // +0x273c
};
static_assert(offsetof(CombiMob, m_center400) == 0x400, "CombiMob::m_center400");
static_assert(offsetof(CombiMob, m_body4d8) == 0x4d8, "CombiMob::m_body4d8");
static_assert(offsetof(CombiMob, m_combi0b10) == 0xb10, "CombiMob::m_combi0b10");
static_assert(offsetof(CombiMob, m_action1218) == 0x1218, "CombiMob::m_action1218");
static_assert(offsetof(CombiMob, m_state15c0) == 0x15c0, "CombiMob::m_state15c0");
static_assert(offsetof(CombiMob, m_pos1a70) == 0x1a70, "CombiMob::m_pos1a70");
static_assert(offsetof(CombiMob, m_forward1cd0) == 0x1cd0, "CombiMob::m_forward1cd0");
static_assert(offsetof(CombiMob, m_groundLock1e44) == 0x1e44, "CombiMob::m_groundLock1e44");
static_assert(offsetof(CombiMob, m_replayMode273c) == 0x273c, "CombiMob::m_replayMode273c");

inline CombiMob* View(Mob* mob) { return reinterpret_cast<CombiMob*>(mob); }
inline MobCombi& Combi(Mob* mob) { return View(mob)->m_combi0b10; }
inline MobAction* Action(Mob* mob) {
    return reinterpret_cast<MobAction*>(reinterpret_cast<std::uint8_t*>(mob) + 0x11d0);
}
inline bool IsMobReplayed(Mob* mob) { return IsMobRemote(mob) != 0 && View(mob)->m_replayMode273c == 1; }
inline int IsKnockedOut(Mob* mob) {
    typedef int(__fastcall * Fn)(Mob*);
    return reinterpret_cast<Fn>((*reinterpret_cast<void***>(mob))[0x1f0 / 8])(mob);
}
inline const float& Max(const float& a, const float& b) { return a < b ? b : a; }
inline const float& Min(const float& a, const float& b) { return b < a ? b : a; }
inline float Abs(float v) {
    *reinterpret_cast<std::uint32_t*>(&v) &= 0x7fffffff;
    return v;
}
inline float LengthSq(const Eva::EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.y * b.y + a.x * b.x + a.z * b.z; }
inline Eva::EmVector Scale(float s, Eva::EmVector v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_set1_ps(s), v.v));
    return r;
}
inline void AddTo(Eva::EmVector& a, const Eva::EmVector& b) { a.v = _mm_add_ps(a.v, b.v); }
inline Eva::EmVector Add(Eva::EmVector a, Eva::EmVector b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(a.v, b.v));
    return r;
}
inline Eva::EmVector Splat(float s) {
    Eva::EmVector r;
    r.v = _mm_set1_ps(s);
    return r;
}
inline void MulTo(Eva::EmVector& a, const Eva::EmVector& b) { a.v = _mm_mul_ps(a.v, b.v); }
inline Eva::EmVector Mul(Eva::EmVector v, float s) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(v.v, _mm_set1_ps(s)));
    return r;
}
inline Eva::EmVector Cross(Eva::EmVector a, const Eva::EmVector& b) {
    return Eva::EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}
inline void Normalize(Eva::EmVector& v) {
    float length = std::sqrt(LengthSq(v));
    if (length != 0.0f) {
        MulTo(v, Splat(1.0f / length));
    }
}
inline Eva::EmVector Direction(Eva::EmVector v) {
    Normalize(v);
    return v;
}
inline void NormalizeXZ(Eva::EmVector& v) {
    v.y = 0.0f;
    float length = std::sqrt(v.z * v.z + v.x * v.x);
    if (length != 0.0f) {
        MulTo(v, Splat(1.0f / length));
    }
}
inline Eva::EmVector Transform(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return Add(m.Row(3), r);
}
inline Eva::EmVector RotateY(Eva::EmVector v, float angle) {
    float s = std::sin(angle);
    float c = std::cos(angle);
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    Eva::EmMatrix m;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.Row(3) = identity.Row(3);
    m.m[0][0] = c;
    m.m[0][2] = -s;
    m.m[2][0] = s;
    m.m[2][2] = c;
    return Transform(v, m);
}

// A direction the target may be launched in and how far it can fly that way.
struct LaunchCandidate {
    float m_distanceSq00;
    Eva::EmVector m_dir10;
};

const float LAUNCH_ANGLES[] = {0.0f, -30.0f, 30.0f, -60.0f, 60.0f, -90.0f, 90.0f, -120.0f, 120.0f, -135.0f, 135.0f};
const int LAUNCH_ANGLE_COUNT = sizeof(LAUNCH_ANGLES) / sizeof(LAUNCH_ANGLES[0]);

}  // namespace

__forceinline void MobShareStateCombiStarterBase::KeepPlayers() {
    const CombiRecord* record = Combi(m_mob08).GetRecord();
    m_ids28.m_owner00 = record->m_owner04;
    m_ids28.m_target04 = record->m_target08;
}

// 0x140126780: the velocity and acceleration the target is launched with.
void MobShareStateCombiStarterDamage::CalcLaunch(Eva::EmVector* outVelocity, Eva::EmVector* outAccel) {
    CombiBattleManager* battle = g_battleManager1415681c0;
    const CombiRecord* record = Combi(m_mob08).GetRecord();
    std::uint32_t flags = record->m_flags74;
    Mob* attacker = battle->GetPlayerSigned(record->m_attacker78);
    Mob* base = battle->GetPlayerSigned(record->m_base79);
    Eva::EmVector speed;
    speed.x = record->m_launchX54;
    speed.y = record->m_launchY58;
    speed.z = record->m_launchZ5c;
    speed.w = 0.0f;
    Eva::EmVector dir;
    dir.x = record->m_dirX64;
    dir.y = record->m_dirY68;
    dir.z = record->m_dirZ6c;
    dir.w = 0.0f;

    if ((flags & COMBI_LAUNCH_TO_POINT) != 0) {
        int state = View(m_mob08)->m_state15c0;
        if (state == MOB_STATE_DAMAGE_AIR || state == MOB_STATE_FLOAT_DOWN || state == MOB_STATE_BLOW_DOWN ||
            state == MOB_STATE_SPIN_DOWN) {
            if ((View(m_mob08)->m_flags54 & 0x30) == 0) {
                speed.v = Mul(speed - View(m_mob08)->m_pos1a70, record->m_pointRate50).v;
                speed.y = 0.0f;
            } else {
                Eva::EmVector center;
                speed.v = Mul(speed - *MobGetCenterPos(m_mob08, &center), record->m_pointRate50).v;
            }
        }
    }

    if ((flags & (COMBI_LAUNCH_TO_ALLY | COMBI_LAUNCH_TO_ALLY_OF_BASE)) != 0) {
        Mob* ally = nullptr;
        if ((flags & COMBI_LAUNCH_TO_ALLY) != 0) {
            ally = FindNearestAlly(m_mob08, 1);
        } else if ((flags & COMBI_LAUNCH_TO_ALLY_OF_BASE) != 0 && base != nullptr) {
            ally = FindNearestAlly(base, 1);
        }
        if (ally != nullptr) {
            // Thrown in an arc that ends three units short of the ally.
            *outAccel = Eva::EmVector(0.0f, 0.0f, 0.0f, 1.0f);
            outVelocity->v = (View(ally)->m_center400 - View(m_mob08)->m_center400).v;
            if (LengthSq(*outVelocity) > 16.0f) {
                outVelocity->v = (*outVelocity - Scale(3.0f, Direction(*outVelocity))).v;
            }
            float rate = LengthSq(*outVelocity) * (1.0f / 900.0f);
            rate = rate < 0.0f ? 0.0f : Min(rate, 1.0f);
            outAccel->y = -0.0045f - (1.0f - rate) * 0.003f;
            float frames = (rate + 1.0f) * 60.0f;
            float step = 1.0f / frames;
            outVelocity->x = step * outVelocity->x;
            outVelocity->z = step * outVelocity->z;
            outVelocity->y = step * outVelocity->y - outAccel->y * 0.5f * frames;
            return;
        }
    }

    *outVelocity = dir;
    NormalizeXZ(*outVelocity);
    if (attacker != nullptr) {
        std::uint32_t moving = View(attacker)->m_flags54 & 0x400;
        if (moving != 0 || (flags & COMBI_LAUNCH_STEERED) != 0) {
            // Bend the launch towards where the attacker faces or moves.
            float weight = record->m_steer4c * 0.01f;
            Eva::EmVector aim = View(attacker)->m_forward1cd0;
            if (moving != 0) {
                aim = View(attacker)->m_velocity1a90;
                NormalizeXZ(aim);
                weight = 0.9f;
            }
            if (aim.x * outVelocity->x + aim.y * outVelocity->y + aim.z * outVelocity->z >= g_combiSteerCos141487d1c) {
                const __m128 identity = Eva::EmMathConst::qIdentity.v;
                aim.v = Add(*outVelocity, aim).v;
                Normalize(aim);
                Eva::EmVector turn(outVelocity->y * aim.z - outVelocity->z * aim.y,
                                   outVelocity->z * aim.x - outVelocity->x * aim.z,
                                   outVelocity->x * aim.y - outVelocity->y * aim.x, Dot(aim, *outVelocity));
                Eva::EmQuat rotation;
                rotation.v = _mm_add_ps(identity, _mm_mul_ps(_mm_sub_ps(turn.v, identity), _mm_set1_ps(weight)));
                Eva::EmMatrix matrix;
                SetRotationMatrix(&matrix, &rotation);
                outVelocity->v = Transform(*outVelocity, matrix).v;
            }
        }
    }
    Eva::EmVector side = Cross(Eva::EmMathConst::vUp, *outVelocity);
    outVelocity->v = Add(Mul(*outVelocity, speed.z), Mul(side, speed.x)).v;
    outVelocity->y = speed.y + outVelocity->y;
    if (speed.y > 0.0f && outVelocity->y <= 0.0f) {
        outVelocity->y = speed.y;
    }

    if ((flags & COMBI_LAUNCH_IGNORE_WALLS) == 0 && std::fabs(Direction(*outVelocity).y) <= 0.5f && m_framesLeft88 > 0.0f) {
        // Take the direction with the longest free path.
        std::vector<LaunchCandidate> candidates;
        candidates.reserve(LAUNCH_ANGLE_COUNT);
        for (int i = 0; i < LAUNCH_ANGLE_COUNT; ++i) {
            Eva::EmVector velocity = RotateY(*outVelocity, LAUNCH_ANGLES[i] * 0.0174532924f);
            Eva::EmVector path = Scale(m_framesLeft88, velocity);
            if (IsDemoBattle() != 0) {
                path = Scale(1.3f, path);
            }
            int blocked = 0;
            Eva::EmVector from = Add(View(m_mob08)->m_center400, Scale(0.25f, Eva::EmMathConst::vY));
            Eva::EmVector to = Add(from, path);
            Eva::EmVector hitPos;
            Eva::EmVector normal;
            RayHit hit;
            if (CastRay(&from, &to, 0x1f, &hitPos, &normal, &hit) != 0) {
                if (normal.y <= -0.9f && Abs(Direction(*outVelocity).y) < 0.5f) {
                    outVelocity->y = Abs(outVelocity->y) * -1.0f;
                    velocity.y = outVelocity->y;
                }
                blocked = 1;
            } else {
                hitPos = to;
            }
            LaunchCandidate candidate;
            candidate.m_distanceSq00 = LengthSq(hitPos - from);
            candidate.m_dir10 = velocity;
            candidates.push_back(candidate);
            if (blocked == 0) {
                break;
            }
        }
        float best = -1.0f;
        for (std::vector<LaunchCandidate>::iterator it = candidates.begin(); it != candidates.end(); ++it) {
            float distance = it->m_distanceSq00;
            if (distance > best) {
                *outVelocity = it->m_dir10;
                best = distance;
            }
        }
    }

    if (Direction(*outVelocity).y < 0.1f) {
        // Change the climb when the flight ends under a surface of type 2, 3 or 12 (probably water).
        Eva::EmVector end = Add(View(m_mob08)->m_center400, Scale(m_framesLeft88, *outVelocity));
        RayHit hit;
        Eva::EmVector hitPos;
        Eva::EmVector normal;
        Eva::EmVector from = Add(View(m_mob08)->m_center400, Scale(0.25f, Eva::EmMathConst::vY));
        Eva::EmVector to = Add(from, Scale(m_framesLeft88, *outVelocity));
        if (CastRay(&from, &to, 0x1f, &hitPos, &normal, &hit) != 0) {
            end = Add(Scale(0.5f, Direction(from - hitPos)), hitPos);
        }
        Eva::EmVector above;
        above.x = end.x;
        above.z = end.z;
        above.w = end.w;
        above.y = end.y + 4.0f;
        if (CastRay(&end, &above, 0x1f, &hitPos, &normal, &hit) != 0) {
            int surface = hit.m_bodies28[1].m_surface0c;
            if (surface == 2 || surface == 3 || surface == 0xc) {
                if (outVelocity->y < 0.02f) {
                    outVelocity->y = -0.03f;
                } else if (outVelocity->y > 0.0f) {
                    outVelocity->y *= -1.5f;
                }
            }
        }
    }
    *outAccel = Eva::EmVector(0.0f, record->m_gravity60, 0.0f, 1.0f);
    if (outAccel->y == 0.0f) {
        outAccel->y = View(m_mob08)->m_action1218->m_gravity20;
    }
}

// 0x140127560
void MobShareStateCombiStarterDamage::OnExit() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    Combi(m_mob08).SetMoveEffect(m_mob08, 1);
    if (IsMobLocal(m_mob08) != 0 && Combi(m_mob08).HasPartner() == 0) {
        const CombiRecord* record = Combi(m_mob08).GetRecord();
        if (record->m_id00 >= 0) {
            battle->m_combi4dc8.Cancel(record->m_owner04, record, View(m_mob08)->m_index44);
        }
    }
}

// 0x1401275f0
void MobShareStateCombiStarterWait::OnExit() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    if (IsMobLocal(m_mob08) != 0 && Combi(m_mob08).HasPartner() == 0) {
        const CombiRecord* record = Combi(m_mob08).GetRecord();
        if (record->m_id00 >= 0) {
            battle->m_combi4dc8.Cancel(record->m_owner04, record, View(m_mob08)->m_index44);
        }
    }
}

// 0x140127660
void MobShareStateCombiStarterDamage::OnEnter() {
    MobStateShareBase::OnEnter();
    KeepPlayers();
    CombiRecord* record = Combi(m_mob08).GetRecord();
    Mob* owner = record->GetPlayer(0);
    View(m_mob08)->m_sound9d8->StopLoops();
    m_floatAccel60 = Eva::EmMathConst::vZero;
    m_launchAccel70 = Eva::EmMathConst::vZero;
    m_remoteGroundGrace80 = 0;
    m_facingApplied84 = 0;
    m_ceilingClamped30 = 0;
    m_ceilingVel40 = Eva::EmMathConst::vZero;
    m_ceilingDisp50 = Eva::EmMathConst::vZero;
    m_framesLeft88 = record->m_frames70;
    m_frames8c = record->m_frames70;

    int bacId;
    {
        const CombiRecord* current = Combi(m_mob08).GetRecord();
        std::uint32_t flags = current->m_flags74;
        int backHit = AdjustDamageReactionFlags(&flags, m_mob08, 0);
        switch (current->m_damageType4a) {
        case 0x19:
            bacId = (backHit != 0 ? 1 : 0) + 0x115;
            break;
        case 0x1a:
            bacId = (backHit != 0 ? 1 : 0) + 0x117;
            break;
        case 0x1b:
            bacId = (backHit != 0 ? 1 : 0) + 0x119;
            break;
        default:
            bacId = (backHit != 0 ? 1 : 0) + 0xa8;
            break;
        }
    }
    m_remoteGroundGrace80 = 0;
    if (IsMobRemote(m_mob08) != 0) {
        m_remoteGroundGrace80 = 0x80000;
    }

    // A launch without speed: stagger in the air instead.
    float x = record->m_launchX54;
    float y = record->m_launchY58;
    float z = record->m_launchZ5c;
    if (std::sqrt(y * y + x * x + z * z) < 0.05f) {
        float ticks = 1.0f / Common::GetRenderFrameRate() * 60.0f;
        std::uint32_t flags = record->m_flags74;
        if (AdjustDamageReactionFlags(&flags, m_mob08, 0) != 0) {
            bacId = (flags & 0x200) != 0 ? 0xc5 : 0;
            if ((flags & 0x100) != 0) {
                bacId = 0xc6;
            } else if ((flags & 0x200) == 0) {
                int period = static_cast<int>(ticks * 2.0f);
                bacId = (static_cast<int>(View(m_mob08)->m_animTime4c0) % period != 0 ? 1 : 0) + 0xc5;
            }
        } else {
            bacId = (flags & 0x200) != 0 ? 0xc3 : 0;
            if ((flags & 0x100) != 0) {
                bacId = 0xc4;
            } else if ((flags & 0x200) == 0) {
                int period = static_cast<int>(ticks * 2.0f);
                bacId = (static_cast<int>(View(m_mob08)->m_animTime4c0) % period != 0 ? 1 : 0) + 0xc3;
            }
        }
    }
    MobSetAirborne(m_mob08);
    MobPlayAction(m_mob08, bacId);
    View(m_mob08)->m_flags54 |= 0x1000;

    Eva::EmVector velocity = Eva::EmMathConst::vZero;
    Eva::EmVector accel = velocity;
    CalcLaunch(&velocity, &accel);
    View(m_mob08)->m_velocity1a90 = velocity;
    View(m_mob08)->m_accel1aa0 = accel;
    m_launchAccel70 = View(m_mob08)->m_accel1aa0;
    m_floatAccel60.v = Eva::EmVector(0.0f, record->m_gravity60, 0.0f, 0.0f).v;

    switch (GetMobAction()->m_actionIdB8) {
    case 0xa8:
    case 0xc3:
    case 0xc4:
    case 0x115:
    case 0x117:
    case 0x119:
        View(m_mob08)->m_faceMode8c = 1;
        break;
    default:
        View(m_mob08)->m_faceMode8c = 2;
        break;
    }
    Combi(m_mob08).SetMoveEffect(m_mob08, 0);
    Combi(m_mob08).StartMoveEffect(m_mob08);
    PlayHitEffects(owner, record->m_playEffects7a);
}

// 0x140127aa0
void MobShareStateCombiStarterWait::OnEnter() {
    MobStateShareBase::OnEnter();
    KeepPlayers();
    Combi(m_mob08).ClearUnk1f8();
    m_unk30 = 0;
    m_isLeaving34 = 0;
    m_fromSkill38 = View(m_mob08)->m_previousState15c4 == MOB_STATE_SKILL;
}

// 0x140127b00: the starter is over or is not the one the state started for.
int MobShareStateCombiStarterBase::ShouldLeave() {
    if (Combi(m_mob08).IsRunning() == 0) {
        return 1;
    }
    Mob* owner = Combi(m_mob08).GetOwner();
    Mob* target = Combi(m_mob08).GetTarget();
    if (IsTargetMobAlive(owner) == 0 || IsTargetMobAlive(target) == 0) {
        return 1;
    }
    if (m_ids28.m_owner00 != View(owner)->m_index44 || m_ids28.m_target04 != View(target)->m_index44) {
        return 1;
    }
    if (Combi(m_mob08).m_unk1b8 != 0) {
        return 1;
    }
    if (g_battleManager1415681c0->AreAllies(View(owner)->m_index44, View(target)->m_index44) == 1) {
        return 1;
    }
    return 0;
}

// 0x140127bc0: the guard break effects, for a starter that breaks the guard.
void MobShareStateCombiStarterDamage::PlayHitEffects(Mob* attacker, int play) {
    if (play == 0) {
        return;
    }
    void* vfxManager = g_vfxManager141568368;
    void* camManager = g_camEffectManager14157f980;
    {
        CombiVfxParam vfx;
        Eva::EmVector center;
        vfx.m_pos10 = *MobGetCenterPos(m_mob08, &center);
        vfx.m_owner08 = View(m_mob08)->m_vfxOwner9e0;
        vfx.m_effectId00 = 0x28;
        vfx.m_dir20 = Eva::EmMathConst::vW;
        SpawnBattleVfx(vfxManager, &vfx, 0, 0, 0, -1, -1);
    }
    {
        CombiCamEffectParam cam;
        cam.m_owner08 = View(m_mob08)->m_vfxOwner9e0;
        cam.m_screen38 = 0;
        cam.m_unk3c = -1;
        cam.m_id00 = 0x2a;
        cam.m_unk10 = 1;
        cam.m_pos20 = Eva::EmMathConst::vZero;
        cam.m_unk30 = 0;
        if (g_battleManager1415681c0 != nullptr && g_battleManager1415681c0->IsLocalSplitScreen() != 0) {
            unsigned int screens = 1;
            Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
            if (pass != nullptr) {
                Common::GameRenderPassStateMgr* state = pass->GetGRPStateMgr();
                if (state != nullptr) {
                    screens = state->GetRenderingScreenNum();
                }
            }
            cam.m_screen38 = static_cast<unsigned int>(View(m_mob08)->m_index44) % screens;
        }
        PlayCamEffect(camManager, &cam);
    }
    View(m_mob08)->m_sound9d8->Play(0, 0x44, 0);
    if (attacker != nullptr) {
        NotifyGuardBreakDealt(g_battleStats14157f0b8, View(attacker)->m_index44);
    }
    void* voices = GetBattleVoiceManager();
    if (voices != nullptr) {
        PlayBattleVoice(voices, m_mob08, 0x22, -1, -1);
    }
    MobApplyStaminaBreak(m_mob08, -1.0f, 0);
}

// 0x140127df0
int MobShareStateCombiStarterDamage::OnUpdate(float dt) {
    CombiBattleManager* battle = g_battleManager1415681c0;
    MobCombi& combi = Combi(m_mob08);
    const CombiRecord* record = combi.GetRecord();
    UpdateHud();
    if (m_framesLeft88 > 0.0f) {
        m_framesLeft88 -= dt * 60.0f;
    }
    int next = 0;
    if (!IsMobReplayed(m_mob08)) {
        next = UpdateMotion(dt);
        if (ShouldLeave() != 0 && next == 0) {
            next = CheckCancelTransition();
            if (next == 0 && CanEnterAction() != 0) {
                next = MOB_STATE_DOWN_RECOVERY;
            }
        }
        if ((IsKnockedOut(m_mob08) != 0 || m_framesLeft88 <= 0.0f || next != 0) && combi.IsRunning() != 0) {
            int player = View(m_mob08)->m_index44;
            battle->m_combi4dc8.Cancel(record->m_owner04, combi.GetRecord(), player);
        }
    }
    if (!IsMobReplayed(m_mob08)) {
        Eva::EmVector velocity = View(m_mob08)->m_velocity1a90;
        float pitch;
        DirToAngles(&velocity, nullptr, &pitch, nullptr);
        int bacId = GetMobAction()->m_actionIdB8;
        if (bacId == 0xa9 || bacId == 0x116 || bacId == 0x118) {
            pitch = -pitch;
        } else if (bacId == 0x119 || bacId == 0x11a) {
            pitch = 0.0f;
        }
        MobSetPitch(m_mob08, pitch, 0);
    }
    return next;
}

// 0x140127fd0
int MobShareStateCombiStarterWait::OnUpdate(float dt) {
    if (m_isLeaving34 == 0) {
        if (ShouldLeave() != 0) {
            m_isLeaving34 = 1;
        }
    } else {
        if (Combi(m_mob08).IsWaiting() == 0) {
            MobPlayAction(m_mob08, BAC_COMBI_WAIT);
            Combi(m_mob08).SetWaiting(1);
        }
        CombiMotion* motion = View(m_mob08)->m_body4d8->GetMotion340(-1);
        if (motion != nullptr) {
            motion->SetRange(0, -1.0f, -1.0f);
        }
        if (Action(m_mob08)->IsCurrentAnimFinished() != 0) {
            return CheckMovementOrIdle(0, 0);
        }
    }
    m_stateTimer14 += dt;
    int finished = 0;
    if (Combi(m_mob08).IsWaiting() == 0) {
        if (Action(m_mob08)->IsCurrentAnimFinished() != 0) {
            finished = 1;
        }
        if (m_fromSkill38 == 0 || finished != 0) {
            MobPlayAction(m_mob08, BAC_COMBI_WAIT);
            Combi(m_mob08).SetWaiting(1);
        }
    }
    return 0;
}

// 0x140128120: flies, and finds out what the target runs into.
int MobShareStateCombiStarterDamage::UpdateMotion(float dt) {
    int next = 0;
    const CombiRecord* record = Combi(m_mob08).GetRecord();
    if (!IsMobReplayed(m_mob08)) {
        if (m_facingApplied84 == 0 && (View(m_mob08)->m_flags54 & 0x2000) == 0) {
            Eva::EmVector velocity = View(m_mob08)->m_velocity1a90;
            if (View(m_mob08)->m_faceMode8c == 1) {
                Eva::EmVector back(-velocity.x, -velocity.y, -velocity.z, -velocity.w);
                MobSetFaceDir(m_mob08, &back, 1);
            } else {
                MobSetFaceDir(m_mob08, &velocity, 1);
            }
            if (velocity.y > -0.9f) {
                Eva::EmVector current = View(m_mob08)->m_velocity1a90;
                if (std::sqrt(LengthSq(current)) < 0.05f) {
                    current.y = 0.0f;
                    View(m_mob08)->m_velocity1a90 = current;
                }
            }
            m_facingApplied84 = 1;
        }

        if (m_ceilingClamped30 != 0 && m_ceilingDisp50.y >= 0.0f) {
            // Under the ceiling: the rise is only counted, not shown.
            Eva::EmVector move = Eva::EmMathConst::vZero;
            const Eva::EmVector& accel = m_framesLeft88 > 0.0f ? m_floatAccel60 : m_launchAccel70;
            float frames = dt * 60.0f;
            move.v = _mm_add_ps(move.v, _mm_add_ps(Scale(frames, m_ceilingVel40).v, Scale(frames, Scale(frames, Scale(0.5f, accel))).v));
            AddTo(m_ceilingVel40, Scale(frames, accel));
            move.w = 1.0f;
            AddTo(m_ceilingDisp50, move);
        } else if (m_framesLeft88 > 0.0f) {
            View(m_mob08)->m_accel1aa0 = m_floatAccel60;
        } else {
            View(m_mob08)->m_accel1aa0 = m_launchAccel70;
        }
        if (m_ceilingClamped30 == 0 && MobCheckCeilingContact(m_mob08, 2.0f) != 0) {
            m_ceilingVel40 = View(m_mob08)->m_velocity1a90;
            Eva::EmVector velocity = View(m_mob08)->m_velocity1a90;
            Eva::EmVector accel = View(m_mob08)->m_accel1aa0;
            velocity.y = 0.0f;
            accel.y = 0.0f;
            View(m_mob08)->m_velocity1a90 = velocity;
            View(m_mob08)->m_accel1aa0 = accel;
            m_ceilingClamped30 = 1;
        }

        if (IsMobRemote(m_mob08) != 0 && m_remoteGroundGrace80 > 0) {
            m_remoteGroundGrace80 -= static_cast<int>(static_cast<std::int64_t>(dt * 3932160.0f));
        } else if (MobCheckGroundContact(m_mob08, 0) != 0 && View(m_mob08)->m_groundLock1e44 <= 0.0f) {
            MobSetGrounded(m_mob08);
            next = (record->m_flags74 & COMBI_LAUNCH_DOWN) != 0 ? MOB_STATE_DOWN : MOB_STATE_BOUND;
        }
        {
            Eva::EmVector normal;
            if (MobStateCheckWallCollision(this, g_stateTuning140f6e520, &normal) != 0) {
                MobSetFaceDir(m_mob08, &normal, 1);
                return MOB_STATE_WALL_DOWN;
            }
        }
    }
    return next;
}

// 0x140128460: shows how long a partner can still join in, here and to the others.
void MobShareStateCombiStarterDamage::UpdateHud() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    if (IsMobLocal(m_mob08) == 0) {
        return;
    }
    CombiRules& rules = g_battleManager1415681c0->m_system4a58->m_rules1b5f0;
    float progress = 1.0f;
    if (m_framesLeft88 > 0.0f) {
        float frames = Max(m_frames8c - rules.GetTime(0), 0.0f);
        float left = m_framesLeft88;
        if (frames > 0.0f) {
            left /= frames;
            progress -= left < 0.0f ? 0.0f : Min(left, 1.0f);
        }
    }
    CombiRecord* record = Combi(m_mob08).GetRecord();
    Mob* owner = record->GetPlayer(0);
    if (owner == nullptr) {
        return;
    }
    float frames = m_frames8c;
    float elapsed = frames - m_framesLeft88;
    for (int i = 0; i < BATTLE_PLAYER_MAX; ++i) {
        Mob* mob = battle->GetPlayer(i);
        if (mob != nullptr && IsMobLocal(mob) != 0) {
            Combi(mob).SetGauge(owner, progress, elapsed, frames);
        }
    }
    CombiHudPayload payload;
    payload.m_id08 = record->m_id00;
    int source = View(owner)->m_index44;
    payload.m_owner0c = static_cast<signed char>(source);
    payload.m_progress10 = progress;
    payload.m_elapsed14 = elapsed;
    payload.m_frames18 = frames;
    CPacketSystemCombiHud packet(&payload);
    g_netManager14157f0b0->Send(&packet, 3, 0);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
