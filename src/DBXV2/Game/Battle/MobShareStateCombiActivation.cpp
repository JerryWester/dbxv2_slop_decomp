#include "Game/Battle/MobShareStateCombiActivation.h"
#include <cmath>
#include <cstddef>
#include <cstring>
#include <string>
#include "Game/Battle/CPacketSystemCombiDownRecovery.h"
#include "Game/Battle/MobStateTuning.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

const int BAC_COMBI_WAIT = 0x1c5;
const float TARGET_WAIT_FRAMES = 30.0f;

// Flags of the requests a combination action makes (MobCombi::GetRequestFlags).
enum CombiRequest {
    COMBI_REQUEST_TURN_AROUND = 0x800,
    COMBI_REQUEST_POSTURE_1 = 0x1000,
    COMBI_REQUEST_POSTURE_2 = 0x2000,
    COMBI_REQUEST_UPDATE_BODY = 0x4000
};

// Steps of a combination attack (CombiController::m_steps9c).
enum CombiStep {
    COMBI_STEP_TARGET_ARRIVED = 0x1,
    COMBI_STEP_OWNER_READY = 0x8,
    COMBI_STEP_PARTNER_READY = 0x10
};

// The combination attack a fighter takes part in (0x98 bytes).
struct CombiRecord {
    Mob* GetPlayer(int index);  // 0x140107830 (0 = owner, 1 = target, 2 = partner)

    int m_id00;
    int m_owner04;
    int m_target08;
    int m_partner0c;
    std::uint8_t m_pad10[0x2a];
    short m_skill3a;
    std::uint8_t m_pad3c[4];
    std::uint16_t m_skillId40;
    std::uint8_t m_pad42[6];
    short m_marker48;  // stage marker the target is taken to
    std::uint8_t m_pad4a[0x12];
    float m_speed5c;
    std::uint8_t m_pad60[0x38];
};
static_assert(sizeof(CombiRecord) == 0x98, "CombiRecord size");

// The fighter's part in a combination attack, at Mob+0xb10. GUESS: all names.
struct MobCombi {
    void PlayStep(int step);              // 0x140106370
    void Leave();                         // 0x1401067d0
    void EndAction(int keepHud);          // 0x140106ac0
    void StartMoveEffect(Mob* mob);       // 0x140106c70
    void SetMoveEffect(Mob* mob, int end);  // 0x140106d50
    int GetSkillId(int slot);             // 0x140107380
    float GetWaitFrames();                // 0x140107460
    Mob* GetOwner();                      // 0x140107470
    Mob* GetPartner();                    // 0x1401074a0
    CombiRecord* GetRecord();             // 0x1401074d0
    Mob* GetTarget();                     // 0x1401074e0
    int GetRequestFlags();                // 0x140107860
    int GetNextStep();                    // 0x140107870
    int GetEndKind();                     // 0x140107880
    int IsRunning();                      // 0x140108600
    int IsDownRecovery();                 // 0x140108620
    int TakeRequest();                    // 0x140108830
    int IsWaiting();                      // 0x1401088c0
    int IsHudShown();                     // 0x1401088d0
    int IsTrailShown();                   // 0x1401088e0
    void ClearWaitFrames();               // 0x140109060
    void ClearRecord();                   // 0x140109520
    void SetCanRecover(int on);           // 0x140109b20
    void SetWaiting(int on);              // 0x140109d80
    void ShowHud(int on);                 // 0x140109d90
    void ShowTrail(int on);               // 0x140109db0
    void Begin(int attacker);             // 0x140109e20
    void Update();                        // 0x14010a0f0

    std::uint8_t m_data[0x1b8];
    int m_unk1b8;  // +0x1b8 (Mob+0xcc8)
};

struct CombiSubController {
    std::uint8_t m_pad00[8];
};
// The combination attacks of the battle. GUESS: all names.
struct CombiController {
    int HasStep(int step);            // 0x14014d130
    void AddStep(int step);           // 0x14014bbf0
    void ReleaseCamera(Mob* mob);     // 0x14014d780
    void Announce(int index, const CombiRecord* record, int player);              // 0x14014ea40
    void ReportWall(int owner, const CombiRecord* record, int player, int hit);  // 0x14014ecc0
    void SetCamera(Mob* mob, int focus, int owner, int partner, int target);     // 0x14014ed90
    void ReportArrival(const CombiRecord* record);                               // 0x14014f850
    std::uint8_t m_data[8];
};

struct CombiStageMarker {
    std::uint8_t m_pad00[0x28];
    std::string m_name28;
};
struct CombiStageMap {
    CombiStageMarker* GetMarker(int index);  // 0x140345d00
};
struct CombiBattleManager {
    int AreAllies(int a, int b);  // 0x140156480

    std::uint8_t m_pad0000[0x3970];
    CombiStageMap* m_stage3970;  // +0x3970
    std::uint8_t m_pad3978[0x1450];
    CombiController m_combi4dc8;  // +0x4dc8
};
static_assert(offsetof(CombiBattleManager, m_combi4dc8) == 0x4dc8, "CombiBattleManager::m_combi4dc8");

// Payload of CPacketSystemCombiDownRecovery (type 0x63).
struct CombiDownRecoveryPayload {
    CombiDownRecoveryPayload() {
        std::memset(this, 0, sizeof(*this));
        m_type00 = 0x63;
        m_session02 = -1;
        m_id08 = -1;
        m_owner0c = -1;
        m_target0d = -1;
    }
    unsigned char m_type00;
    unsigned char m_unk01;
    signed char m_session02;
    unsigned char m_unk03;
    int m_sequence04;
    int m_id08;
    signed char m_owner0c;
    signed char m_target0d;
    short m_unk0e;
};
static_assert(sizeof(CombiDownRecoveryPayload) == 0x10, "CombiDownRecoveryPayload size");

struct CombiNetManager {
    void Send(NetPacketBase* packet, int target, int reliable);  // 0x1401fdee0
};

struct CombiBody {
    virtual void vf00();
    virtual void vf01();
    virtual void Update(float dt);

    void SetSpeed298(float v) {
        typedef void (__fastcall *Fn)(CombiBody*, float);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x298 / 8])(this, v);
    }
    float GetHeight308() {
        typedef float (__fastcall *Fn)(CombiBody*);
        return reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x308 / 8])(this);
    }
    void GetNodePos210(Eva::EmVector* out, int node) {
        typedef void (__fastcall *Fn)(CombiBody*, Eva::EmVector*, int);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x210 / 8])(this, out, node);
    }
};

// Lock-on component at Mob+0x1fd0.
struct CombiLockOn {
    void Reset();  // 0x140110e60

    std::uint8_t m_pad000[0x50];
    Mob* m_target050;
    int m_unk058;
    std::uint8_t m_pad05c[0x108];
    int m_mode164;
    std::uint8_t m_pad168[8];
    int m_unk170;
    int m_unk174;

    void SetTarget(Mob* target, Mob* owner) {
        if (target == owner) {
            m_mode164 = -1;
            m_target050 = nullptr;
            m_unk058 = -1;
            m_unk170 = 0;
        } else {
            m_unk170 = 1;
            m_unk174 = 1;
            m_mode164 = 0;
            m_target050 = target;
            m_unk058 = 0;
        }
    }
};

// The skill list (character file 2).
struct CombiSkillEntry {
    std::uint8_t m_pad00[8];
    std::uint16_t m_id08;
    std::uint8_t m_pad0a[0xa6];
    short m_chara;  // +0xb0 character the skill belongs to
    std::uint8_t m_padb2[2];
};
static_assert(sizeof(CombiSkillEntry) == 0xb4, "CombiSkillEntry size");
struct CombiSkillFile {
    std::uint8_t m_pad00[8];
    short m_count08;
    std::uint8_t m_pad0a[6];
    std::uint32_t m_offset10;
};

// What a ray hit: a hit point, a normal and the two bodies, filled by the
// physics library.
struct RayBody {
    void Reset() {
        m_body00 = 0xffffff;
        m_key04 = 0xffff;
        m_unk08 = -1;
        m_unk0c = 0;
        m_unk10 = -1;
        m_unk18 = nullptr;
    }
    std::uint32_t m_body00;
    std::uint16_t m_key04;
    int m_unk08;
    int m_unk0c;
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
extern void* g_fileLoader141568238;                   // 0x141568238
extern CombiNetManager* g_netManager14157f0b0;        // 0x14157f0b0
extern void* g_battleStats14157f0b8;                  // 0x14157f0b8

void MobPlayAction(Mob* mob, int bacId);                           // 0x1400c3be0
int IsMobLocal(Mob* mob);                                          // 0x1400d0210
int IsMobRemote(Mob* mob);                                         // 0x1400d02d0
void MobSetGrounded(Mob* mob);                                     // 0x1400d0ed0
void MobNotifySkillHit(Mob* mob, int index, int victim, int kind, int slot, unsigned short arg);  // 0x1400d25f0
void MobSetMoveSpeed(Mob* mob, float a, float b);                  // 0x1400d5350 (GUESS: name)
void MobSetTurnSpeed(Mob* mob, float a);                           // 0x1400d5390 (GUESS: name)
void MobEndCombi(Mob* mob);                                        // 0x1400d55d0 (GUESS: name)
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);  // 0x1400d8e90
const CombiSkillEntry* FindSkill(const CombiSkillFile* file, std::uint16_t id);  // 0x1401070d0
const void* FileLoaderGetData(void* loader, int index);            // 0x140113d60
void MobEffectSetVisible(void* effects4e0, int on);                // 0x140140210 (GUESS: name)
int CastRay(const Eva::EmVector* from, const Eva::EmVector* to, int layers, int flags, Eva::EmVector* outNormal, RayHit* hit);  // 0x1401441f0
void NotifyCombi(void* stats, int mobIndex, int owner, int partner, int chara);  // 0x140177930 (GUESS: name)
int IsDemoBattle();                                                // 0x140279600 (GUESS: name)
int IsTargetMobAlive(Mob* mob);                                    // 0x1402798f0
void* GetStageNodePos(const char* name, CombiStageMap* stage, Eva::EmVector* pos, Eva::EmVector* dir);  // 0x140279a10
int GetCharaIndex(int charaId);                                    // 0x1404c14e0 (GUESS: name)
}

// The part of Mob these states use.
struct CombiMob {
    std::uint8_t m_pad0000[0x44];
    int m_index44;               // +0x0044
    std::uint8_t m_pad0048[0xc];
    std::uint32_t m_flags54;     // +0x0054 0x30 = airborne
    std::uint8_t m_pad0058[0x34];
    int m_posture8c;             // +0x008c
    std::uint8_t m_pad0090[0x20];
    std::uint8_t m_flagsb0;      // +0x00b0
    std::uint8_t m_padb1[0x24b];
    float m_height2fc;           // +0x02fc
    std::uint8_t m_pad0300[0x1d8];
    CombiBody* m_body4d8;        // +0x04d8
    void* m_effects4e0;          // +0x04e0
    std::uint8_t m_pad04e8[0x628];
    MobCombi m_combi0b10;        // +0x0b10
    std::uint8_t m_pad0ccc[0xda4];
    Eva::EmVector m_pos1a70;     // +0x1a70
    std::uint8_t m_pad1a80[0x20];
    Eva::EmVector m_accel1aa0;   // +0x1aa0
    std::uint8_t m_pad1ab0[0x220];
    Eva::EmVector m_forward1cd0;  // +0x1cd0
    std::uint8_t m_pad1ce0[0x15c];
    float m_waitFrames1e3c;      // +0x1e3c
    std::uint8_t m_pad1e40[0x6c];
    float m_speedTime1eac;       // +0x1eac
    float m_speedRate1eb0;       // +0x1eb0
    std::uint8_t m_pad1eb4[0x11c];
    CombiLockOn m_lockOn1fd0;    // +0x1fd0
    std::uint8_t m_pad2148[0x5f4];
    int m_replayMode273c;        // +0x273c
};
static_assert(offsetof(CombiMob, m_body4d8) == 0x4d8, "CombiMob::m_body4d8");
static_assert(offsetof(CombiMob, m_combi0b10) == 0xb10, "CombiMob::m_combi0b10");
static_assert(offsetof(CombiMob, m_pos1a70) == 0x1a70, "CombiMob::m_pos1a70");
static_assert(offsetof(CombiMob, m_forward1cd0) == 0x1cd0, "CombiMob::m_forward1cd0");
static_assert(offsetof(CombiMob, m_waitFrames1e3c) == 0x1e3c, "CombiMob::m_waitFrames1e3c");
static_assert(offsetof(CombiMob, m_lockOn1fd0) == 0x1fd0, "CombiMob::m_lockOn1fd0");
static_assert(offsetof(CombiMob, m_replayMode273c) == 0x273c, "CombiMob::m_replayMode273c");

inline CombiMob* View(Mob* mob) { return reinterpret_cast<CombiMob*>(mob); }
inline MobCombi& Combi(Mob* mob) { return View(mob)->m_combi0b10; }
inline bool IsMobReplayed(Mob* mob) { return IsMobRemote(mob) != 0 && View(mob)->m_replayMode273c == 1; }
inline int IsKnockedOut(Mob* mob) {
    typedef int (__fastcall *Fn)(Mob*);
    return reinterpret_cast<Fn>((*reinterpret_cast<void***>(mob))[0x1f0 / 8])(mob);
}

inline const CombiSkillEntry* FindSkillEntry(const CombiSkillFile* file, std::uint16_t id) {
    const CombiSkillEntry* entries =
        reinterpret_cast<const CombiSkillEntry*>(reinterpret_cast<const std::uint8_t*>(file) + file->m_offset10);
    for (int i = 0; i < file->m_count08; ++i) {
        if (entries[i].m_id08 == id) {
            return &entries[i];
        }
    }
    return nullptr;
}
// The character a skill belongs to, -1 when unknown.
__forceinline int GetSkillChara(const std::uint16_t& skillId) {
    int chara = -1;
    const CombiSkillFile* file = static_cast<const CombiSkillFile*>(FileLoaderGetData(g_fileLoader141568238, 2));
    if (file != nullptr) {
        const CombiSkillEntry* entry = FindSkillEntry(file, skillId);
        if (entry != nullptr) {
            chara = GetCharaIndex(entry->m_chara);
            if (chara == 0x2d) {
                chara = 0x11;
            }
        }
    }
    return chara;
}

inline float LengthSq(const Eva::EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
inline float Dot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.y * b.y + a.x * b.x + a.z * b.z; }
inline Eva::EmVector Scale(float s, const Eva::EmVector& v) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(s), v.v);
    return r;
}
inline void NormalizeXZ(Eva::EmVector& v) {
    v.y = 0.0f;
    float length = std::sqrt(v.z * v.z + v.x * v.x);
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
}
inline Eva::EmVector DirectionXZ(Eva::EmVector v) {
    NormalizeXZ(v);
    return v;
}
inline Eva::EmVector Sub(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    r.v = _mm_sub_ps(a.v, b.v);
    return r;
}
inline const float& Max(const float& a, const float& b) { return a < b ? b : a; }
inline Eva::EmVector Add(Eva::EmVector a, Eva::EmVector b) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(a.v, b.v));
    return r;
}
inline void MovePosition(Mob* mob, const Eva::EmVector& move) {
    View(mob)->m_pos1a70 = Add(View(mob)->m_pos1a70, move);
    View(mob)->m_pos1a70.w = 1.0f;
}

}  // namespace

__forceinline void MobShareStateCombiActivationBase::KeepPlayers() {
    m_started28 = 0;
    const CombiRecord* record = Combi(m_mob08).GetRecord();
    m_ids2c.m_owner00 = record->m_owner04;
    m_ids2c.m_partner04 = record->m_partner0c;
    m_ids2c.m_target08 = record->m_target08;
}

// Starts the combination's action once the other side has got to its step.
__forceinline void MobShareStateCombiActivationBase::StartWhenReady(int step) {
    CombiBattleManager* battle = g_battleManager1415681c0;
    if (m_started28 == 0 && battle->m_combi4dc8.HasStep(step) != 0) {
        Combi(m_mob08).PlayStep(-1);
        m_started28 = 1;
    }
}

// 0x140124ef0: is there a wall in front of the fighter?
int MobShareStateCombiActivationBase::CheckWall(Mob* mob, float distance, const Eva::EmVector* dir,
                                                Eva::EmVector* outNormal) {
    if (IsDemoBattle() != 0 && IsKnockedOut(mob) == 0) {
        return 0;
    }
    Eva::EmVector ahead = DirectionXZ(*dir);
    Eva::EmVector normal;
    {
        Eva::EmVector from;
        View(mob)->m_body4d8->GetNodePos210(&from, 4);
        from.y += View(mob)->m_height2fc * -0.5f;
        Eva::EmVector to = Add(from, Scale(distance, ahead));
        RayHit hit;
        if (CastRay(&from, &to, 0x1f, 0, &normal, &hit) == 0) {
            return 0;
        }
    }
    if (LengthSq(normal) == 0.0f) {
        return 0;
    }
    const Eva::EmVector wall = normal;
    float slope = Dot(wall, Eva::EmMathConst::vUp);
    if (slope >= 0.3f || slope <= -0.3f) {
        return 0;
    }
    if (wall.x * ahead.x + wall.y * ahead.y + wall.z * ahead.z >= -0.5f) {
        return 0;
    }
    if (outNormal != nullptr) {
        *outNormal = wall;
    }
    return 1;
}

// 0x1401251b0
void MobShareStateCombiActivationBystander::OnExit() {
    g_battleManager1415681c0->m_combi4dc8.ReleaseCamera(m_mob08);
}

// 0x1401251d0
void MobShareStateCombiActivationOwner::OnExit() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    CombiRecord record = *Combi(m_mob08).GetRecord();
    Combi(m_mob08).EndAction(1);
    Combi(m_mob08).ClearRecord();
    battle->m_combi4dc8.ReleaseCamera(m_mob08);
    if (IsMobLocal(m_mob08) != 0) {
        if (Combi(m_mob08).m_unk1b8 == 0) {
            battle->m_combi4dc8.Announce(View(m_mob08)->m_index44, &record, View(m_mob08)->m_index44);
        }
        MobEndCombi(m_mob08);
    }
}

// 0x140125310
void MobShareStateCombiActivationOwnerWaiting::OnExit() {
    if (m_entered38 != 0) {
        void* effects = View(m_mob08)->m_effects4e0;
        if (effects != nullptr) {
            MobEffectSetVisible(effects, 1);
        }
    }
}

// 0x140125340
void MobShareStateCombiActivationPartner::OnExit() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    Combi(m_mob08).EndAction(1);
    Combi(m_mob08).ClearRecord();
    battle->m_combi4dc8.ReleaseCamera(m_mob08);
    if (IsMobLocal(m_mob08) != 0) {
        MobEndCombi(m_mob08);
    }
}

// 0x140125310 (folded)
void MobShareStateCombiActivationPartnerWaiting::OnExit() {
    if (m_entered38 != 0) {
        void* effects = View(m_mob08)->m_effects4e0;
        if (effects != nullptr) {
            MobEffectSetVisible(effects, 1);
        }
    }
}

// 0x1401253b0
void MobShareStateCombiActivationTarget::OnExit() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    Combi(m_mob08).EndAction(0);
    Combi(m_mob08).ClearRecord();
    battle->m_combi4dc8.ReleaseCamera(m_mob08);
}

// 0x140125400
void MobShareStateCombiActivationTargetMoveTo::OnExit() {
    View(m_mob08)->m_accel1aa0 = m_move40.SavedAccel();
    if (m_cancelOnExit64 != 0) {
        Combi(m_mob08).EndAction(0);
        Combi(m_mob08).ClearRecord();
    }
    Combi(m_mob08).SetMoveEffect(m_mob08, 1);
}

__forceinline void MobShareStateCombiActivationTargetMoveTo::FinishInline() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    m_arrived60 = 1;
    battle->m_combi4dc8.AddStep(COMBI_STEP_TARGET_ARRIVED);
    battle->m_combi4dc8.ReportArrival(Combi(m_mob08).GetRecord());
    m_cancelOnExit64 = 0;
}

// 0x140125460: the target is where the combination wants it.
void MobShareStateCombiActivationTargetMoveTo::Finish() { FinishInline(); }

// 0x1401254c0
void MobShareStateCombiActivationBystander::OnEnter() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    MobStateShareBase::OnEnter();
    KeepPlayers();
    const CombiRecord* record = Combi(m_mob08).GetRecord();
    if (battle->AreAllies(record->m_owner04, View(m_mob08)->m_index44) != 0) {
        battle->m_combi4dc8.SetCamera(m_mob08, record->m_owner04, record->m_owner04, record->m_target08,
                                      record->m_target08);
    } else {
        battle->m_combi4dc8.SetCamera(m_mob08, record->m_target08, -1, -1, -1);
    }
}

// 0x140125580
void MobShareStateCombiActivationOwner::OnEnter() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    MobStateShareBase::OnEnter();
    KeepPlayers();
    CombiRecord* record = Combi(m_mob08).GetRecord();
    battle->m_combi4dc8.SetCamera(m_mob08, record->m_owner04, record->m_owner04, record->m_partner0c,
                                  record->m_target08);
    int slot = record->m_skill3a;
    Mob* target = record->GetPlayer(1);
    if (target != nullptr) {
        MobNotifySkillHit(m_mob08, View(m_mob08)->m_index44, View(target)->m_index44, 5, slot, 0);
    }
    Combi(m_mob08).Begin(1);
    ResetSpeed();
    StartWhenReady(COMBI_STEP_OWNER_READY);
    int chara = GetSkillChara(record->m_skillId40);
    NotifyCombi(g_battleStats14157f0b8, View(m_mob08)->m_index44, record->m_owner04, record->m_partner0c, chara);
    if (View(m_mob08)->m_flagsb0 & 1) {
        int id = Combi(m_mob08).GetSkillId(record->m_skill3a);
        if (id >= 0) {
            const CombiSkillFile* file =
                static_cast<const CombiSkillFile*>(FileLoaderGetData(g_fileLoader141568238, 2));
            if (file != nullptr) {
                const CombiSkillEntry* entry = FindSkill(file, static_cast<std::uint16_t>(id));
                if (entry != nullptr) {
                    GetCharaIndex(entry->m_chara);
                }
            }
        }
    }
}

// 0x140125790
void MobShareStateCombiActivationOwnerWaiting::OnEnter() {
    MobStateShareBase::OnEnter();
    KeepPlayers();
    if (Combi(m_mob08).IsWaiting() == 0) {
        MobPlayAction(m_mob08, BAC_COMBI_WAIT);
        Combi(m_mob08).SetWaiting(1);
    }
    void* effects = View(m_mob08)->m_effects4e0;
    if (effects != nullptr) {
        MobEffectSetVisible(effects, 0);
    }
    m_entered38 = 0;
}

// 0x140125830
void MobShareStateCombiActivationPartner::OnEnter() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    MobStateShareBase::OnEnter();
    KeepPlayers();
    CombiRecord* record = Combi(m_mob08).GetRecord();
    battle->m_combi4dc8.SetCamera(m_mob08, record->m_partner0c, record->m_owner04, record->m_partner0c,
                                  record->m_target08);
    Combi(m_mob08).Begin(1);
    ResetSpeed();
    StartWhenReady(COMBI_STEP_PARTNER_READY);
    int chara = GetSkillChara(record->m_skillId40);
    NotifyCombi(g_battleStats14157f0b8, View(m_mob08)->m_index44, record->m_owner04, record->m_partner0c, chara);
}

// 0x1401259c0
void MobShareStateCombiActivationPartnerWaiting::OnEnter() {
    MobStateShareBase::OnEnter();
    KeepPlayers();
    MobPlayAction(m_mob08, BAC_COMBI_WAIT);
    void* effects = View(m_mob08)->m_effects4e0;
    if (effects != nullptr) {
        MobEffectSetVisible(effects, 0);
    }
    m_entered38 = 0;
}

// 0x140125a30
void MobShareStateCombiActivationTarget::OnEnter() {
    CombiBattleManager* battle = g_battleManager1415681c0;
    MobStateShareBase::OnEnter();
    KeepPlayers();
    CombiRecord* record = Combi(m_mob08).GetRecord();
    battle->m_combi4dc8.SetCamera(m_mob08, record->m_target08, record->m_owner04, record->m_partner0c,
                                  record->m_target08);
    Combi(m_mob08).Begin(0);
    Combi(m_mob08).PlayStep(-1);
    ResetSpeed();
    Mob* owner = record->GetPlayer(0);
    if (owner != nullptr) {
        View(m_mob08)->m_lockOn1fd0.Reset();
        View(m_mob08)->m_lockOn1fd0.SetTarget(owner, m_mob08);
    }
    m_entered38 = 0;
}

// 0x140125b70
void MobShareStateCombiActivationTargetMoveTo::OnEnter() {
    MobStateShareBase::OnEnter();
    KeepPlayers();
    Combi(m_mob08).Begin(0);
    Combi(m_mob08).PlayStep(-1);
    Mob* mob = m_mob08;
    m_move40.Move().v = _mm_setzero_ps();
    m_move40.SavedAccel() = View(mob)->m_accel1aa0;
    m_arrived60 = 0;
    m_cancelOnExit64 = 1;
    m_hitWall68 = 0;
    Combi(mob).SetMoveEffect(mob, 0);
    Combi(m_mob08).StartMoveEffect(m_mob08);
}

// 0x140125c20: the combination is over or is not the one the state started for.
int MobShareStateCombiActivationBase::ShouldLeave() {
    if (Combi(m_mob08).IsRunning() == 0) {
        return 1;
    }
    Mob* owner = Combi(m_mob08).GetOwner();
    Mob* partner = Combi(m_mob08).GetPartner();
    Mob* target = Combi(m_mob08).GetTarget();
    if (IsTargetMobAlive(owner) == 0 || IsTargetMobAlive(partner) == 0 || IsTargetMobAlive(target) == 0) {
        return 1;
    }
    const CombiRecord* record = Combi(m_mob08).GetRecord();
    if (m_ids2c.m_owner00 != record->m_owner04 || m_ids2c.m_partner04 != record->m_partner0c ||
        m_ids2c.m_target08 != record->m_target08) {
        return 1;
    }
    if (Combi(m_mob08).m_unk1b8 != 0) {
        return 1;
    }
    if (g_battleManager1415681c0->AreAllies(record->m_owner04, record->m_target08) == 1) {
        return 1;
    }
    return 0;
}

// 0x140125d20
void MobShareStateCombiActivationBase::ResetSpeed() {
    MobSetTurnSpeed(m_mob08, -1.0f);
    MobSetMoveSpeed(m_mob08, -1.0f, 1.0f);
    CombiBody* body = View(m_mob08)->m_body4d8;
    if (body != nullptr) {
        body->SetSpeed298(1.0f);
    }
}

// 0x140125d80: does what the combination's action asks for. Returns the next
// state, 0 for none.
int MobShareStateCombiActivationBase::UpdateRequests(float dt) {
    int flags = Combi(m_mob08).GetRequestFlags();
    int step = Combi(m_mob08).GetNextStep();
    int request = Combi(m_mob08).TakeRequest();
    if (request == 0) {
        return 0;
    }
    if (request & 0x10000) {
        MobSetGrounded(m_mob08);
    }
    if (flags & COMBI_REQUEST_TURN_AROUND) {
        const Eva::EmVector& forward = View(m_mob08)->m_forward1cd0;
        Eva::EmVector dir(-forward.x, -forward.y, -forward.z, -forward.w);
        MobSetFaceDir(m_mob08, &dir, 0);
    }
    if (flags & COMBI_REQUEST_POSTURE_1) {
        View(m_mob08)->m_posture8c = 1;
    } else if (flags & COMBI_REQUEST_POSTURE_2) {
        View(m_mob08)->m_posture8c = 2;
    }
    if (step < 0) {
        switch (Combi(m_mob08).GetEndKind()) {
        case 0:
            return MOB_STATE_FW;
        case 1:
            return 0xe;
        case 2:
            return 0xf;
        default:
            return MOB_STATE_FW;
        }
    }
    Combi(m_mob08).PlayStep(step);
    if (flags & COMBI_REQUEST_UPDATE_BODY) {
        CombiBody* body = View(m_mob08)->m_body4d8;
        if (body != nullptr) {
            body->Update(dt);
        }
    }
    return 0;
}

// 0x140125ef0
int MobShareStateCombiActivationOwner::OnUpdate(float dt) {
    StartWhenReady(COMBI_STEP_OWNER_READY);
    if (Combi(m_mob08).IsTrailShown() != 0 && (View(m_mob08)->m_flags54 & 0x30u) != 0) {
        Combi(m_mob08).ShowTrail(0);
    }
    if (m_started28 != 0) {
        if (ShouldLeave() != 0) {
            Combi(m_mob08).Leave();
            return CheckMovementOrIdle(0, 0);
        }
        Combi(m_mob08).Update();
        return UpdateRequests(dt);
    }
    return 0;
}

// 0x140125fd0
int MobShareStateCombiActivationOwnerWaiting::OnUpdate(float dt) {
    (void)dt;
    int next = 0;
    if (ShouldLeave() != 0) {
        Combi(m_mob08).Leave();
        next = CheckMovementOrIdle(0, 0);
    } else {
        Combi(m_mob08).Update();
    }
    m_entered38 = 1;
    return next;
}

// 0x140126020
int MobShareStateCombiActivationPartner::OnUpdate(float dt) {
    StartWhenReady(COMBI_STEP_PARTNER_READY);
    if (Combi(m_mob08).IsTrailShown() != 0 && (View(m_mob08)->m_flags54 & 0x30u) != 0) {
        Combi(m_mob08).ShowTrail(0);
    }
    if (m_started28 != 0) {
        if (ShouldLeave() != 0) {
            Combi(m_mob08).Leave();
            return CheckMovementOrIdle(0, 0);
        }
        Combi(m_mob08).Update();
        return UpdateRequests(dt);
    }
    return 0;
}

// 0x140125fd0 (folded)
int MobShareStateCombiActivationPartnerWaiting::OnUpdate(float dt) {
    (void)dt;
    int next = 0;
    if (ShouldLeave() != 0) {
        Combi(m_mob08).Leave();
        next = CheckMovementOrIdle(0, 0);
    } else {
        Combi(m_mob08).Update();
    }
    m_entered38 = 1;
    return next;
}

// 0x140126100
int MobShareStateCombiActivationTarget::OnUpdate(float dt) {
    Combi(m_mob08).Update();
    if (ShouldLeave() != 0) {
        Combi(m_mob08).Leave();
        return CheckMovementOrIdle(0, 0);
    }
    int next = UpdateRequests(dt);
    if (next == 0) {
        if (m_entered38 == 0) {
            View(m_mob08)->m_waitFrames1e3c = TARGET_WAIT_FRAMES;
            m_entered38 = 1;
        }
        float frames = Combi(m_mob08).GetWaitFrames();
        if (frames >= 0.0f) {
            Combi(m_mob08).ClearWaitFrames();
            View(m_mob08)->m_waitFrames1e3c = frames;
        }
        if (!IsMobReplayed(m_mob08)) {
            if (CanEnterAction() != 0) {
                next = MOB_STATE_DOWN_RECOVERY;
                if (IsMobLocal(m_mob08) != 0) {
                    const CombiRecord* record = Combi(m_mob08).GetRecord();
                    CombiDownRecoveryPayload data;
                    data.m_id08 = record->m_id00;
                    data.m_owner0c = static_cast<signed char>(record->m_owner04);
                    data.m_target0d = static_cast<signed char>(record->m_target08);
                    CPacketSystemCombiDownRecovery packet(&data);
                    g_netManager14157f0b0->Send(&packet, 3, 1);
                }
            }
            if (View(m_mob08)->m_waitFrames1e3c <= 0.0f) {
                Combi(m_mob08).SetCanRecover(1);
                if (Combi(m_mob08).IsHudShown() == 0) {
                    Combi(m_mob08).ShowHud(1);
                }
                if (Combi(m_mob08).IsTrailShown() == 0) {
                    Combi(m_mob08).ShowTrail(1);
                }
                if (Combi(m_mob08).IsDownRecovery() != 0) {
                    next = MOB_STATE_DOWN_RECOVERY;
                }
            }
        }
    }
    return next;
}

// 0x140126330: flies the target to the combination's stage marker.
int MobShareStateCombiActivationTargetMoveTo::OnUpdate(float dt) {
    CombiBattleManager* battle = g_battleManager1415681c0;
    CombiRecord* record = Combi(m_mob08).GetRecord();
    Combi(m_mob08).Update();
    int next = UpdateRequests(dt);
    if (m_hitWall68 != 0) {
        battle->m_combi4dc8.ReportWall(record->m_owner04, record, View(m_mob08)->m_index44, 1);
        Combi(m_mob08).Leave();
        return MOB_STATE_WALL_DOWN;
    }
    if (ShouldLeave() != 0) {
        Combi(m_mob08).Leave();
        return CheckMovementOrIdle(0, 0);
    }
    if (m_arrived60 != 0) {
        FinishInline();
        return next;
    }

    int arrived = 0;
    float speed = record->m_speed5c;
    Eva::EmVector goal = Eva::EmMathConst::vW;
    Eva::EmVector goalDir = Eva::EmMathConst::vW;
    short markerIndex = record->m_marker48;
    CombiStageMap* stage;
    CombiStageMarker* marker;
    if (markerIndex >= 0 && (stage = battle->m_stage3970) != nullptr &&
        (marker = stage->GetMarker(markerIndex)) != nullptr &&
        GetStageNodePos(marker->m_name28.c_str(), stage, &goal, &goalDir) != nullptr) {
        Eva::EmVector dir;
        float distance;
        {
            Eva::EmVector delta = Sub(goal, View(m_mob08)->m_pos1a70);
            dir = delta;
            if (View(m_mob08)->m_speedTime1eac > 0.0f && View(m_mob08)->m_speedRate1eb0 > 0.0f) {
                speed = View(m_mob08)->m_speedRate1eb0 * speed;
            }
            distance = std::sqrt(LengthSq(delta));
        }
        if (distance != 0.0f) {
            dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(1.0f / distance));
        }
        Eva::EmVector move = dir;
        if (distance >= (speed > 1.0f ? speed : 1.0f)) {
            MovePosition(m_mob08, Scale(speed, dir));
            View(m_mob08)->m_accel1aa0 = m_move40.Move();
            NormalizeXZ(dir);
            Eva::EmVector back(-dir.x, -dir.y, -dir.z, -dir.w);
            MobSetFaceDir(m_mob08, &back, 0);
        } else {
            arrived = 1;
            MovePosition(m_mob08, Scale(distance, dir));
        }
        {
            float reach = View(m_mob08)->m_body4d8->GetHeight308() * g_stateTuning140f6e520;
            Eva::EmVector normal;
            if (CheckWall(m_mob08, Max(g_stateTuning140f6e520, reach), &move, &normal) != 0) {
                MobSetFaceDir(m_mob08, &normal, 1);
                m_hitWall68 = 1;
            }
        }
        if (arrived == 0) {
            return next;
        }
    }
    Finish();
    View(m_mob08)->m_accel1aa0 = m_move40.SavedAccel();
    NormalizeXZ(goalDir);
    MobSetFaceDir(m_mob08, &goalDir, 0);
    return next;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
