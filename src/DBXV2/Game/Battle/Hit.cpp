#include "Game/Battle/Hit.h"

#include <float.h>
#include <math.h>

#include "Game/Battle/Core/BtlStats.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobStateUtil.h"
#include "XG/HavokWorld.h"
#include "XG/MapBodyInfo.h"
#include "XG/MapHelper.h"
#include "XG/MapNode.h"

const XG::Game::Battle::MobHitTable* MobFindHitTable(const void* file, int id);  // sub_1400c82a0

namespace XG {
namespace Game {
namespace Battle {

// May throw: AddSensor and AddAttack unlock in a cleanup around it.
template <class T>
void QueueHavokCommand(HitHavokWorld* world, int hitId, Hit* owner,
                       void (Hit::*cb)(void*, void*, T*), T* payload);   // 0x140145440

// Of the physics library or on top of it. By address where the body was not read.
void sub_1403085b0(MapPhysicsWorld* world);  // carries out what was queued for the bodies
typedef void (*HitBodyCallback)();           // not called here
// GUESS: puts the bodies of `map` that are not in `used` back into the pool.
void sub_140145a20(Hit** self, std::vector<uint32_t>* used, std::unordered_map<uint32_t, uint32_t>* map, HitBodyCallback callback);
void sub_14014a7a0();
void sub_14014a6d0();
void sub_140c9ae10(const void* bodies, MapBodyId body, MapBodyInfo* info);  // fills the description of a body
// All bodies that touch the shape at that place.
int FindOverlaps(MapPhysicsWorld* world, void* shape, const Eva::EmMatrix* matrix, int filter, std::vector<uint32_t>* hits);  // 0x14030ab40
void SetBodyShape(HitHavokWorld* world, MapBodyId body, void* shape);                       // 0x140c9e430
void SetBodyPosition(HitHavokWorld* world, MapBodyId body, const MapVector4& pos, int arg4);  // 0x140c9c1e0
void sub_140c9e590(MapPhysicsWorld* world, MapBodyId body, int layer, int arg4);
void sub_14013e5f0(void* bodies, MapBodyId body, unsigned short key, HitAttackVolume* const* value);  // attaches a value
void NormalizeVector(Eva::EmVector* v);  // 0x140077b10

namespace {

// Minimal views of BattleManager (singleton 0x1415681c0), Shot::Manager
// (singleton 0x14157f960), and the Havok body table (0x141587a58) used by Hit.
struct HitBattleManager {
    int CheckNetPair(int defSlot, int atkSlot);  // sub_140156210
    int IsPlayerTeam(int mobSlot);               // sub_140156450
    int GetLocalTeamFlag();                      // nt_training_qol_140092050 (this = +0x7c)

    uint8_t m_pad00[0x7c];
    uint8_t m_teamInfo7c[0x39dc];
    Mob* GetMob(int slot) {
        return static_cast<unsigned int>(slot) < 14 ? m_mobs3a58[slot] : nullptr;
    }

    Mob* m_mobs3a58[14];       // +0x3a58
    uint8_t m_pad3ac8[0xfa0];
    void* m_unk4a68;           // +0x4a68
};

struct HitShotResource {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual const void* GetFileData();  // slot 4 (+0x20)
};

struct HitShotActor {
    uint8_t m_pad00[0x48];
    HitShotResource* m_bsaRes48;  // +0x48
    HitShotResource* m_bdmRes50;  // +0x50
};

struct HitShotManager {
    HitShotActor* GetShot(int ownerSlot, int shotIndex);  // sub_14025d5b0
};

struct HitHavokBody {
    float m_col0[4];       // +0x00..+0x0f
    float m_col1[4];       // +0x10..+0x1f
    float m_col2[4];       // +0x20..+0x2f
    float m_pos[4];        // +0x30..+0x3f
    uint8_t m_pad40[0x20];
    const HitHavokShape* m_shape60;  // +0x60
    uint8_t m_pad68[0x48];
};
static_assert(sizeof(HitHavokBody) == 0xb0, "hknpBody stride");

struct HitHavokBodyWorld {
    uint8_t m_pad00[0x20];
    const HitHavokBody* m_bodies20;  // +0x20
};

struct HitHavokWorldHolder {
    uint8_t m_pad00[0x70];
    const HitHavokBodyWorld* m_world70;  // +0x70
};

// External globals & helper functions referenced by Hit.
extern "C" {
extern HitBattleManager* g_battleManager;           // 0x1415681c0
extern HitShotManager* g_shotManager;               // 0x14157f960
extern HitHavokWorldHolder** g_havokWorldsBegin;    // 0x141587a58
extern HitHavokWorldHolder** g_havokWorldsEnd;      // 0x141587a60
extern int g_hitResetFlag;                          // 0x141580bc4

void HavokLockWorld();                              // sub_140ab7f80
void HavokUnlockWorld();                            // sub_140ab7fe0
int BcmGetEntryIndex(const void* bcmFile, const void* bcmEntry); // sub_140195e60
void PackFloat16(uint16_t* dst, const float* src, int count);    // sub_1400bb620
void ClearPhantomMapHelper(Hit** selfPtr, std::unordered_map<uint32_t, uint32_t>* map); // 0x140145c50
void ClearPhantomVecHelper(Hit** selfPtr, std::vector<uint32_t>* vec);                  // 0x140145d40
int GetLocalTeamFlag_140092050(void* teamInfo);     // nt_training_qol_140092050
}

const unsigned short kHitVolumeKey = 0x66;  // the key of a body that holds its volume

inline MapPhysicsWorld* GetPhysics(HitHavokWorld* world) { return reinterpret_cast<MapPhysicsWorld*>(world); }
inline void* GetBodies(HitHavokWorld* world) { return reinterpret_cast<uint8_t*>(world) + 0x10; }
inline MapBodyId GetId(uint32_t value) {
    MapBodyId id{MapBodyId::NoInit()};
    id.value = value;
    return id;
}
inline bool IsSimulated(const MapPhysicsWorld* world, MapBodyId body) {
    return world->IsBody(body.value & 0xffffff, body.value) && world->m_bodies[body.value & 0xffffff].m_unknown78 + 1 != 0;
}
inline MapVector4 ToPhysics(const HitVec4& v) {
    MapVector4 r;
    r.v = _mm_setr_ps(v.x, v.y, v.z, 0.0f);
    return r;
}

struct HitBodyPair {
    uint32_t m_first;
    uint32_t m_second;
};

using Eva::EmVector;

// Inline helper matching the IEEE-754 half-to-float unpack in UnpackNetHitData.
inline float UnpackFloat16(uint16_t h) {
    uint32_t bits;
    if ((h & 0x7fffu) == 0) {
        bits = static_cast<uint32_t>(h) << 16;
    } else {
        uint32_t sign = (static_cast<uint32_t>(h) >> 15);
        uint32_t mant = h & 0x3ffu;
        uint32_t exp = (((static_cast<uint32_t>(h) >> 10) & 0x1fu) + 0x70u) << 23;
        bits = exp | (((sign << 18) | mant) << 13);
    }
    float out;
    std::memcpy(&out, &bits, sizeof(out));
    return out;
}

inline Command* GetMobCommand(Mob* mob) {
    return *reinterpret_cast<Command**>(reinterpret_cast<uint8_t*>(mob) + 0x4e8);
}

inline const BdmFile* GetMobCmnBdm(Mob* mob) {
    return *reinterpret_cast<const BdmFile**>(reinterpret_cast<uint8_t*>(mob) + 0x4f0);
}

inline const BdmFile* GetMobCharaBdm(Mob* mob) {
    return *reinterpret_cast<const BdmFile**>(reinterpret_cast<uint8_t*>(mob) + 0x4f8);
}

inline const BdmFile* GetMobSkillBdm(Mob* mob, int skillSlot) {
    return reinterpret_cast<const BdmFile**>(reinterpret_cast<uint8_t*>(mob) + 0x500)[skillSlot];
}

inline void ResetAttackSlot(HitAttackVolume* v) {
    std::memset(v, 0, sizeof(*v));
    v->m_priority70 = -1;
    v->m_hitId74 = -1;
    v->m_layer78 = HIT_LAYER_NONE;
    v->m_bcmEntryIndexA0 = -1;
    v->m_skillSlotA4 = -1;
    v->m_unkD8 = -1;
    v->m_targetMobSlotDA = -1;
    v->m_shotOwnerB8 = -1;
    v->m_shotIndexBC = -1;
}

inline void ResetSensorSlot(HitSensorVolume* s) {
    s->m_hitId70 = -1;
    s->m_mob78 = nullptr;
    s->m_callback80 = nullptr;
    s->m_callbackUserData88 = nullptr;
    s->m_unk90 = 0;
}

}  // namespace

// 0x140145640
Hit::Hit()
    : m_mode08(0),
      m_attackCount0c(0),
      m_attackLockE010(0),
      m_sensorCountE038(0),
      m_sensorLock18040(0),
      m_results18080(),
      m_unk421b0(nullptr),
      m_hasPhantoms421b8(0) {
    std::memset(m_resultCount18068, 0, sizeof(m_resultCount18068));
    std::memset(m_results18080, 0, sizeof(m_results18080));
    m_havokWorld42098 = nullptr;
}

// 0x140145ea0
Hit::~Hit() {
    DisconnectHavok();
}

// 0x140145fe0
void Hit::AddSensor(const HitSensorVolume& sensor) {
    XG::MonitorLock lock(m_sensorLock18040);
    if (m_sensorCountE038 < 256) {
        m_sensorsE040[m_sensorCountE038] = sensor;
        QueueHavokCommand(m_havokWorld42098, sensor.m_hitId70, this,
                          &Hit::OnSensorCommandCallback, &m_sensorsE040[m_sensorCountE038]);
        ++m_sensorCountE038;
    }
}

// 0x1401460f0
void Hit::AddAttack(const HitAttackVolume& attack, int fillFromMob) {
    HitAttackVolume local = attack;
    if (fillFromMob != 0 && g_battleManager != nullptr &&
        static_cast<unsigned int>(attack.m_ownerMobSlot7c) < 14u) {
        Mob* mob = g_battleManager->m_mobs3a58[attack.m_ownerMobSlot7c];
        if (mob != nullptr) {
            Command* cmd = GetMobCommand(mob);
            if (cmd != nullptr) {
                if (cmd->m_bufferedResultEA0.m_bcmFile08 != nullptr &&
                    cmd->m_bufferedResultEA0.m_bcmEntry10 != nullptr) {
                    local.m_bcmEntryIndexA0 = BcmGetEntryIndex(
                        cmd->m_bufferedResultEA0.m_bcmFile08, cmd->m_bufferedResultEA0.m_bcmEntry10);
                }
                const int skill = (cmd->m_bufferedResultEA0.m_flags00 >> 8) & 0xf;  // 0 for none
                int slot = -1;
                if (skill != 0) slot = skill - 1;
                local.m_skillSlotA4 = slot;
            }
            local.m_damageScaleA8 = mob->vf28();
        }
    }

    XG::MonitorLock lock(m_attackLockE010);
    if (m_attackCount0c >= 256) return;
    m_attacks10[m_attackCount0c] = local;
    QueueHavokCommand(m_havokWorld42098, attack.m_hitId74, this,
                      &Hit::OnAttackCommandCallback, &m_attacks10[m_attackCount0c]);
    ++m_attackCount0c;
}

// 0x140146350
void Hit::QueueHitResult(int category, const HitResultEntry& entry) {
    int& count = m_resultCount18068[category];
    if (count >= 256) {
        return;
    }
    if (entry.m_priority30 >= 0) {
        for (int i = 0; i < count; ++i) {
            HitResultEntry& cur = m_results18080[category][i];
            if (cur.m_hitId50 == entry.m_hitId50 && cur.m_defender40 == entry.m_defender40) {
                if (cur.m_priority30 < entry.m_priority30) {
                    m_results18080[category][i] = entry;
                }
                return;
            }
        }
    }
    m_results18080[category][count] = entry;
    ++count;
}

// 0x140146520
void Hit::FlushImpulses() {
    for (HitQueuedImpulse& impulse : m_impulses42080) {
        MapNode* node = impulse.m_node00;
        node->ApplyImpulse(&impulse.m_impulse10, reinterpret_cast<const Eva::EmVector*>(reinterpret_cast<uint8_t*>(node) + 0x180), 0);
    }
    m_impulses42080.clear();
}

// 0x140146590
void Hit::ProcessReceivedNetHits() {
    NeHit* net = NeHit::GetInstancePtr();
    std::vector<HitData> received;
    net->GetReceived(received);
    net->ClearReceived();
    for (std::vector<HitData>::iterator it = received.begin(); it != received.end(); ++it) {
        HitResultEntry entry;
        std::memset(&entry, 0, sizeof(entry));
        if (UnpackNetHitData(&(*it), &entry) != 0) {
            QueueHitResult(GetHitLayerCategory(entry.m_defenderLayer34), entry);
        }
    }
}

// 0x140146710. Runs between two steps of the physics world: moves the body of an attack or makes it.
void Hit::OnAttackCommandCallback(void*, void*, HitAttackVolume* attack) {
    if (attack == nullptr) return;
    HitHavokWorld* world = m_havokWorld42098;
    HitAttackVolume* value = attack;
    if (world == nullptr || attack->m_hitId74 == -1) return;
    MapBodyId body{MapBodyId::NoInit()};
    const uint32_t& id = reinterpret_cast<const uint32_t&>(attack->m_hitId74);
    std::unordered_map<uint32_t, uint32_t>::iterator found = m_attackMap42130.find(id);
    if (found != m_attackMap42130.end()) {
        body.value = found->second;
        if (!IsSimulated(GetPhysics(world), body)) {
            sub_140c80c50(GetPhysics(world), &body, 1, 1, 0);
        }
        if (attack->GetUpdates() & HIT_ATTACK_NEW_SHAPE) {
            if (void* shape = CreateShape(attack)) {
                SetBodyShape(m_havokWorld42098, body, shape);
                sub_140ab7e60(shape);
            }
        }
        if (attack->GetUpdates() & HIT_ATTACK_NEW_LAYER) {
            sub_140c9e590(GetPhysics(m_havokWorld42098), body, attack->m_layer78, 0);
        }
        if (attack->GetUpdates() & HIT_ATTACK_NEW_OWNER) {
            sub_14013e5f0(GetBodies(m_havokWorld42098), body, kHitVolumeKey, &value);
        }
        const MapVector4 pos = ToPhysics(attack->m_shape00.m_pos10);
        SetBodyPosition(m_havokWorld42098, body, pos, 0);
        sub_14013e5f0(GetBodies(m_havokWorld42098), body, kHitVolumeKey, &value);
        m_vec420a0.push_back(body.value);
        return;
    }
    void* shape = CreateShape(attack);
    if (shape == nullptr) return;
    HitAttackVolume* volume = attack;
    if (m_vec420d0.empty()) {
        body = CreateBody(shape, attack);
    } else {
        // One that an earlier attack does not need any more.
        body.value = m_vec420d0.back();
        m_vec420d0.pop_back();
        sub_140c9e590(GetPhysics(m_havokWorld42098), body, attack->m_layer78, 0);
        SetBodyShape(m_havokWorld42098, body, shape);
        const MapVector4 pos = ToPhysics(attack->m_shape00.m_pos10);
        SetBodyPosition(m_havokWorld42098, body, pos, 0);
    }
    if (body.IsValid()) {
        sub_140c80c50(GetPhysics(m_havokWorld42098), &body, 1, 1, 0);
        sub_14013e5f0(GetBodies(m_havokWorld42098), body, kHitVolumeKey, &volume);
    }
    m_attackMap42130.insert(std::make_pair(id, body.value));
    m_vec420a0.push_back(body.value);
    sub_140ab7e60(shape);
}

// 0x140146d90. Each pair of attacks that overlap in this frame, in both directions.
void Hit::ResolveOverlaps(float) {
    if (m_attackCount0c == 0) return;
    sub_1403085b0(GetPhysics(m_havokWorld42098));
    if (m_havokWorld42098 != nullptr) {
        Hit* self = this;
        sub_140145a20(&self, &m_vec420a0, &m_attackMap42130, &sub_14014a7a0);
        sub_140145a20(&self, &m_vec420b8, &m_sensorMap42170, &sub_14014a6d0);
    }
    std::vector<HitBodyPair> pairs;
    for (const uint32_t& id : m_vec420a0) {
        const MapPhysicsWorld* world = GetPhysics(m_havokWorld42098);
        if (!world->IsBody(id & 0xffffff, id)) continue;
        Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
        const __m128* transform = reinterpret_cast<const __m128*>(&world->m_bodies[id & 0xffffff]);
        const __m128 row0 = _mm_loadu_ps(&transform[0].m128_f32[0]);
        const __m128 row1 = _mm_loadu_ps(&transform[1].m128_f32[0]);
        const __m128 row2 = _mm_loadu_ps(&transform[2].m128_f32[0]);
        const __m128 row3 = _mm_loadu_ps(&transform[3].m128_f32[0]);
        matrix.r[0] = _mm_setr_ps(row0.m128_f32[0], row0.m128_f32[1], row0.m128_f32[2], row0.m128_f32[3]);
        matrix.r[1] = _mm_setr_ps(row1.m128_f32[0], row1.m128_f32[1], row1.m128_f32[2], row1.m128_f32[3]);
        matrix.r[2] = _mm_setr_ps(row2.m128_f32[0], row2.m128_f32[1], row2.m128_f32[2], row2.m128_f32[3]);
        matrix.r[3] = _mm_setr_ps(row3.m128_f32[0], row3.m128_f32[1], row3.m128_f32[2], row3.m128_f32[3]);
        void* shape;
        int filter;
        {
            MapBodyInfo info;
            sub_140c9ae10(GetBodies(m_havokWorld42098), GetId(id), &info);
            shape = info.m_shape;
            filter = info.m_unknown10;
        }
        std::vector<uint32_t> hits;
        if (FindOverlaps(GetPhysics(m_havokWorld42098), shape, &matrix, filter, &hits)) {
            for (const uint32_t& hit : hits) {
                HitBodyPair pair = {id, hit};
                pairs.push_back(pair);
            }
        }
    }
    for (std::vector<HitBodyPair>::iterator it = pairs.begin(); it != pairs.end(); ++it) {
        ResolveHitOverlap(it->m_first, it->m_second);
        // The other direction, unless it is in the list as well.
        std::vector<HitBodyPair>::iterator other = pairs.begin();
        for (; other != pairs.end(); ++other) {
            if (other->m_first == it->m_second && other->m_second == it->m_first) break;
        }
        if (other == pairs.end()) {
            ResolveHitOverlap(it->m_second, it->m_first);
        }
    }
}

// 0x1401471c0
void Hit::DisconnectHavok() {
    if (m_havokWorld42098 != nullptr) {
        HavokLockWorld();
        m_havokWorld42098->m_lockA50.Lock();
        ClearHavokPhantoms();
        if (m_havokWorld42098 != nullptr) {
            m_havokWorld42098->m_lockA50.Unlock();
            m_havokWorld42098 = nullptr;
            HavokUnlockWorld();
        }
    }
}

// 0x140147230
unsigned int Hit::AllocHitId() {
    static XG::Monitor s_lock(0);
    static unsigned int s_nextId = 0xfffffffeu;
    XG::MonitorLock guard(s_lock);
    unsigned int id = ++s_nextId;
    if (id >= 0xffffffffu) {
        id = 0x10000u;
        s_nextId = 0x10000u;
    }
    return id;
}

// 0x1401472f0
int Hit::GetHitLayerCategory(int layer) {
    int result = 2;
    switch (layer) {
    case HIT_LAYER_ATTACK_PLAYER:
    case HIT_LAYER_SHOT_PLAYER:
    case HIT_LAYER_ATTACK_ENEMY:
    case HIT_LAYER_SHOT_ENEMY:
    case HIT_LAYER_AUX_34:
    case HIT_LAYER_AUX_35:
        result = 0;
        break;
    case HIT_LAYER_GUARD_PLAYER:
    case HIT_LAYER_GUARD_SHOT_PLAYER:
    case HIT_LAYER_GUARD_ENEMY:
    case HIT_LAYER_GUARD_SHOT_ENEMY:
        result = 1;
        break;
    case HIT_LAYER_SPECIAL_2A:
    case HIT_LAYER_SPECIAL_2B:
    case HIT_LAYER_SPECIAL_2C:
    case HIT_LAYER_SPECIAL_2D:
    case HIT_LAYER_SPECIAL_2E:
    case HIT_LAYER_SPECIAL_2F:
    case HIT_LAYER_SPECIAL_30:
    case HIT_LAYER_SPECIAL_31:
    case HIT_LAYER_SPECIAL_32:
    case HIT_LAYER_SPECIAL_33:
    case HIT_LAYER_SPECIAL_36:
    case HIT_LAYER_SPECIAL_37:
        result = 2;
        break;
    default:
        break;
    }
    return result;
}

// 0x140147360
int Hit::GetAttackLayer(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_ATTACK_PLAYER : HIT_LAYER_ATTACK_ENEMY;
}

// 0x140147390
int Hit::GetAuxLayer34_35(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_AUX_34 : HIT_LAYER_AUX_35;
}

// 0x1401473b0
int Hit::GetShotAttackLayer(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_SHOT_PLAYER : HIT_LAYER_SHOT_ENEMY;
}

// 0x1401473e0
int Hit::GetDefendLayer(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_ATTACK_ENEMY : HIT_LAYER_ATTACK_PLAYER;
}

// 0x140147410
int Hit::GetShotDefendLayer(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_SHOT_ENEMY : HIT_LAYER_SHOT_PLAYER;
}

// 0x140147440
int Hit::GetSpecialLayer2C_2D(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_SPECIAL_2C : HIT_LAYER_SPECIAL_2D;
}

// 0x140147460
int Hit::GetGuardAttackLayer(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_GUARD_PLAYER : HIT_LAYER_GUARD_ENEMY;
}

// 0x140147490
int Hit::GetSpecialLayer32_33(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_SPECIAL_32 : HIT_LAYER_SPECIAL_33;
}

// 0x1401474b0
int Hit::GetSpecialLayer30_31(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_SPECIAL_30 : HIT_LAYER_SPECIAL_31;
}

// 0x1401474d0
int Hit::GetSpecialLayer2A_2B(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_SPECIAL_2A : HIT_LAYER_SPECIAL_2B;
}

// 0x1401474f0
int Hit::GetGuardShotLayer(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_GUARD_SHOT_PLAYER : HIT_LAYER_GUARD_SHOT_ENEMY;
}

// 0x140147520
int Hit::GetSpecialLayer2E_2F(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_SPECIAL_2E : HIT_LAYER_SPECIAL_2F;
}

// 0x140147540
int Hit::GetGuardDefendLayer(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_GUARD_ENEMY : HIT_LAYER_GUARD_PLAYER;
}

// 0x140147570
int Hit::GetSpecialLayer36_37(const Mob* mob) {
    return g_battleManager->IsPlayerTeam(mob->GetIndex()) ? HIT_LAYER_SPECIAL_36 : HIT_LAYER_SPECIAL_37;
}

// 0x140147590
void Hit::Init(int mode, HitHavokWorld* world) {
    DisconnectHavok();
    m_mode08 = mode;
    m_impulses42080.clear();
    m_vec420a0.clear();
    m_vec420b8.clear();
    m_vec420d0.clear();
    m_vec420e8.clear();
    m_unk421b0 = nullptr;
    m_hasPhantoms421b8 = 0;
    g_hitResetFlag = 0;
    m_attackMap42130.clear();
    m_sensorMap42170.clear();
    if (world != nullptr) {
        m_havokWorld42098 = world;
    }
    ResetAll();
}

// 0x140147760
void Hit::ResetAll() {
    ResetFrame();
    std::memset(m_resultCount18068, 0, sizeof(m_resultCount18068));
    std::memset(m_results18080, 0, sizeof(m_results18080));
    g_hitResetFlag = 0;
}

// 0x1401478a0
void Hit::ResetFrame() {
    for (int i = 0; i < 256; ++i) {
        ResetAttackSlot(&m_attacks10[i]);
    }
    m_attackCount0c = 0;
    for (int i = 0; i < m_sensorCountE038; ++i) {
        ResetSensorSlot(&m_sensorsE040[i]);
    }
    m_sensorCountE038 = 0;
    m_vec420a0.clear();
    m_vec420b8.clear();
    m_impulses42080.clear();
    if (m_hasPhantoms421b8 != 0) {
        ClearHavokPhantoms();
    }
    m_hasPhantoms421b8 = 0;
}

// 0x1401479e0
void Hit::ForgetMob(Mob* mob) {
    for (int cat = 0; cat < 3; ++cat) {
        for (int i = 0; i < m_resultCount18068[cat]; ++i) {
            if (m_results18080[cat][i].m_defender40 == mob ||
                m_results18080[cat][i].m_attacker48 == mob) {
                m_results18080[cat][i].m_defender40 = nullptr;
                m_results18080[cat][i].m_attacker48 = nullptr;
            }
        }
    }
    for (int i = 0; i < m_attackCount0c; ++i) {
        if (m_attacks10[i].m_ownerMobSlot7c == mob->GetIndex()) {
            HitAttackVolume empty;
            empty.m_isShotDC = 0;
            m_attacks10[i] = empty;
        }
    }
    for (int i = 0; i < m_sensorCountE038; ++i) {
        if (m_sensorsE040[i].m_mob78 == mob) {
            ResetSensorSlot(&m_sensorsE040[i]);
        }
    }
}

// 0x140147c40
void Hit::SendNetHit(const HitResultEntry* entry) {
    if (entry->m_defender40 == nullptr || entry->m_defender40->IsLocal() != 0) {
        return;
    }
    if (entry->m_attacker48 == nullptr || entry->m_attacker48->IsRemote() != 0) {
        return;
    }
    if (CheckBdmNot22(entry) == 0) {
        return;
    }
    HitBattleManager* mgr = g_battleManager;
    if (mgr == nullptr) {
        return;
    }
    if (mgr->CheckNetPair(entry->m_defender40->GetIndex(), entry->m_attacker48->GetIndex()) == 0) {
        return;
    }

    int targetSlot = entry->m_defender40->GetSlot27cc();
    HitData data;
    HitDataWire* wire = reinterpret_cast<HitDataWire*>(&data);

    int defIdx = entry->m_defender40 ? entry->m_defender40->GetIndex() : -1;
    int atkIdx = entry->m_attacker48 ? entry->m_attacker48->GetIndex() : -1;

    PackFloat16(&wire->m_hitPosX08, &entry->m_hitPos00.x, 1);
    PackFloat16(&wire->m_hitPosY0a, &entry->m_hitPos00.y, 1);
    PackFloat16(&wire->m_hitPosZ0c, &entry->m_hitPos00.z, 1);
    PackFloat16(&wire->m_hitDirX0e, &entry->m_hitDir10.x, 1);
    PackFloat16(&wire->m_hitDirY10, &entry->m_hitDir10.y, 1);
    PackFloat16(&wire->m_hitDirZ12, &entry->m_hitDir10.z, 1);
    PackFloat16(&wire->m_atkPosX46, &entry->m_attackPos20.x, 1);
    PackFloat16(&wire->m_atkPosY48, &entry->m_attackPos20.y, 1);
    PackFloat16(&wire->m_atkPosZ4a, &entry->m_attackPos20.z, 1);

    wire->m_priority14 = static_cast<int16_t>(entry->m_priority30);
    wire->m_defLayer16 = static_cast<uint8_t>(entry->m_defenderLayer34);
    wire->m_atkLayer17 = static_cast<uint8_t>(entry->m_attackerLayer38);
    wire->m_bdmBank1a = static_cast<int16_t>(entry->m_bdmBank9c);
    wire->m_bdmEntryId1c = static_cast<int16_t>(entry->m_bdmEntryIdA0);
    wire->m_bcmEntryIdx1e = static_cast<int16_t>(entry->m_bcmEntryIndexA4);
    wire->m_skillSlot20 = static_cast<int16_t>(entry->m_skillSlot80);
    wire->m_defSlot18 = static_cast<uint8_t>(defIdx);
    wire->m_atkSlot19 = static_cast<uint8_t>(atkIdx);

    PackFloat16(&wire->m_damageScale22, &entry->m_damageScale84, 1);

    wire->m_unk24 = entry->m_unk88;
    wire->m_unk26 = entry->m_unk8a;
    wire->m_unk28 = entry->m_unk8c;
    wire->m_unk2a = entry->m_unk8e;
    wire->m_hitFlags2c = entry->m_hitFlags90;
    wire->m_shotOwner30 = static_cast<int16_t>(entry->m_shotOwnerA8);
    wire->m_shotIndex32 = static_cast<int16_t>(entry->m_shotIndexAC);
    wire->m_bsaEntryIdx34 = static_cast<int16_t>(entry->m_bsaEntryIndexB0);
    wire->m_bsaHitboxIdx36 = static_cast<int16_t>(entry->m_bsaHitboxIndexB4);
    wire->m_unk38 = static_cast<uint32_t>(entry->m_unkB8);
    wire->m_unk3c = entry->m_unkBC;
    wire->m_unk3e = entry->m_unkBE;
    wire->m_unk44 = static_cast<uint8_t>(entry->m_unkC4);
    wire->m_altSkillSlot40 = static_cast<int16_t>(entry->m_altSkillSlotD0);
    wire->m_altBcmIdx42 = static_cast<int16_t>(entry->m_altBcmIndexD4);
    wire->m_senderTeam45 = static_cast<uint8_t>(GetLocalTeamFlag_140092050(mgr->m_teamInfo7c));

    NeHit::GetInstancePtr()->Request(targetSlot, data, 1);
}

namespace {
// The place that a matrix moves a point to.
inline Eva::EmVector TransformPoint(Eva::EmVector v, const Eva::EmMatrix& m) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v.y), m.r[1])),
                                             _mm_mul_ps(_mm_set1_ps(v.z), m.r[2])),
                                  m.r[3]));
    return r;
}
}  // namespace

// 0x140147f30
void Hit::BuildShape(HitShape* out, const HitHavokShape* shape, const Eva::EmMatrix* xform) {
    switch (shape->m_shapeKind12) {
    case 2:
        out->m_type00 = 0;
        reinterpret_cast<Eva::EmVector&>(out->m_pos10) = xform->Row(3);
        out->m_size20.x = shape->m_radius18;
        break;
    case 3: {
        const Eva::EmVector a = TransformPoint(Eva::EmVector(shape->m_vertexA60[0], shape->m_vertexA60[1], shape->m_vertexA60[2],
                                                             shape->m_vertexA60[3]), *xform);
        const Eva::EmVector b = TransformPoint(Eva::EmVector(shape->m_vertexB70[0], shape->m_vertexB70[1], shape->m_vertexB70[2],
                                                             shape->m_vertexB70[3]), *xform);
        out->m_type00 = 1;
        reinterpret_cast<Eva::EmVector&>(out->m_pos10) = b;
        out->m_size20.x = shape->m_vertexA60[3];
        Eva::EmVector axis;
        _mm_store_ps(&axis.x, _mm_sub_ps(a.v, b.v));
        reinterpret_cast<Eva::EmVector&>(out->m_axisX30) = axis;
        reinterpret_cast<Eva::EmVector&>(out->m_axisY40) = Eva::EmMathConst::vW;
        break;
    }
    default:
        break;
    }
}

// 0x140148060
void Hit::BuildShapeFromBodyId(HitShape* out, uint32_t bodyId) {
    if (g_battleManager == nullptr || g_battleManager->m_unk4a68 == nullptr) {
        return;
    }
    if (static_cast<int>(g_havokWorldsEnd - g_havokWorldsBegin) <= 0) {
        return;
    }
    HitHavokWorldHolder* holder = g_havokWorldsBegin[0];
    if (holder == nullptr || holder->m_world70 == nullptr) {
        return;
    }
    const HitHavokBody& body = holder->m_world70->m_bodies20[bodyId & 0xffffffu];
    Eva::EmMatrix m;
    m.m[0][0] = body.m_col0[0]; m.m[0][1] = body.m_col0[1]; m.m[0][2] = body.m_col0[2]; m.m[0][3] = 0.0f;
    m.m[1][0] = body.m_col1[0]; m.m[1][1] = body.m_col1[1]; m.m[1][2] = body.m_col1[2]; m.m[1][3] = 0.0f;
    m.m[2][0] = body.m_col2[0]; m.m[2][1] = body.m_col2[1]; m.m[2][2] = body.m_col2[2]; m.m[2][3] = 0.0f;
    m.m[3][0] = body.m_pos[0];  m.m[3][1] = body.m_pos[1];  m.m[3][2] = body.m_pos[2];  m.m[3][3] = 1.0f;
    BuildShape(out, body.m_shape60, &m);
}

// 0x140148340
int Hit::UnpackNetHitData(const HitData* src, HitResultEntry* dst) {
    const HitDataWire* wire = reinterpret_cast<const HitDataWire*>(src);

    dst->m_hitPos00.x = UnpackFloat16(wire->m_hitPosX08);
    dst->m_hitPos00.y = UnpackFloat16(wire->m_hitPosY0a);
    dst->m_hitPos00.z = UnpackFloat16(wire->m_hitPosZ0c);
    dst->m_hitDir10.x = UnpackFloat16(wire->m_hitDirX0e);
    dst->m_hitDir10.y = UnpackFloat16(wire->m_hitDirY10);
    dst->m_hitDir10.z = UnpackFloat16(wire->m_hitDirZ12);
    dst->m_attackPos20.x = UnpackFloat16(wire->m_atkPosX46);
    dst->m_attackPos20.y = UnpackFloat16(wire->m_atkPosY48);
    dst->m_attackPos20.z = UnpackFloat16(wire->m_atkPosZ4a);

    dst->m_priority30 = wire->m_priority14;
    dst->m_defenderLayer34 = wire->m_defLayer16;
    dst->m_attackerLayer38 = wire->m_atkLayer17;

    Mob* defender = nullptr;
    Mob* attacker = nullptr;
    if (g_battleManager != nullptr) {
        if (wire->m_defSlot18 < 14) {
            defender = g_battleManager->m_mobs3a58[static_cast<signed char>(wire->m_defSlot18)];
        }
        if (wire->m_atkSlot19 < 14) {
            attacker = g_battleManager->m_mobs3a58[static_cast<signed char>(wire->m_atkSlot19)];
            if (attacker != nullptr) {
                if (g_battleManager->IsPlayerTeam(wire->m_senderTeam45) == 0) {
                    dst->m_defenderLayer34 = FlipHitLayer(dst->m_defenderLayer34);
                    dst->m_attackerLayer38 = FlipHitLayer(dst->m_attackerLayer38);
                }
            }
        }
    }

    dst->m_defender40 = defender;
    dst->m_attacker48 = attacker;
    dst->m_hitId50 = static_cast<int>(AllocHitId());
    dst->m_defenderUserPtr58 = nullptr;

    if (attacker != nullptr && wire->m_bdmBank1a == BDM_BANK_SHOT && g_shotManager != nullptr) {
        HitShotActor* shot = g_shotManager->GetShot(wire->m_shotOwner30, wire->m_shotIndex32);
        if (shot != nullptr && shot->m_bsaRes48 != nullptr) {
            const BsaFile* bsa = static_cast<const BsaFile*>(shot->m_bsaRes48->GetFileData());
            if (bsa != nullptr && bsa->m_entryTableOffset14 != 0 &&
                static_cast<unsigned int>(wire->m_bsaEntryIdx34) < bsa->m_entryCount12) {
                const uint32_t* entryOffs = reinterpret_cast<const uint32_t*>(
                    reinterpret_cast<const uint8_t*>(bsa) + bsa->m_entryTableOffset14);
                uint32_t entryOff = entryOffs[wire->m_bsaEntryIdx34];
                if (entryOff != 0) {
                    const BsaEntry* entry = reinterpret_cast<const BsaEntry*>(
                        reinterpret_cast<const uint8_t*>(bsa) + entryOff);
                    if (entry != nullptr && entry->m_sectionOffset24 != 0) {
                        const BsaSection* sec = reinterpret_cast<const BsaSection*>(
                            reinterpret_cast<const uint8_t*>(entry) + entry->m_sectionOffset24);
                        if (sec != nullptr) {
                            for (unsigned int i = 0; i < entry->m_sectionCount22; ++i, ++sec) {
                                if (sec->m_type00 == 3) {
                                    if (static_cast<unsigned int>(wire->m_bsaHitboxIdx36) < sec->m_itemCount06 &&
                                        sec->m_itemOffset0c != 0) {
                                        const BsaHitboxItem* items = reinterpret_cast<const BsaHitboxItem*>(
                                            reinterpret_cast<const uint8_t*>(sec) + sec->m_itemOffset0c);
                                        if (items != nullptr) {
                                            const BsaHitboxItem* item = &items[wire->m_bsaHitboxIdx36];
                                            if (item != nullptr) {
                                                dst->m_attackerUserPtr60 = const_cast<BsaHitboxItem*>(item);
                                            }
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    const BdmFile* bdm = ResolveBdmFile(attacker, wire->m_bdmBank1a, wire->m_skillSlot20,
                                        wire->m_shotOwner30, wire->m_shotIndex32);
    dst->m_bdmFile68 = bdm;
    if (bdm != nullptr) {
        dst->m_bdmEntry70 = bdm->FindEntry(wire->m_bdmEntryId1c);
    }

    dst->m_skillSlot80 = wire->m_skillSlot20;
    if (attacker != nullptr) {
        dst->m_bcmEntry78 = LookupBcmEntry(attacker, wire->m_skillSlot20, wire->m_bcmEntryIdx1e);
    }

    dst->m_damageScale84 = UnpackFloat16(wire->m_damageScale22);
    dst->m_unk88 = wire->m_unk24;
    dst->m_unk8a = wire->m_unk26;
    dst->m_unk8c = wire->m_unk28;
    dst->m_unk8e = wire->m_unk2a;
    dst->m_hitFlags90 = wire->m_hitFlags2c;
    dst->m_bdmBank9c = wire->m_bdmBank1a;
    dst->m_bdmEntryIdA0 = wire->m_bdmEntryId1c;
    dst->m_bcmEntryIndexA4 = wire->m_bcmEntryIdx1e;
    dst->m_shotOwnerA8 = wire->m_shotOwner30;
    dst->m_shotIndexAC = wire->m_shotIndex32;
    dst->m_bsaEntryIndexB0 = wire->m_bsaEntryIdx34;
    dst->m_bsaHitboxIndexB4 = wire->m_bsaHitboxIdx36;
    dst->m_unkB8 = static_cast<int>(wire->m_unk38);
    dst->m_unkBC = wire->m_unk3c;
    dst->m_unkBE = wire->m_unk3e;
    dst->m_unkC4 = wire->m_unk44;
    dst->m_altSkillSlotD0 = wire->m_altSkillSlot40;
    dst->m_altBcmIndexD4 = wire->m_altBcmIdx42;
    if (attacker != nullptr) {
        dst->m_altBcmEntryC8 = LookupBcmEntry(attacker, wire->m_altSkillSlot40, wire->m_altBcmIdx42);
    }
    return 1;
}

// 0x140148ec0
const BcmEntry* Hit::LookupBcmEntry(Mob* attacker, int skillSlot, int entryIdx) {
    if (attacker != nullptr && entryIdx > -1) {
        if (Command* cmd = GetMobCommand(attacker)) {
            BcmFile* bcm = skillSlot == -1 || skillSlot == 9 ? cmd->m_baseBcmD50 : cmd->m_skillBcmD58[skillSlot];
            if (bcm != nullptr) {
                return &bcm->GetRootEntry()[entryIdx];
            }
        }
    }
    return nullptr;
}

// 0x140148f30
const BdmFile* Hit::ResolveBdmFile(Mob* attacker, int bdmBank, int skillSlot,
                                   int shotOwner, int shotIdx) {
    if (attacker == nullptr) {
        return nullptr;
    }
    const BdmFile* result = nullptr;
    switch (bdmBank) {
    case BDM_BANK_CMN:
        result = GetMobCmnBdm(attacker);
        break;
    case BDM_BANK_CHARA:
        result = GetMobCharaBdm(attacker);
        break;
    case BDM_BANK_SKILL:
        if (static_cast<unsigned int>(skillSlot) <= 8u) {
            result = GetMobSkillBdm(attacker, skillSlot);
        }
        break;
    case BDM_BANK_SHOT:
        if (g_shotManager != nullptr) {
            HitShotActor* shot = g_shotManager->GetShot(shotOwner, shotIdx);
            if (shot != nullptr && shot->m_bdmRes50 != nullptr) {
                result = static_cast<const BdmFile*>(shot->m_bdmRes50->GetFileData());
            }
        }
        break;
    default:
        break;
    }
    return result;
}

// 0x140148fe0
int Hit::FlipHitLayer(int layer) {
    int result = layer;
    switch (layer) {
    case HIT_LAYER_ATTACK_PLAYER:     result = HIT_LAYER_ATTACK_ENEMY; break;
    case HIT_LAYER_SHOT_PLAYER:       result = HIT_LAYER_SHOT_ENEMY; break;
    case HIT_LAYER_ATTACK_ENEMY:      result = HIT_LAYER_ATTACK_PLAYER; break;
    case HIT_LAYER_SHOT_ENEMY:        result = HIT_LAYER_SHOT_PLAYER; break;
    case HIT_LAYER_GUARD_PLAYER:      result = HIT_LAYER_GUARD_ENEMY; break;
    case HIT_LAYER_GUARD_SHOT_PLAYER: result = HIT_LAYER_GUARD_SHOT_ENEMY; break;
    case HIT_LAYER_GUARD_ENEMY:       result = HIT_LAYER_GUARD_PLAYER; break;
    case HIT_LAYER_GUARD_SHOT_ENEMY:  result = HIT_LAYER_GUARD_SHOT_PLAYER; break;
    case HIT_LAYER_SPECIAL_2A:        result = HIT_LAYER_SPECIAL_2B; break;
    case HIT_LAYER_SPECIAL_2B:        result = HIT_LAYER_SPECIAL_2A; break;
    case HIT_LAYER_SPECIAL_2C:        result = HIT_LAYER_SPECIAL_2D; break;
    case HIT_LAYER_SPECIAL_2D:        result = HIT_LAYER_SPECIAL_2C; break;
    case HIT_LAYER_SPECIAL_2E:        result = HIT_LAYER_SPECIAL_2F; break;
    case HIT_LAYER_SPECIAL_2F:        result = HIT_LAYER_SPECIAL_2E; break;
    case HIT_LAYER_SPECIAL_30:        result = HIT_LAYER_SPECIAL_31; break;
    case HIT_LAYER_SPECIAL_31:        result = HIT_LAYER_SPECIAL_30; break;
    case HIT_LAYER_SPECIAL_32:        result = HIT_LAYER_SPECIAL_33; break;
    case HIT_LAYER_SPECIAL_33:        result = HIT_LAYER_SPECIAL_32; break;
    case HIT_LAYER_AUX_34:            result = HIT_LAYER_AUX_35; break;
    case HIT_LAYER_AUX_35:            result = HIT_LAYER_AUX_34; break;
    case HIT_LAYER_SPECIAL_36:        result = HIT_LAYER_SPECIAL_37; break;
    case HIT_LAYER_SPECIAL_37:        result = HIT_LAYER_SPECIAL_36; break;
    default: break;
    }
    return result;
}

// 0x140149120
int Hit::CheckBdmNot22(const HitResultEntry* entry) {
    const BdmEntry* bdm = entry->m_bdmEntry70;
    int found22 = 0;
    if (bdm != nullptr) {
        for (int i = 0; i < 10; ++i) {
            const BdmSubEntry* sub = &bdm->m_subEntries[i];
            if (sub != nullptr) {
                if (sub->m_damageType00 != 0x16) {
                    return 1;
                }
                found22 = 1;
            }
        }
        if (found22 != 0) {
            return 0;
        }
    }
    return 1;
}

namespace {

inline const EmVector& Vec(const HitVec4& v) { return reinterpret_cast<const EmVector&>(v); }

inline EmVector Sub(const EmVector& a, const EmVector& b) {
    EmVector r = a;
    r.v = _mm_sub_ps(r.v, b.v);
    return r;
}
inline EmVector Mul(float t, const EmVector& a) {
    EmVector r = a;
    r.v = _mm_mul_ps(r.v, _mm_set1_ps(t));
    return r;
}
inline EmVector Add(const EmVector& a, const EmVector& b) {
    EmVector r = a;
    r.v = _mm_add_ps(r.v, b.v);
    return r;
}
inline EmVector Cross(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}
inline float Dot(const EmVector& a, const EmVector& b) { return a.y * b.y + a.x * b.x + a.z * b.z; }
inline float LengthSquared(const EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
inline float Length(const EmVector& v) { return sqrtf(LengthSquared(v)); }
// The game also has this one as a function of its own (0x140077b10).
__forceinline float Normalize(EmVector* v) {
    EmVector n = *v;
    const float length = Length(n);
    if (length != 0.0f) {
        const float scale = 1.0f / length;
        v->v = _mm_mul_ps(v->v, _mm_set1_ps(scale));
    }
    return length;
}
inline bool IsZero(const EmVector& v) {
    const EmVector& zero = Eva::EmMathConst::vZero;
    return !(v.x != zero.x || v.y != zero.y || v.z != zero.z || v.w != zero.w);
}
inline EmVector Rotate(EmVector v, const HitShape& basis) {
    EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), Vec(basis.m_axisY40).v),
                                _mm_mul_ps(_mm_set1_ps(v.x), Vec(basis.m_axisX30).v)),
                     _mm_mul_ps(_mm_set1_ps(v.z), Vec(basis.m_axisZ50).v));
    return r;
}
inline float Min(float a, float b) { return a < b ? a : b; }
inline float Clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline void SetHitPos(EmVector* out, const EmVector& v) {
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
    out->w = v.w;
}

}  // namespace

// 0x140149390. Both ids are bodies of attack volumes: the one that is hit, and the one that hits.
void Hit::ResolveHitOverlap(const uint32_t& defenderBody, const uint32_t& attackerBody) {
    HitAttackVolume* defender = nullptr;
    unsigned int index = defenderBody & 0xffffff;
    if (HitAttackVolume** value = m_havokWorld42098->m_properties98.Find<HitAttackVolume*>(index, kHitVolumeKey)) {
        defender = *value;
    }
    HitAttackVolume* attacker = nullptr;
    index = attackerBody & 0xffffff;
    if (HitAttackVolume** value = m_havokWorld42098->m_properties98.Find<HitAttackVolume*>(index, kHitVolumeKey)) {
        attacker = *value;
    }
    if (defender == nullptr || attacker == nullptr) return;
    if (defender->m_layer78 == HIT_LAYER_NONE || attacker->m_layer78 == HIT_LAYER_NONE) return;
    if (!(defender->m_hitFlagsB4 & 0x40000) && !(attacker->m_hitFlagsB4 & 0x40000)) {
        int selfOnly = 0;
        if ((defender->m_hitFlagsB4 & 0x8000) || (attacker->m_hitFlagsB4 & 0x8000)) selfOnly = 1;
        const int defenderSlot = defender->m_ownerMobSlot7c;
        const int attackerSlot = attacker->m_ownerMobSlot7c;
        if (selfOnly) {
            if (defenderSlot != attackerSlot) return;
        } else {
            if (defenderSlot == attackerSlot) return;
        }
    }
    if (defender->m_targetMobSlotDA == 0xe || attacker->m_targetMobSlotDA == 0xe) return;
    if (defender->m_targetMobSlotDA >= 0 && attacker->m_ownerMobSlot7c != defender->m_targetMobSlotDA) return;
    if (attacker->m_targetMobSlotDA >= 0 && defender->m_ownerMobSlot7c != attacker->m_targetMobSlotDA) return;

    HitBattleManager* manager = g_battleManager;
    Mob* defenderMob = nullptr;
    Mob* attackerMob = nullptr;
    if (manager != nullptr) {
        if (MobStateUtil::IsMobIndex(defender->m_ownerMobSlot7c)) {
            defenderMob = manager->GetMob(defender->m_ownerMobSlot7c);
        }
        if (MobStateUtil::IsMobIndex(attacker->m_ownerMobSlot7c)) {
            attackerMob = manager->GetMob(attacker->m_ownerMobSlot7c);
        }
    }

    __declspec(align(16)) HitResultEntry entry;
    std::memset(&entry, 0, sizeof(entry));
    EmVector& dir = entry.m_hitDir10;
    const EmVector defenderCenter = Vec(defender->m_shape00.m_pos10);
    const EmVector attackerCenter = Vec(attacker->m_shape00.m_pos10);
    const EmVector& defenderPos = defenderMob ? defenderMob->GetPos1a70() : defenderCenter;
    const EmVector& attackerPos = attackerMob ? attackerMob->GetPos1a70() : attackerCenter;
    dir = Sub(defenderPos, attackerPos);
    if (attacker->m_isShotDC == 1 && LengthSquared(Sub(defenderPos, attackerPos)) <= FLT_MIN) {
        dir = Sub(Vec(defender->m_shape00.m_pos10), Vec(attacker->m_shape00.m_pos10));
    }
    Normalize(&dir);
    // Where the volumes touch, on the surface of the first.
    const HitShape& shape = defender->m_shape00;
    const HitShape& other = attacker->m_shape00;
    EmVector& pos = entry.m_hitPos00;
    switch (shape.m_type00) {
    case 0: {
        EmVector dir = Sub(Vec(other.m_pos10), Vec(shape.m_pos10));
        Normalize(&dir);
        SetHitPos(&pos, Add(Vec(shape.m_pos10), Mul(shape.m_size20.x, dir)));
        break;
    }
    case 1: {
        EmVector dist = Sub(Vec(other.m_pos10), Vec(shape.m_pos10));
        EmVector axis = Sub(Vec(shape.m_axisX30), Vec(shape.m_axisY40));
        switch (other.m_type00) {
        case 0: {
            const float half = Normalize(&axis) * 0.5f;
            const float t = Clamp(Dot(axis, dist), -half, half);
            EmVector point = Add(Vec(shape.m_pos10), Mul(t, axis));
            EmVector dir = Sub(Vec(other.m_pos10), point);
            Normalize(&dir);
            pos = Add(pos, Add(Mul(shape.m_size20.x, dir), point));
            break;
        }
        case 1: {
            EmVector otherAxis = Sub(Vec(other.m_axisX30), Vec(other.m_axisY40));
            pos.v = Vec(shape.m_pos10).v;
            EmVector normal = Cross(axis, otherAxis);
            if (!IsZero(normal)) {
                const float length = Length(axis);
                float t = Dot(Cross(dist, otherAxis), normal) / LengthSquared(normal);
                const float low = Length(dist) * (-1.0f / length);
                if (t < low) {
                    t = low;
                } else {
                    const float high = Length(Vec(shape.m_axisX30)) * (1.0f / length);
                    if (t > high) t = high;
                }
                pos = Add(pos, Mul(t, axis));
            }
            break;
        }
        default: {
            EmVector point;
            point.v = Vec(shape.m_pos10).v;
            if (!IsZero(axis)) {
                Normalize(&axis);
                point = Add(point, Mul(Dot(axis, dist), axis));
            }
            SetHitPos(&pos, Mul(0.5f, Add(point, Vec(other.m_pos10))));
            break;
        }
        }
        break;
    }
    case 2: {
        EmVector dist = Sub(Vec(other.m_pos10), Vec(shape.m_pos10));
        EmVector extent = Rotate(Vec(shape.m_size20), shape);
        EmVector offset(Clamp(dist.x, -extent.x, extent.x), Clamp(dist.y, -extent.y, extent.y),
                        Clamp(dist.z, -extent.z, extent.z), 1.0f);
        pos = Add(Vec(shape.m_pos10), offset);
        break;
    }
    default:
        pos = Vec(shape.m_pos10);
        break;
    }
    dir.w = 1.0f;

    if (defenderMob != nullptr &&
        (defenderMob->m_mode40 == 1 || defenderMob->m_mode40 == 2 || defenderMob->GetFormKind() == 0xc)) {
        const EmVector& center = attackerMob ? attackerMob->GetCenterPos() : EmVector(Vec(attacker->m_shape00.m_pos10));
        entry.m_hitPos00 = Vec(attacker->m_shape00.m_pos10);
        dir = Sub(center, Vec(attacker->m_shape00.m_pos10));
        Normalize(&dir);
        dir.w = 1.0f;
    }

    entry.m_attackPos20 = Vec(attacker->m_shape00.m_pos10);
    entry.m_priority30 = defender->m_priority70;
    entry.m_defenderLayer34 = defender->m_layer78;
    entry.m_attackerLayer38 = attacker->m_layer78;
    entry.m_defender40 = defenderMob;
    entry.m_attacker48 = attackerMob;
    entry.m_hitId50 = attacker->m_hitId74;
    entry.m_defenderUserPtr58 = defender->m_userPtr90;
    entry.m_attackerUserPtr60 = attacker->m_userPtr90;
    entry.m_bdmFile68 = ResolveBdmFile(attackerMob, attacker->m_bdmBank98, attacker->m_skillSlotA4,
                                       attacker->m_shotOwnerB8, attacker->m_shotIndexBC);
    if (entry.m_bdmFile68 != nullptr) {
        entry.m_bdmEntry70 =
            reinterpret_cast<const BdmEntry*>(MobFindHitTable(entry.m_bdmFile68, attacker->m_bdmEntryId9c));
        if (attackerMob != nullptr) {
            entry.m_bcmEntry78 = LookupBcmEntry(attackerMob, attacker->m_skillSlotA4, attacker->m_bcmEntryIndexA0);
        }
    } else if (attackerMob != nullptr) {
        return;
    }
    entry.m_skillSlot80 = attacker->m_skillSlotA4;
    entry.m_damageScale84 = attacker->m_damageScaleA8;
    entry.m_unk88 = attacker->m_unkAC;
    entry.m_unk8a = attacker->m_unkAE;
    entry.m_unk8c = attacker->m_unkB0;
    entry.m_unk8e = attacker->m_unkB2;
    entry.m_hitFlags90 = attacker->m_hitFlagsB4;
    entry.m_bdmBank9c = attacker->m_bdmBank98;
    entry.m_bdmEntryIdA0 = attacker->m_bdmEntryId9c;
    entry.m_bcmEntryIndexA4 = attacker->m_bcmEntryIndexA0;
    entry.m_shotOwnerA8 = attacker->m_shotOwnerB8;
    entry.m_shotIndexAC = attacker->m_shotIndexBC;
    entry.m_bsaEntryIndexB0 = attacker->m_bsaEntryIndexC0;
    entry.m_bsaHitboxIndexB4 = attacker->m_bsaHitboxIndexC4;
    entry.m_unkB8 = attacker->m_unkC8;
    entry.m_unkBC = attacker->m_unkCC;
    entry.m_unkC0 = attacker->m_unkD0;
    entry.m_unkBE = attacker->m_unkCE;
    entry.m_unkC2 = defender->m_unkD8;
    entry.m_isShotD8 = attacker->m_isShotDC;
    if (entry.m_defenderLayer34 == HIT_LAYER_SPECIAL_2A && entry.m_attackerLayer38 == HIT_LAYER_GUARD_ENEMY) {
        entry.m_isGuardSpecial94 = 1;
        if (defender->m_hitFlagsB4 & 0x4000) entry.m_isGuardFlag98 = 1;
    }
    if (attackerMob != nullptr && (attackerMob->m_flags5c & 0x10)) {
        entry.m_altBcmEntryC8 =
            LookupBcmEntry(attackerMob, attackerMob->GetOverrideSlot(), attackerMob->GetOverrideValue1e4());
        entry.m_altSkillSlotD0 = attackerMob->GetOverrideSlot();
        entry.m_altBcmIndexD4 = attackerMob->GetOverrideValue1e4();
    } else {
        entry.m_altBcmEntryC8 = nullptr;
        entry.m_altSkillSlotD0 = -1;
        entry.m_altBcmIndexD4 = -1;
    }

    // The machine of the attacker decides, or this one when both fighters are remote.
    if ((entry.m_attacker48 != nullptr && entry.m_attacker48->IsLocal()) ||
        (entry.m_defender40 != nullptr && entry.m_attacker48 != nullptr && entry.m_defender40->IsRemote() &&
         entry.m_attacker48->IsRemote()) ||
        CheckBdmNot22(&entry) == 0) {
        GetInstancePtr()->QueueHitResult(GetHitLayerCategory(entry.m_defenderLayer34), entry);
    }
    if (defender->m_onHitCallback80 != nullptr) {
        defender->m_onHitCallback80(defender->m_callbackUserData88, &entry);
    }
}

// 0x14014a0a0. A fighter runs into an object of the map: it is pushed or breaks later.
void Hit::DispatchHavokOverlap(const uint32_t* sensorBody, const uint32_t* mapBody) {
    MapNode* node = static_cast<MapNode*>(GetBodyNode(GetPhysics(m_havokWorld42098), *mapBody));
    if (node == nullptr) return;
    HitSensorVolume* sensor = nullptr;
    const unsigned int index = *sensorBody & 0xffffff;
    if (HitSensorVolume** value = m_havokWorld42098->m_properties98.Find<HitSensorVolume*>(index, kHitVolumeKey)) {
        sensor = *value;
    }
    Mob* mob = sensor != nullptr ? sensor->m_mob78 : nullptr;
    MapBodyInfo sensorInfo;
    sub_140c9ae10(GetBodies(m_havokWorld42098), GetId(*sensorBody), &sensorInfo);
    MapBodyInfo mapInfo;
    sub_140c9ae10(GetBodies(m_havokWorld42098), GetId(*mapBody), &mapInfo);
    if (mob != nullptr && mapInfo.m_unknown10 == 9 && mob->m_mode40 != 1 && mob->m_mode40 != 2) return;
    if (node->m_flags & 0x400000) return;
    if (node->m_breakable != 0 && node->m_break_time <= 0.0f) {
        node->m_flags |= 0x10000000;
        if (mob != nullptr && g_hitResetFlag == 0) {
            Core::BtlStats::GetInstancePtr()->Add8E8(mob->m_index44);
        }
        g_hitResetFlag = 1;
    }
    if (mapInfo.m_motion_type != 2) return;

    HitMapContact contact;
    contact.m_unk28 = nullptr;
    const EmVector sensorPos(sensorInfo.m_position.x, sensorInfo.m_position.y, sensorInfo.m_position.z, sensorInfo.m_position.w);
    const EmVector mapPos(mapInfo.m_position.x, mapInfo.m_position.y, mapInfo.m_position.z, mapInfo.m_position.w);
    SetHitPos(&contact.m_pos00, sensorPos);
    contact.m_dir10 = Sub(mapPos, sensorPos);
    Normalize(&contact.m_dir10);
    contact.m_filter20 = mapInfo.m_unknown10;
    contact.m_unk24 = *reinterpret_cast<const int*>(mapInfo.m_unknown20);

    // How hard the object is pushed; from 10 on the impulse grows with it, up to 100.
    float strength = 0.0f;
    const uint8_t* data = reinterpret_cast<const uint8_t*>(node->m_data);
    if (node->m_breakable != 0) {
        if (data != nullptr && node->m_data->m_break_offset != 0) {
            strength = *reinterpret_cast<const float*>(data + node->m_data->m_break_offset + 0xc);
        }
    } else if (data != nullptr && node->m_data->m_move_offset != 0) {
        strength = *reinterpret_cast<const float*>(data + node->m_data->m_move_offset + 0xc);
    }
    EmVector impulse = contact.m_dir10;
    if (strength > 10.0f) {
        strength = Min(strength, 100.0f);
        impulse = Mul(strength, impulse);
    }
    if (sensor == nullptr) return;
    std::vector<HitQueuedImpulse>::iterator it = m_impulses42080.begin();
    for (; it != m_impulses42080.end(); ++it) {
        if (it->m_node00 == node) break;
    }
    if (it == m_impulses42080.end()) {
        m_impulses42080.push_back(HitQueuedImpulse(node, impulse));
    } else {
        // One push for each object and frame, in the middle of all directions.
        it->m_impulse10 = Add(it->m_impulse10, impulse);
        NormalizeVector(&it->m_impulse10);
        it->m_impulse10 = Mul(strength, it->m_impulse10);
    }
    if (sensor->m_callback80 != nullptr) {
        sensor->m_callback80(sensor->m_callbackUserData88, reinterpret_cast<const HitResultEntry*>(&contact));
    }
}

// 0x140149350
void Hit::OnHavokEvent(const HitHavokEventInput& input, const HitHavokEvent& ev) {
    unsigned int idx = static_cast<unsigned int>(input.m_bodyIndex20);
    uint32_t bodyA = ev.m_bodyIds08[idx];
    uint32_t bodyB = ev.m_bodyIds08[1u - idx];
    switch (ev.m_status11) {
    case 0:
        DispatchHavokOverlap(&bodyA, &bodyB);
        break;
    default:
        break;
    }
}

// 0x14014a630
void Hit::ClearHavokPhantoms() {
    if (m_havokWorld42098 == nullptr) {
        return;
    }
    Hit* self = this;
    ClearPhantomMapHelper(&self, &m_attackMap42130);
    ClearPhantomMapHelper(&self, &m_sensorMap42170);
    self = this;
    ClearPhantomVecHelper(&self, &m_vec420d0);
    ClearPhantomVecHelper(&self, &m_vec420e8);
    m_unk421b0 = nullptr;
    m_hasPhantoms421b8 = 0;
    m_vec420a0.clear();
    m_vec420b8.clear();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
