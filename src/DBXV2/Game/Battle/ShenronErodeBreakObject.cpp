#include "Game/Battle/ShenronErodeBreak.h"

#include <cstring>
#include <string>
#include <vector>
#include "Game/Battle/ShenronErodeBreakEffect.h"
#include "Game/Common/FrameTiming.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Battle {

// External map/stage/collision/battle views used by ShenronErodeBreakObject.
struct ShenronErodeMapSubObj {
    unsigned char m_pad00[0x60];
    int m_unk60;              // +0x60
    void Disable(int flag);   // 0x14032c470
};

struct ShenronErodeMapObject {
    unsigned char m_pad00[0x28];
    std::string m_name28;     // +0x28..+0x47
    unsigned char m_pad48[0x58];
    Eva::EmMatrix m_matrixa0; // +0xa0..+0xdf
    unsigned char m_pade0[0x160];
    int m_subCount240;        // +0x240

    ShenronErodeMapSubObj* GetSubObj(int index);  // 0x140337380
    int GetId();                                  // 0x140337480
    void SetActive(int flag);                     // 0x140337e60
    void SetVisible(int flag);                    // 0x1403388d0
    void ResetState();                            // 0x140338930
    void SetCollidable(int flag);                 // 0x140338a60
};
static_assert(offsetof(ShenronErodeMapObject, m_name28) == 0x28, "m_name28");
static_assert(offsetof(ShenronErodeMapObject, m_matrixa0) == 0xa0, "m_matrixa0");
static_assert(offsetof(ShenronErodeMapObject, m_subCount240) == 0x240, "m_subCount240");

struct ShenronErodeMapRegistry {
    int* FindEntryById(int id);                                                     // 0x1402698c0
    ShenronErodeMapObject* FindByName(const char* name);                            // 0x140269980
    void EnableById(int id);                                                        // 0x140269a00
    void DisableById(int id);                                                       // 0x140269a80
    void RegisterHitCallback(int id, void (*cb)(void*, const ShenronBreakRawHit*, void*, void*), void* userData);  // 0x14026a5d0
    void PreloadByName(const char* name);                                           // 0x14026b380
};
extern ShenronErodeMapRegistry* g_1415827e8;

struct ShenronErodePhysicsWorld {
    unsigned char m_pad00[0xa50];
    Monitor m_monitora50;     // +0xa50
    void ActivateBody(int id, int flag);  // 0x140308a40
};
static_assert(offsetof(ShenronErodePhysicsWorld, m_monitora50) == 0xa50, "m_monitora50");

struct ShenronErodeStageObj {
    unsigned char m_pad00[0x70];
    ShenronErodePhysicsWorld* m_world70;  // +0x70
};

extern std::vector<ShenronErodeStageObj*> g_141587a58;

struct ShenronErodeMobView {
    unsigned char m_pad00[0x44];
    int m_slot44;             // +0x44
    unsigned char m_pad48[0x998];
    unsigned char m_vfxOwner9e0[0x10];  // +0x9e0
};
static_assert(offsetof(ShenronErodeMobView, m_slot44) == 0x44, "m_slot44");
static_assert(offsetof(ShenronErodeMobView, m_vfxOwner9e0) == 0x9e0, "m_vfxOwner9e0");

struct ShenronErodeBattleMgr {
    unsigned char m_pad00[0x3a58];
    ShenronErodeMobView* m_mobs3a58[14];
};
extern ShenronErodeBattleMgr* g_1415681c0;

struct ShenronBreakEffectBlob {
    unsigned char data[0x80];
};

struct ShenronBreakHitInfo {
    unsigned char m_pad00[0x04];
    ShenronBreakEffectBlob m_effectBlob04;  // +0x04..+0x83 (128 bytes)
};

struct ShenronBreakRawHit {
    Eva::EmVector m_pos00;               // +0x00
    Eva::EmVector m_up10;                // +0x10
    unsigned char m_pad20[0x28];
    ShenronErodeMobView* m_attacker48;   // +0x48
    unsigned char m_pad50[0x20];
    const ShenronBreakHitInfo* m_info70; // +0x70
    const unsigned char* m_extra78;      // +0x78 (0x70 bytes if non-null)
    unsigned char m_pad80[0x04];
    float m_scale84;                     // +0x84
    unsigned short m_bonus88;            // +0x88
};
static_assert(offsetof(ShenronBreakRawHit, m_attacker48) == 0x48, "m_attacker48");
static_assert(offsetof(ShenronBreakRawHit, m_info70) == 0x70, "m_info70");
static_assert(offsetof(ShenronBreakRawHit, m_scale84) == 0x84, "m_scale84");
static_assert(offsetof(ShenronBreakRawHit, m_bonus88) == 0x88, "m_bonus88");

// 0x128-byte hit payload passed through vf05(1) -> ApplyMode1 -> vf05(2) -> ApplyMode2.
struct ShenronBreakHitPayload {
    Eva::EmVector m_objPos00;            // +0x00
    Eva::EmVector m_hitPos10;            // +0x10
    Eva::EmVector m_hitUp20;             // +0x20
    int m_attackerSlot30;                // +0x30
    int m_hasExtra34;                    // +0x34
    unsigned char m_extra38[0x70];       // +0x38..+0xa7
    ShenronBreakEffectBlob m_effectBlobA8;  // +0xa8..+0x127 (+0xfb bit 1 = instant break)
};
static_assert(sizeof(ShenronBreakHitPayload) == 0x130, "ShenronBreakHitPayload size");
static_assert(offsetof(ShenronBreakHitPayload, m_attackerSlot30) == 0x30, "m_attackerSlot30");
static_assert(offsetof(ShenronBreakHitPayload, m_effectBlobA8) == 0xa8, "m_effectBlobA8");

void InitRandomSeed(Eva::EmRandom* rnd);  // 0x140279b50
void QueryMapObjectBounds(const char* name, ShenronErodeStageObj* stage, Eva::EmVector* outPos, Eva::EmVector* outDir);  // 0x140279a10

ShenronErodeBreakObject::ShenronErodeBreakObject(ShenronErodeBreak* owner, const ShenronErodeBreakParam* param)
    : ShenronErodeObject(),
      m_param30(param),
      m_hp38(0.0f),
      m_hitCooldown3c(0.0f),
      m_state40(1),
      m_owner48(owner),
      m_effect50(nullptr),
      m_random58() {
    if (m_param30 != nullptr) {
        m_effect50 = new (nullptr, -1, nullptr) ShenronErodeBreakEffect(this);
        m_hp38 = m_param30->m_maxHp00;
        InitRandomSeed(&m_random58);
    }
}

ShenronErodeBreakObject::~ShenronErodeBreakObject() {
    End();
    if (m_effect50 != nullptr) {
        delete m_effect50;
        m_effect50 = nullptr;
    }
}

void ShenronErodeBreakObject::Initialize() {
    ShenronErodeMapRegistry* reg = g_1415827e8;
    if (reg != nullptr) {
        ShenronErodeMapObject* obj = reg->FindByName(m_param30->m_name08.c_str());
        if (obj != nullptr) {
            if (static_cast<int>(g_141587a58.size()) > 0 && g_141587a58[0] != nullptr) {
                ShenronErodePhysicsWorld* world = g_141587a58[0]->m_world70;
                if (world != nullptr) {
                    world->m_monitora50.Lock();
                    reg->PreloadByName(m_param30->m_name08.c_str());
                    int* entry = reg->FindEntryById(obj->GetId());
                    if (entry != nullptr) {
                        world->ActivateBody(*entry, 0);
                    }
                    world->m_monitora50.Unlock();
                }
            }
        }
    }

    ShenronErodeMapRegistry* reg2 = g_1415827e8;
    if (reg2 != nullptr) {
        ShenronErodeMapObject* obj = reg2->FindByName(m_param30->m_name08.c_str());
        if (obj != nullptr) {
            if (static_cast<int>(g_141587a58.size()) > 0 && g_141587a58[0] != nullptr) {
                ShenronErodePhysicsWorld* world = g_141587a58[0]->m_world70;
                if (world != nullptr) {
                    world->m_monitora50.Lock();
                    reg2->EnableById(obj->GetId());
                    reg2->RegisterHitCallback(obj->GetId(), &ShenronErodeBreakObject::OnHitCallback, this);
                    obj->ResetState();
                    obj->SetCollidable(1);
                    obj->SetVisible(0);
                    UpdateTransform();
                    world->m_monitora50.Unlock();
                }
            }
            if (m_effect50 != nullptr) {
                m_effect50->StartErodeEffect();
                if (m_owner48 != nullptr) {
                    m_owner48->NotifyEvent(1, 0);
                }
            }
        }
    }
}

Eva::EmMatrix ShenronErodeBreakObject::GetMatrix() const {
    if (g_1415827e8 != nullptr) {
        ShenronErodeMapObject* obj = g_1415827e8->FindByName(m_param30->m_name08.c_str());
        if (obj != nullptr) {
            return obj->m_matrixa0;
        }
    }
    return ShenronErodeObject::GetMatrix();
}

ShenronErodeMapObject* ShenronErodeBreakObject::FindMapObject() const {
    if (g_1415827e8 != nullptr) {
        return g_1415827e8->FindByName(m_param30->m_name08.c_str());
    }
    return nullptr;
}

float ShenronErodeBreakObject::GetHp() const {
    return m_hp38;
}

float ShenronErodeBreakObject::GetMaxHp() const {
    return m_param30->m_maxHp00;
}

void ShenronErodeBreakObject::End() {
    ShenronErodeMapRegistry* reg = g_1415827e8;
    if (reg != nullptr) {
        ShenronErodeMapObject* obj = reg->FindByName(m_param30->m_name08.c_str());
        if (obj != nullptr) {
            if (static_cast<int>(g_141587a58.size()) > 0 && g_141587a58[0] != nullptr) {
                ShenronErodePhysicsWorld* world = g_141587a58[0]->m_world70;
                if (world != nullptr) {
                    Monitor& mon = world->m_monitora50;
                    mon.Lock();
                    reg->DisableById(obj->GetId());
                    obj->SetActive(0);
                    int count = obj->m_subCount240;
                    for (int i = 0; i < count; ++i) {
                        ShenronErodeMapSubObj* sub = obj->GetSubObj(i);
                        if (sub != nullptr && sub->m_unk60 != 0) {
                            sub->Disable(0);
                        }
                    }
                    mon.Unlock();
                }
            }
            if (m_effect50 != nullptr) {
                m_effect50->StopErodeEffect();
            }
        }
    }
    m_state40 = 3;
}

void ShenronErodeBreakObject::OnHitCallback(void* a1, const ShenronBreakRawHit* hit, void* a3, void* userData) {
    if (userData != nullptr) {
        static_cast<ShenronErodeBreakObject*>(userData)->OnHit(a1, hit, a3);
    }
}

int ShenronErodeBreakObject::IsUpdating() const {
    return m_state40 == 1 || m_state40 == 2;
}

int ShenronErodeBreakObject::IsActive() const {
    return m_state40 == 3;
}

void ShenronErodeBreakObject::Reset() {
    UpdateTransform();
}

void ShenronErodeBreakObject::ApplyMode1(const ShenronErodeArg* arg2, void* arg3) {
    if (m_state40 != 1) {
        return;
    }
    if (m_hitCooldown3c > 0.0f) {
        return;
    }
    const ShenronBreakHitPayload* hit = static_cast<const ShenronBreakHitPayload*>(arg3);
    float hp;
    if ((hit->m_effectBlobA8.data[0x53] & 2) != 0) {
        m_hp38 = 0.0f;
        hp = 0.0f;
    } else {
        hp = m_hp38 - arg2->m_damage08;
        m_hp38 = hp;
    }

    float cd = static_cast<float>(arg2->m_cooldown10);
    if (m_hitCooldown3c < cd) {
        m_hitCooldown3c = cd;
    }

    if (m_state40 == 1) {
        ShenronErodeArg nextArg;
        nextArg.m_unk0c = hp;
        m_owner48->vf05(2, &nextArg, arg3);
        hp = m_hp38;
    }

    if (hp <= 0.0f && (m_state40 == 1 || m_state40 == 2)) {
        m_owner48->vf04(0);
    }
}

void ShenronErodeBreakObject::ApplyMode2(float arg, void* arg3) {
    if (m_state40 != 1 && m_state40 != 2) {
        return;
    }
    m_hp38 = arg;
    const ShenronBreakHitPayload* hit = static_cast<const ShenronBreakHitPayload*>(arg3);
    ShenronBreakEffectBlob tableCopy = hit->m_effectBlobA8;

    int slot = hit->m_attackerSlot30;
    ShenronErodeMobView* mob = (static_cast<unsigned int>(slot) >= 14u) ? nullptr : g_1415681c0->m_mobs3a58[slot];
    Vfx::IVfxOwner* vfxOwner = reinterpret_cast<Vfx::IVfxOwner*>(mob->m_vfxOwner9e0);
    m_effect50->SpawnHitEffects(
        vfxOwner,
        hit->m_hitPos10,
        hit->m_hitUp20,
        reinterpret_cast<const ShenronBreakHitEffectTable*>(&tableCopy));

    if (m_owner48 != nullptr) {
        m_owner48->NotifyEvent(1, 2);
    }
}

void ShenronErodeBreakObject::SetEffectState(int a1, int a2) {
    if (m_owner48 != nullptr) {
        m_owner48->NotifyEvent(a1, a2);
    }
}

void ShenronErodeBreakObject::OnHit(void* a1, const ShenronBreakRawHit* hit, void* a3) {
    (void)a1;
    (void)a3;
    if (m_state40 != 1 || hit->m_info70 == nullptr) {
        return;
    }
    ShenronErodeMapObject* obj = FindMapObject();
    if (obj == nullptr || m_hitCooldown3c > 0.0f) {
        return;
    }

    ShenronErodeArg arg;
    arg.m_unk04 = -1;
    arg.m_unk0c = 0.0f;

    ShenronBreakHitPayload payload;
    std::memset(payload.m_extra38, 0, sizeof(payload.m_extra38) + sizeof(payload.m_effectBlobA8));

    const ShenronBreakHitInfo* info = hit->m_info70;
    ShenronBreakEffectBlob effectBlob = info->m_effectBlob04;
    payload.m_objPos00 = obj->m_matrixa0.Row(3);
    payload.m_hitPos10 = hit->m_pos00;
    payload.m_hitUp20 = hit->m_up10;

    ShenronErodeMobView* attacker = hit->m_attacker48;
    int attackerSlot = (attacker != nullptr) ? attacker->m_slot44 : -1;
    payload.m_attackerSlot30 = attackerSlot;

    if (hit->m_extra78 != nullptr) {
        payload.m_hasExtra34 = 1;
        std::memcpy(payload.m_extra38, hit->m_extra78, sizeof(payload.m_extra38));
    } else {
        payload.m_hasExtra34 = 0;
    }

    payload.m_effectBlobA8 = effectBlob;

    unsigned short baseVal = *reinterpret_cast<const unsigned short*>(info->m_effectBlob04.data + 4);
    unsigned int total = static_cast<unsigned int>(baseVal) + static_cast<unsigned int>(hit->m_bonus88);
    arg.m_damage08 = static_cast<float>(total) * hit->m_scale84 * m_param30->m_unk04 * 0.01f;
    arg.m_cooldown10 = *reinterpret_cast<const short*>(info->m_effectBlob04.data + 0x50);
    arg.m_attackerSlot00 = -1;
    if (attacker != nullptr) {
        arg.m_attackerSlot00 = static_cast<signed char>(attacker->m_slot44);
    }

    const short remapTable[17] = {
        20, 21, 50, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 77, 78, 79, 90
    };
    ShenronBreakHitEffectTable* tbl = reinterpret_cast<ShenronBreakHitEffectTable*>(&payload.m_effectBlobA8);
    for (int i = 0; i < 3; ++i) {
        short id = tbl->m_entries10[i].m_vfxId00;
        if (id >= 0 && tbl->m_entries10[i].m_group04 == 0 && tbl->m_entries10[i].m_subId02 == 0) {
            for (int j = 0; j < 17; ++j) {
                if (id == remapTable[j]) {
                    tbl->m_entries10[i].m_vfxId00 = static_cast<short>(m_random58.GetInt() & 1u);
                    break;
                }
            }
        }
    }

    if (arg.m_damage08 > 0.0f) {
        m_owner48->vf05(1, &arg, &payload);
    }
}

void ShenronErodeBreakObject::OnBarrierOn() {
    OnBarrierOff();
    if (m_state40 == 1 || m_state40 == 2) {
        m_state40 = 2;
        if (m_effect50 != nullptr) {
            m_effect50->RequestBreakEffect();
        }
    }
    ShenronErodeMapRegistry* reg = g_1415827e8;
    if (reg != nullptr) {
        ShenronErodeMapObject* obj = reg->FindByName(m_param30->m_name08.c_str());
        if (obj != nullptr) {
            obj->SetActive(0);
        }
    }
    float maxHp = m_param30->m_maxHp00;
    float nextHp = maxHp + m_hp38;
    if (nextHp < 0.0f) {
        m_hp38 = 0.0f;
    } else {
        m_hp38 = (maxHp > nextHp) ? nextHp : maxHp;
    }
}

void ShenronErodeBreakObject::OnBarrierOff() {
    if (m_state40 != 2) {
        return;
    }
    m_state40 = 1;
    if (m_effect50 != nullptr) {
        m_effect50->StopBreakEffect();
    }
    ShenronErodeMapRegistry* reg = g_1415827e8;
    if (reg != nullptr) {
        ShenronErodeMapObject* obj = reg->FindByName(m_param30->m_name08.c_str());
        if (obj != nullptr) {
            obj->SetCollidable(1);
        }
    }
    if (m_owner48 != nullptr) {
        m_owner48->NotifyEvent(1, 4);
    }
}

void ShenronErodeBreakObject::Update(float dt) {
    if (m_hitCooldown3c > 0.0f) {
        m_hitCooldown3c -= Common::GetNominalFrameRate() * dt;
    }
}

void ShenronErodeBreakObject::UpdateTransform() {
    if (g_1415827e8 == nullptr) {
        return;
    }
    ShenronErodeMapObject* obj = g_1415827e8->FindByName(m_param30->m_name08.c_str());
    if (obj == nullptr) {
        return;
    }
    if (static_cast<int>(g_141587a58.size()) <= 0) {
        return;
    }
    ShenronErodeStageObj* stage = g_141587a58[0];
    if (stage == nullptr) {
        return;
    }
    QueryMapObjectBounds(obj->m_name28.c_str(), stage, &m_vec10, &m_vec20);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
